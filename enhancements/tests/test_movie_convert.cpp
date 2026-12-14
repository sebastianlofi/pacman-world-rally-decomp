// Tests for the intro movie converter (import/MovieConvert.h) and the process runner
// (import/Process.h). The player's FFmpeg is never run here: a stand-in process runner answers
// `-codecs` and writes hand-made Motion JPEG pictures (tests/jpeg_fixtures.h) and PCM where the
// real one would. The input is a synthetic PSMF file (tests/psmf_fixtures.h). No game data.
#include "import/Importer.h"
#include "import/MovieConvert.h"
#include "import/Process.h"
#include "movie/MovieFile.h"

#include "import_fixtures.h"
#include "jpeg_fixtures.h"
#include "psmf_fixtures.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#ifndef _WIN32
#include <sys/stat.h>
#endif

using namespace pmr::enh;
using namespace pmr::enh::import;
using namespace pmr::enh::movie;
namespace fs = std::filesystem;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

typedef std::vector<uint8_t> Bytes;

static void WriteText(const std::string& path, const std::string& t)
{
    fixtures::WriteFile(path, Bytes(t.begin(), t.end()));
}

static Bytes ReadAll(const std::string& path)
{
    Bytes b;
    content::ReadFileBytes(path, b);
    return b;
}

static void MakeRunnable(const std::string& path)
{
    WriteText(path, "#!/bin/sh\nexit 1\n");
#ifndef _WIN32
    chmod(path.c_str(), 0755);
#endif
}

// What the stand-in FFmpeg does.
struct FakeFFmpeg
{
    bool isFFmpeg = true;
    bool hasAtrac = true;
    int pictures = psmf_test::kPictures;     // how many it returns
    int failAttempts = 0;                     // picture conversions that exit with an error first
    bool failAudio = false;
    int64_t audioFrames = psmf_test::kAudioFrames * 2048;
    bool slow = false;                        // keeps "running" until cancelled
    std::vector<std::vector<std::string>> calls;
    std::string inputH264, inputAt3;

    ProcessResult operator()(const std::vector<std::string>& args, const std::string& log, const std::function<bool()>& keepGoing)
    {
        calls.push_back(args);
        ProcessResult r;
        r.started = true;
        r.exitCode = 0;
        auto has = [&args](const char* a) { return std::find(args.begin(), args.end(), a) != args.end(); };
        auto after = [&args](const char* a) {
            auto it = std::find(args.begin(), args.end(), a);
            return it != args.end() && it + 1 != args.end() ? *(it + 1) : std::string();
        };
        if (has("-codecs")) {
            std::string t = isFFmpeg ? "ffmpeg version 9.9.9-test Copyright (c) the FFmpeg developers\n" : "some other program\n";
            t += "Codecs:\n D..... = Decoding supported\n -------\n";
            t += " DEV.LS h264                 H.264 / AVC\n DEVIL. mjpeg                Motion JPEG\n";
            if (hasAtrac)
                t += " D.AIL. atrac3p              ATRAC3+\n";
            t += " DEAI.S pcm_s16le            PCM signed 16-bit little-endian\n";
            WriteText(log, t);
            return r;
        }
        if (slow) {
            while (!keepGoing || keepGoing()) {
            }
            r.cancelled = true;
            r.exitCode = -1;
            return r;
        }
        std::string out = args.back();
        if (has("mjpeg")) {
            inputH264 = after("-i");
            if (failAttempts > 0) {
                failAttempts--;
                WriteText(log, "[mjpeg @ 0x1] Unknown pixel format\nError while opening encoder\n");
                r.exitCode = 1;
                return r;
            }
            Bytes s;
            for (int i = 0; i < pictures; i++) {
                Bytes p = jpeg_test::FlatPicture(480, 272, 20 + i * 10, 90, 200);
                s.insert(s.end(), p.begin(), p.end());
            }
            fixtures::WriteFile(out, s);
            WriteText(after("-progress"), "frame=3\nprogress=continue\nframe=" + std::to_string(pictures) + "\nprogress=end\n");
            if (keepGoing)
                keepGoing();
            return r;
        }
        inputAt3 = after("-i");
        if (failAudio) {
            WriteText(log, "audio.at3: Invalid data found when processing input\n");
            r.exitCode = 1;
            return r;
        }
        Bytes pcm;
        for (int64_t i = 0; i < audioFrames; i++)
            for (int c = 0; c < 2; c++) {
                int16_t v = (int16_t)(c ? -(int)(i % 30000) : (int)(i % 30000));
                pcm.push_back((uint8_t)((uint16_t)v & 0xFF));
                pcm.push_back((uint8_t)((uint16_t)v >> 8));
            }
        fixtures::WriteFile(out, pcm);
        return r;
    }
};

static FakeFFmpeg* g_fake = nullptr;

static void UseFake(FakeFFmpeg* f, const std::vector<std::string>& candidates)
{
    g_fake = f;
    SetProcessRunnerForTests([](const std::vector<std::string>& a, const std::string& l, const std::function<bool()>& k) {
        return (*g_fake)(a, l, k);
    });
    SetFFmpegCandidatesForTests([candidates]() { return candidates; });
}

// ---------------------------------------------------------------------------------------------

static void TestCandidates()
{
    auto env = [](const char* n) -> const char* {
        if (!std::strcmp(n, "PATH"))
#ifdef _WIN32
            return "C:\\one;\"C:\\two dir\";;C:\\one";
#else
            return "/one:/two dir::/one";
#endif
        if (!std::strcmp(n, "HOME"))
            return "/home/test";
        return nullptr;
    };
    std::vector<std::string> c = FFmpegCandidates(env);
#ifdef _WIN32
    CHECK(c.size() >= 3 && c[0] == (fs::path("C:\\one") / "ffmpeg.exe").string() && c[1] == (fs::path("C:\\two dir") / "ffmpeg.exe").string());
#else
    CHECK(c.size() >= 3 && c[0] == "/one/ffmpeg" && c[1] == "/two dir/ffmpeg");
    CHECK(std::count(c.begin(), c.end(), std::string("/one/ffmpeg")) == 1);   // listed once
    CHECK(std::find(c.begin(), c.end(), "/usr/local/bin/ffmpeg") != c.end());
    CHECK(std::find(c.begin(), c.end(), "/home/test/.local/bin/ffmpeg") != c.end());
#ifdef __APPLE__
    CHECK(std::find(c.begin(), c.end(), "/opt/homebrew/bin/ffmpeg") != c.end());   // Finder's PATH lacks Homebrew
#endif
#endif
}

static void TestFindFFmpeg()
{
    std::string dir = fixtures::TempDir("mc_find");
    std::string a = (fs::path(dir) / "a" / "ffmpeg").string(), b = (fs::path(dir) / "b" / "ffmpeg").string();
    std::string missing = (fs::path(dir) / "none" / "ffmpeg").string();
    MakeRunnable(a);
    MakeRunnable(b);
    FakeFFmpeg f;
    UseFake(&f, { missing, a, b });

    // Nothing usable: not FFmpeg at all, then FFmpeg without the ATRAC3plus decoder.
    f.isFFmpeg = false;
    CHECK(!FindFFmpeg().Found());
    std::string why;
    CHECK(!IntroMovieConverterReady(&why) && why.find("FFmpeg not found") != std::string::npos);
    f.isFFmpeg = true;
    f.hasAtrac = false;
    CHECK(!FindFFmpeg().Found());
    CHECK(!ProbeFFmpeg(a, nullptr, &why) && why.find("ATRAC3plus") != std::string::npos);
    CHECK(!ProbeFFmpeg(missing, nullptr, &why));
    // Usable: the first existing candidate, with its version; remembered once found.
    f.hasAtrac = true;
    size_t before = f.calls.size();
    FFmpegTool t = FindFFmpeg();
    CHECK(t.Found() && t.path == a && t.version == "9.9.9-test");
    CHECK(f.calls.size() == before + 1);
    CHECK(FindFFmpeg().path == a && f.calls.size() == before + 1);   // not probed again
    CHECK(IntroMovieConverterReady(nullptr));
    // Gone (uninstalled): looked for again.
    fs::remove(a);
    CHECK(FindFFmpeg().path == b);
    ForgetFFmpeg();
}

static std::string MakePmf(const std::string& dir)
{
    psmf_test::Synthetic s = psmf_test::BuildPsmf();
    std::string p = (fs::path(dir) / "Intro.pmf").string();
    fixtures::WriteFile(p, s.file);
    return p;
}

static void TestConvert()
{
    std::string dir = fixtures::TempDir("mc_convert");
    std::string pmf = MakePmf(dir);
    std::string exe = (fs::path(dir) / "bin" / "ffmpeg").string();
    MakeRunnable(exe);
    FakeFFmpeg f;
    UseFake(&f, { exe });
    FFmpegTool ff = FindFFmpeg();
    CHECK(ff.Found());

    std::string out = (fs::path(dir) / "Intro.pmrmovie").string(), work = (fs::path(dir) / "work").string();
    MovieConvertReport rep;
    std::string err;
    std::vector<uint64_t> seen;
    auto progress = [&seen](uint64_t done, uint64_t total) {
        seen.push_back(done * 1000 / (total ? total : 1));
        return true;
    };
    bool ok = ConvertPmfToMovieFile(pmf, out, work, ff, progress, &rep, &err);
    CHECK(ok);
    if (!ok)
        std::printf("  convert: %s\n", err.c_str());
    CHECK(!fs::exists(work) && !fs::exists(out + ".partial"));
    CHECK(rep.pictures == psmf_test::kPictures && rep.width == 480 && rep.height == 272);
    CHECK(rep.audioFrames == rep.audioExpected && rep.audioExpected == psmf_test::kAudioFrames * 2048);
    CHECK(rep.audioOffsetUs == -54789 && rep.ffmpegVersion == "9.9.9-test");
    CHECK(!seen.empty() && seen.back() == 1000 && std::is_sorted(seen.begin(), seen.end()));
    // FFmpeg got our demuxer's output: the elementary stream and the RIFF sound, then the
    // arguments that keep the source's full range and renumber the sound's timestamps.
    CHECK(f.calls.size() == 3);   // -codecs, pictures, sound
    if (f.calls.size() == 3) {
        const std::vector<std::string>& v = f.calls[1];
        CHECK(std::find(v.begin(), v.end(), "yuvj420p") != v.end() && std::find(v.begin(), v.end(), "-q:v") != v.end());
        CHECK(f.inputH264.find("video.h264") != std::string::npos);
        const std::vector<std::string>& a = f.calls[2];
        CHECK(std::find(a.begin(), a.end(), "asetpts=N/SR/TB") != a.end() && std::find(a.begin(), a.end(), "s16le") != a.end());
        CHECK(f.inputAt3.find("audio.at3") != std::string::npos);
    }

    // The file plays: size, rate, the PSMF display times, the sound and its lead-in.
    MovieFileDecoder d;
    CHECK(d.Open(out, &err));
    const MovieInfo& i = d.Info();
    CHECK(i.width == 480 && i.height == 272 && i.fpsNum == 30000 && i.fpsDen == 1001 && i.fullRange);
    CHECK(i.audioRate == 44100 && i.audioChannels == 2 && i.audioOffsetUs == -54789 && d.Pictures() == psmf_test::kPictures);
    VideoFrame fr;
    int n = 0;
    while (d.NextFrame(&fr)) {
        CHECK(fr.y[0] == 20 + n * 10 && fr.u[0] == 90 && fr.v[0] == 200);
        CHECK(fr.timeUs == (int64_t)n * 3003 * 1000000 / 90000 + ((int64_t)n * 3003 * 1000000 % 90000 >= 45000 ? 1 : 0));
        n++;
    }
    CHECK(n == psmf_test::kPictures && !d.Failed());
    std::vector<int16_t> pcm(4096 * 2);
    int64_t total = 0;
    int got;
    bool match = true;
    while ((got = d.ReadAudio(pcm.data(), 4096)) > 0) {
        for (int k = 0; k < got; k++)
            match &= pcm[(size_t)k * 2] == (int16_t)((total + k) % 30000);
        total += got;
    }
    CHECK(total == psmf_test::kAudioFrames * 2048 && match);

    // Older / newer FFmpeg without the yuvj formats: the second form is tried.
    f.calls.clear();
    f.failAttempts = 1;
    CHECK(ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err));
    CHECK(f.calls.size() == 3 && std::find(f.calls[1].begin(), f.calls[1].end(), "pc") != f.calls[1].end());
    // A build that trims samples at the start: the sound starts that much later.
    f.audioFrames = psmf_test::kAudioFrames * 2048 - 441;
    CHECK(ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err) && rep.audioOffsetUs == -54789 + 10000);
    f.audioFrames = psmf_test::kAudioFrames * 2048;

    // Failures say what went wrong and leave no file behind.
    fs::remove(out);
    f.failAttempts = 2;
    CHECK(!ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err) && err.find("Error while opening encoder") != std::string::npos);
    f.failAttempts = 0;
    f.pictures = psmf_test::kPictures - 1;
    CHECK(!ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err) && err.find("pictures") != std::string::npos);
    f.pictures = psmf_test::kPictures;
    f.failAudio = true;
    CHECK(!ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err) && err.find("Invalid data") != std::string::npos);
    f.failAudio = false;
    f.audioFrames = 100;
    CHECK(!ConvertPmfToMovieFile(pmf, out, work, ff, nullptr, &rep, &err) && err.find("sound samples") != std::string::npos);
    f.audioFrames = psmf_test::kAudioFrames * 2048;
    std::string bad = (fs::path(dir) / "Bad.pmf").string();
    WriteText(bad, "not a movie");
    CHECK(!ConvertPmfToMovieFile(bad, out, work, ff, nullptr, &rep, &err) && err.find("Bad.pmf") == 0);
    CHECK(!fs::exists(out) && !fs::exists(work) && !fs::exists(out + ".partial"));
    // Cancel while FFmpeg runs: it is stopped.
    f.slow = true;
    int polls = 0;
    CHECK(!ConvertPmfToMovieFile(pmf, out, work, ff, [&polls](uint64_t, uint64_t) { return ++polls < 3; }, &rep, &err) && err == "cancelled");
    f.slow = false;
    CHECK(!fs::exists(out) && !fs::exists(work));
    ForgetFFmpeg();
}

// The importer's slot: the stored Intro.pmf of an imported PSP copy.
static Manifest PspManifest(const ImportPaths& paths, const std::string& pmfBytesFrom)
{
    Manifest m;
    m.content.SetPcBase(ItemStatus::Ready);
    m.content.SetStatus(ContentItem::IntroMovie, ItemStatus::PendingConverter);
    Manifest::SourceRecord& s = m.SourceMut(Platform::Psp);
    s.release = "psp-eu-1.03";
    s.gameId = "ULES-00705";
    s.files.push_back(Manifest::FileRecord{ "PSP_GAME/USRDIR/movies/PSP/Intro.pmf", 1, "" });
    fs::path dst = fs::path(paths.SourceDir(Platform::Psp)) / "PSP_GAME" / "USRDIR" / "movies" / "PSP" / "Intro.pmf";
    fixtures::WriteFile(dst, ReadAll(pmfBytesFrom));
    return m;
}

struct Observer : ImportObserver
{
    std::vector<std::string> stages;
    uint64_t done = 0, total = 0;
    std::string file;
    void OnStage(const std::string& t) override { stages.push_back(t); }
    void OnProgress(uint64_t d, uint64_t t, const std::string& f) override
    {
        done = d;
        total = t;
        file = f;
    }
};

static void TestImporterSlot()
{
    std::string dir = fixtures::TempDir("mc_slot");
    std::string pmf = MakePmf(dir);
    std::string exe = (fs::path(dir) / "bin" / "ffmpeg").string();
    ImportPaths paths{ (fs::path(dir) / "ud").string() };
    FakeFFmpeg f;

    // No FFmpeg: pending, the note in the manifest, no warning, nothing written.
    UseFake(&f, { exe });
    CHECK(FindConverter(ContentItem::IntroMovie) != nullptr && WaitsForMissingProgram(ContentItem::IntroMovie));
    Manifest m = PspManifest(paths, pmf);
    std::vector<std::string> warnings;
    ReconvertPending(paths, m, &warnings);
    CHECK(m.content.Status(ContentItem::IntroMovie) == ItemStatus::PendingConverter && warnings.empty());
    CHECK(m.Note(ContentItem::IntroMovie).find("FFmpeg not found") != std::string::npos);
    CHECK(!fs::exists(paths.MovieDir()));
    CHECK(f.calls.empty());   // nothing to probe: the candidate does not exist

    // FFmpeg installed later: the next start converts it (no disc needed), with progress.
    MakeRunnable(exe);
    CHECK(!WaitsForMissingProgram(ContentItem::IntroMovie) && ConverterReady(ContentItem::IntroMovie));
    Observer obs;
    CHECK(ReconvertPending(paths, m, &warnings, &obs));
    CHECK(m.content.Status(ContentItem::IntroMovie) == ItemStatus::Ready && m.content.Has(ContentItem::IntroMovie));
    CHECK(m.Note(ContentItem::IntroMovie).empty() && warnings.empty());
    CHECK(!obs.stages.empty() && obs.stages.back().find("intro movie") != std::string::npos && obs.done == obs.total && obs.file == "Intro movie");
    std::string err;
    std::unique_ptr<IMovieDecoder> dec = OpenInstalledMovie(paths.MovieDir(), "Intro", &err);
    CHECK(dec != nullptr && dec->Info().width == 480);
    CHECK(!fs::exists(fs::path(paths.MovieDir()) / "convert.partial"));
    // Ready stays ready (not converted again).
    size_t calls = f.calls.size();
    CHECK(!ReconvertPending(paths, m, &warnings) && f.calls.size() == calls);

    // A conversion that fails is reported (FFmpeg is there, so this is a real error).
    Manifest m2 = PspManifest(paths, pmf);
    fs::remove_all(paths.MovieDir());
    f.pictures = 2;
    CHECK(ReconvertPending(paths, m2, &warnings));
    CHECK(m2.content.Status(ContentItem::IntroMovie) == ItemStatus::Failed && warnings.size() == 1 && warnings[0].find("Intro movie") == 0);
    CHECK(m2.Note(ContentItem::IntroMovie).find("conversion failed") == 0);
    // ... and tried again at the next start.
    f.pictures = psmf_test::kPictures;
    warnings.clear();
    CHECK(ReconvertPending(paths, m2, &warnings) && m2.content.Has(ContentItem::IntroMovie) && m2.Note(ContentItem::IntroMovie).empty());

    // Cancelled (the setup screen's Cancel): stays pending, no warning.
    Manifest m3 = PspManifest(paths, pmf);
    std::atomic<bool> cancel{ true };
    warnings.clear();
    f.slow = true;
    ReconvertPending(paths, m3, &warnings, nullptr, &cancel);
    f.slow = false;
    CHECK(m3.content.Status(ContentItem::IntroMovie) == ItemStatus::PendingConverter && warnings.empty());

    SetProcessRunnerForTests(nullptr);
    SetFFmpegCandidatesForTests(nullptr);
}

static void TestRunProcess()
{
#ifndef _WIN32
    std::string dir = fixtures::TempDir("mc_proc");
    std::string log = (fs::path(dir) / "log.txt").string();
    ProcessResult r = RunProcess({ "/bin/sh", "-c", "echo out; echo err 1>&2; read x; echo \"[$x]\"; exit 3" }, log);
    CHECK(r.started && !r.cancelled && r.exitCode == 3);
    Bytes b = ReadAll(log);
    std::string t(b.begin(), b.end());
    CHECK(t.find("out") != std::string::npos && t.find("err") != std::string::npos && t.find("[]") != std::string::npos);
    // Arguments reach the program as they are (no shell between).
    r = RunProcess({ "/bin/sh", "-c", "printf '%s|' \"$@\"", "sh", "a b", "$HOME", "'q'" }, log);
    b = ReadAll(log);
    t.assign(b.begin(), b.end());
    CHECK(r.exitCode == 0 && t == "a b|$HOME|'q'|");
    // Cancelled: stopped at once.
    int polls = 0;
    auto t0 = std::chrono::steady_clock::now();
    r = RunProcess({ "/bin/sh", "-c", "sleep 20" }, log, [&polls]() { return ++polls < 3; });
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK(r.started && r.cancelled && s < 5);
    // A program that does not exist.
    r = RunProcess({ (fs::path(dir) / "missing").string() }, log);
    CHECK(!r.started || r.exitCode != 0);
    CHECK(IsRunnableFile("/bin/sh") && !IsRunnableFile(log) && !IsRunnableFile(dir));
#endif
}

int main()
{
    TestCandidates();
    TestFindFFmpeg();
    TestConvert();
    TestImporterSlot();
    TestRunProcess();
    SetProcessRunnerForTests(nullptr);
    SetFFmpegCandidatesForTests(nullptr);
    fixtures::CleanUp();
    std::printf("pmr_enh_movie_convert_tests: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
