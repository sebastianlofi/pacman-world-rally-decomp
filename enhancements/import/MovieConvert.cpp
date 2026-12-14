#include "import/MovieConvert.h"

#include "common/Ini.h"
#include "content/Bytes.h"
#include "movie/Jpeg.h"
#include "movie/MovieFile.h"
#include "movie/Psmf.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace import {

namespace {

std::mutex g_mutex;
ProcessRunner g_runner;
std::function<std::vector<std::string>()> g_candidates;
FFmpegTool g_found;

ProcessResult Run(const std::vector<std::string>& args, const std::string& log, const std::function<bool()>& keepGoing)
{
    ProcessRunner r;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        r = g_runner;
    }
    return r ? r(args, log, keepGoing) : RunProcess(args, log, keepGoing);
}

bool ReadText(const std::string& path, std::string& out)
{
    content::Bytes b;
    if (!content::ReadFileBytes(path, b))
        return false;
    out.assign(b.begin(), b.end());
    return true;
}

bool WriteBytes(const std::string& path, const std::vector<uint8_t>& data)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = data.empty() || std::fwrite(data.data(), 1, data.size(), f) == data.size();
    return std::fclose(f) == 0 && ok;
}

// The last lines FFmpeg wrote (its error message), on one line.
std::string LogTail(const std::string& log)
{
    std::string t;
    if (!ReadText(log, t))
        return std::string();
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos < t.size()) {
        size_t e = t.find_first_of("\r\n", pos);
        if (e == std::string::npos)
            e = t.size();
        std::string l = t.substr(pos, e - pos);
        if (l.find_first_not_of(" \t") != std::string::npos)
            lines.push_back(l);
        pos = e + 1;
    }
    std::string out;
    for (size_t i = lines.size() > 2 ? lines.size() - 2 : 0; i < lines.size(); i++)
        out += (out.empty() ? "" : " / ") + lines[i];
    if (out.size() > 240)
        out = out.substr(0, 237) + "...";
    return out;
}

// The newest "frame=N" in FFmpeg's -progress file, or -1.
long long ProgressFrame(const std::string& path)
{
    std::string t;
    if (!ReadText(path, t))
        return -1;
    size_t p = t.rfind("frame=");
    if (p == std::string::npos)
        return -1;
    return std::atoll(t.c_str() + p + 6);
}

std::string Env(const std::function<const char*(const char*)>& env, const char* name)
{
    const char* v = env ? env(name) : std::getenv(name);
    return v ? std::string(v) : std::string();
}

int64_t TicksToUs(int64_t ticks) { return ticks >= 0 ? (ticks * 1000000 + 45000) / 90000 : -((-ticks * 1000000 + 45000) / 90000); }

int64_t Gcd(int64_t a, int64_t b)
{
    while (b) {
        int64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

}

// ---- finding FFmpeg ---------------------------------------------------------------------------

std::vector<std::string> FFmpegCandidates(const std::function<const char*(const char*)>& env)
{
    std::vector<std::string> out;
    auto add = [&out](const fs::path& p) {
        std::string s = p.string();
        if (!s.empty() && std::find(out.begin(), out.end(), s) == out.end())
            out.push_back(s);
    };
#ifdef _WIN32
    const char* exe = "ffmpeg.exe";
    const char sep = ';';
#else
    const char* exe = "ffmpeg";
    const char sep = ':';
#endif
    std::string path = Env(env, "PATH");
    size_t pos = 0;
    while (pos <= path.size()) {
        size_t e = path.find(sep, pos);
        if (e == std::string::npos)
            e = path.size();
        std::string dir = path.substr(pos, e - pos);
        if (dir.size() >= 2 && dir.front() == '"' && dir.back() == '"')
            dir = dir.substr(1, dir.size() - 2);
        if (!dir.empty())
            add(fs::path(dir) / exe);
        pos = e + 1;
    }
#ifdef _WIN32
    std::string local = Env(env, "LOCALAPPDATA"), user = Env(env, "USERPROFILE"), data = Env(env, "ProgramData");
    std::string pf = Env(env, "ProgramFiles"), pf86 = Env(env, "ProgramFiles(x86)"), drive = Env(env, "SystemDrive");
    if (!local.empty()) {
        add(fs::path(local) / "Microsoft" / "WinGet" / "Links" / exe);
        // WinGet's portable packages (Gyan.FFmpeg, BtbN.FFmpeg ...): <package>\<ffmpeg-version>\bin.
        std::error_code ec;
        fs::path pk = fs::path(local) / "Microsoft" / "WinGet" / "Packages";
        for (fs::directory_iterator it(pk, ec), end; !ec && it != end; it.increment(ec)) {
            std::string n = it->path().filename().string();
            std::transform(n.begin(), n.end(), n.begin(), [](char c) { return (char)std::tolower((unsigned char)c); });
            if (n.find("ffmpeg") == std::string::npos)
                continue;
            add(it->path() / "bin" / exe);
            std::error_code ec2;
            for (fs::directory_iterator sub(it->path(), ec2), end2; !ec2 && sub != end2; sub.increment(ec2))
                add(sub->path() / "bin" / exe);
        }
    }
    if (!user.empty()) {
        add(fs::path(user) / "scoop" / "shims" / exe);
        add(fs::path(user) / "scoop" / "apps" / "ffmpeg" / "current" / "bin" / exe);
    }
    if (!data.empty())
        add(fs::path(data) / "chocolatey" / "bin" / exe);
    if (!pf.empty())
        add(fs::path(pf) / "ffmpeg" / "bin" / exe);
    if (!pf86.empty())
        add(fs::path(pf86) / "ffmpeg" / "bin" / exe);
    add(fs::path(drive.empty() ? std::string("C:") : drive) / "\\" / "ffmpeg" / "bin" / exe);
#else
    // A program started from the desktop (Finder, a launcher) often has a short PATH.
#ifdef __APPLE__
    add("/opt/homebrew/bin/ffmpeg");
    add("/usr/local/bin/ffmpeg");
    add("/opt/local/bin/ffmpeg");
#else
    add("/usr/bin/ffmpeg");
    add("/usr/local/bin/ffmpeg");
    add("/home/linuxbrew/.linuxbrew/bin/ffmpeg");
#endif
    std::string home = Env(env, "HOME");
    if (!home.empty()) {
        add(fs::path(home) / ".local" / "bin" / exe);
        add(fs::path(home) / "bin" / exe);
    }
#ifndef __APPLE__
    add("/snap/bin/ffmpeg");
#endif
#endif
    return out;
}

bool ProbeFFmpeg(const std::string& path, FFmpegTool* out, std::string* why)
{
    auto fail = [why](const std::string& w) {
        if (why)
            *why = w;
        return false;
    };
    if (!IsRunnableFile(path))
        return fail(path + ": not a program");
    std::error_code ec;
    fs::path log = fs::temp_directory_path(ec);
    if (ec)
        return fail("no temporary folder");
    log /= "pmr-ffmpeg-probe-" + std::to_string((unsigned long long)std::hash<std::string>()(path)) + ".txt";
    ProcessResult r = Run({ path, "-nostdin", "-codecs" }, log.string(), nullptr);
    std::string t;
    ReadText(log.string(), t);
    fs::remove(log, ec);
    if (!r.started)
        return fail(path + ": " + r.error);
    if (r.exitCode != 0 || t.find("ffmpeg version") == std::string::npos)
        return fail(path + ": not FFmpeg");
    // " DEV.LS h264   ...": flag 0 = decoder, flag 1 = encoder.
    bool h264 = false, atrac = false, mjpeg = false, pcm = false;
    size_t pos = 0;
    while (pos < t.size()) {
        size_t e = t.find('\n', pos);
        if (e == std::string::npos)
            e = t.size();
        std::string l = t.substr(pos, e - pos);
        pos = e + 1;
        if (l.size() < 9 || l[0] != ' ')
            continue;
        std::string flags = l.substr(1, 6);
        size_t ns = l.find_first_not_of(' ', 7);
        if (ns == std::string::npos)
            continue;
        size_t ne = l.find_first_of(" \r", ns);
        std::string name = l.substr(ns, ne == std::string::npos ? std::string::npos : ne - ns);
        if (name == "h264" && flags[0] == 'D')
            h264 = true;
        else if (name == "atrac3p" && flags[0] == 'D')
            atrac = true;
        else if (name == "mjpeg" && flags[1] == 'E')
            mjpeg = true;
        else if (name == "pcm_s16le" && flags[1] == 'E')
            pcm = true;
    }
    if (!h264 || !atrac || !mjpeg || !pcm)
        return fail(path + ": this FFmpeg lacks the H.264 / ATRAC3plus decoder or the Motion JPEG / PCM encoder");
    FFmpegTool tool;
    tool.path = path;
    size_t v = t.find("ffmpeg version ");
    if (v != std::string::npos) {
        size_t s = v + 15, e = t.find_first_of(" \r\n", s);
        tool.version = t.substr(s, e == std::string::npos ? std::string::npos : e - s);
    }
    if (out)
        *out = tool;
    return true;
}

FFmpegTool FindFFmpeg()
{
    std::function<std::vector<std::string>()> cand;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_found.Found()) {
            std::error_code ec;
            if (fs::exists(g_found.path, ec))
                return g_found;
            g_found = FFmpegTool();
        }
        cand = g_candidates;
    }
    std::vector<std::string> list = cand ? cand() : FFmpegCandidates();
    for (const std::string& c : list) {
        std::error_code ec;
        if (!fs::is_regular_file(c, ec))
            continue;
        FFmpegTool t;
        if (ProbeFFmpeg(c, &t)) {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_found = t;
            return t;
        }
    }
    return FFmpegTool();
}

void ForgetFFmpeg()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_found = FFmpegTool();
}

void SetProcessRunnerForTests(ProcessRunner runner)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_runner = std::move(runner);
    g_found = FFmpegTool();
}

void SetFFmpegCandidatesForTests(std::function<std::vector<std::string>()> candidates)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_candidates = std::move(candidates);
    g_found = FFmpegTool();
}

// ---- the conversion ---------------------------------------------------------------------------

bool ConvertPmfToMovieFile(const std::string& pmfPath, const std::string& outPath, const std::string& workDir,
                           const FFmpegTool& ffmpeg, const std::function<bool(uint64_t, uint64_t)>& progress,
                           MovieConvertReport* report, std::string* error)
{
    using namespace movie;
    auto fail = [error](const std::string& w) {
        if (error)
            *error = w;
        return false;
    };
    MovieConvertReport rep;
    rep.ffmpegVersion = ffmpeg.version;

    content::Bytes pmf;
    if (!content::ReadFileBytes(pmfPath, pmf))
        return fail("cannot read " + pmfPath);
    DemuxedMovie m;
    std::string err;
    if (!DemuxPsmf(pmf.data(), pmf.size(), &m, &err))
        return fail(fs::path(pmfPath).filename().string() + ": " + err);
    content::Bytes().swap(pmf);
    if (m.videoUnits.empty() || !m.sps.valid)
        return fail("the movie has no pictures");
    const int pictures = (int)m.videoUnits.size();
    const bool audio = !m.audioUnits.empty() && m.atrac.sampleRate > 0 && m.atrac.channels > 0;
    const uint64_t total = (uint64_t)pictures + (audio ? (uint64_t)pictures / 5 : 0);

    std::error_code ec;
    fs::remove_all(workDir, ec);
    fs::create_directories(workDir, ec);
    if (ec)
        return fail("cannot create " + workDir);
    struct Cleanup
    {
        std::string dir;
        ~Cleanup()
        {
            std::error_code e;
            fs::remove_all(dir, e);
        }
    } cleanup{ workDir };
    fs::path w(workDir);
    std::string h264 = (w / "video.h264").string(), at3 = (w / "audio.at3").string();
    std::string mjpeg = (w / "video.mjpeg").string(), pcm = (w / "audio.pcm").string();
    std::string log = (w / "ffmpeg.log").string(), prog = (w / "progress.txt").string();
    if (!WriteBytes(h264, m.video) || (audio && !WriteBytes(at3, MakeAtrac3PlusWav(m))))
        return fail("cannot write to " + workDir + " (disk full?)");
    std::vector<uint8_t>().swap(m.video);

    bool cancelled = false;
    auto keepGoing = [&](uint64_t base, bool video) {
        return [&, base, video]() {
            uint64_t done = base;
            if (video) {
                long long f = ProgressFrame(prog);
                if (f > 0)
                    done += (uint64_t)std::min<long long>(f, pictures);
            }
            if (progress && !progress(done, total))
                cancelled = true;
            return !cancelled;
        };
    };

    // Pictures: H.264 -> Motion JPEG. yuvj420p keeps the source's full range (older and newer FFmpeg
    // builds); a build without the yuvj formats gets yuv420p marked full range.
    const char* pixfmts[2][4] = { { "-pix_fmt", "yuvj420p", nullptr, nullptr }, { "-pix_fmt", "yuv420p", "-color_range", "pc" } };
    ProcessResult r;
    for (int attempt = 0; attempt < 2; attempt++) {
        std::vector<std::string> args = { ffmpeg.path, "-nostdin", "-hide_banner", "-v", "error", "-y", "-progress", prog,
                                          "-f", "h264", "-i", h264, "-map", "0:v:0", "-an", "-c:v", "mjpeg", "-q:v", "3" };
        for (const char* a : pixfmts[attempt])
            if (a)
                args.push_back(a);
        args.insert(args.end(), { "-f", "mjpeg", mjpeg });
        r = Run(args, log, keepGoing(0, true));
        if (cancelled)
            return fail("cancelled");
        if (r.started && r.exitCode == 0)
            break;
    }
    if (!r.started)
        return fail("FFmpeg did not start: " + r.error);
    if (r.exitCode != 0) {
        std::string t = LogTail(log);
        return fail("FFmpeg could not convert the pictures" + (t.empty() ? std::string() : ": " + t));
    }
    content::Bytes jpegs;
    if (!content::ReadFileBytes(mjpeg, jpegs))
        return fail("FFmpeg wrote no pictures");
    std::vector<std::pair<size_t, size_t>> split;
    if (!SplitJpegStream(jpegs.data(), jpegs.size(), &split, &err))
        return fail(err);
    if ((int)split.size() != pictures)
        return fail("FFmpeg returned " + std::to_string(split.size()) + " pictures, the movie has " + std::to_string(pictures));
    JpegHeader jh;
    if (!ReadJpegHeader(jpegs.data() + split[0].first, split[0].second, &jh, &err))
        return fail("picture 0: " + err);
    if (jh.width != m.sps.width || jh.height != m.sps.height)
        return fail("FFmpeg returned pictures of " + std::to_string(jh.width) + "x" + std::to_string(jh.height) + ", the movie has " +
                    std::to_string(m.sps.width) + "x" + std::to_string(m.sps.height));
    {
        JpegDecoder dec;
        JpegImage img;
        for (size_t i : { (size_t)0, split.size() - 1 })
            if (!dec.Decode(jpegs.data() + split[i].first, split[i].second, &img, &err))
                return fail("picture " + std::to_string(i) + " from FFmpeg does not decode: " + err);
    }
    if (progress && !progress((uint64_t)pictures, total))
        return fail("cancelled");

    // Sound: ATRAC3plus -> 16-bit PCM. asetpts renumbers the timestamps (the RIFF demuxer hands two
    // frames per packet with the duration of one; without it the PCM muxer complains, harmlessly
    // in FFmpeg 9, but older builds may drop data).
    content::Bytes pcmData;
    MovieInfo info;
    if (audio) {
        std::vector<std::string> args = { ffmpeg.path, "-nostdin", "-hide_banner", "-v", "error", "-y", "-i", at3,
                                          "-map", "0:a:0", "-vn", "-af", "asetpts=N/SR/TB", "-c:a", "pcm_s16le",
                                          "-ac", std::to_string(m.atrac.channels), "-ar", std::to_string(m.atrac.sampleRate),
                                          "-f", "s16le", pcm };
        r = Run(args, log, keepGoing((uint64_t)pictures, false));
        if (cancelled)
            return fail("cancelled");
        if (!r.started)
            return fail("FFmpeg did not start: " + r.error);
        if (r.exitCode != 0) {
            std::string t = LogTail(log);
            return fail("FFmpeg could not convert the sound" + (t.empty() ? std::string() : ": " + t));
        }
        if (!content::ReadFileBytes(pcm, pcmData) || pcmData.empty())
            return fail("FFmpeg wrote no sound");
        size_t frameBytes = 2 * (size_t)m.atrac.channels;
        rep.audioFrames = (int64_t)(pcmData.size() / frameBytes);
        rep.audioExpected = (int64_t)m.audioUnits.size() * m.atrac.samplesPerFrame;
        if (rep.audioFrames < rep.audioExpected / 2 || rep.audioFrames > rep.audioExpected + m.atrac.samplesPerFrame)
            return fail("FFmpeg returned " + std::to_string(rep.audioFrames) + " sound samples, about " +
                        std::to_string(rep.audioExpected) + " were expected");
        info.audioRate = m.atrac.sampleRate;
        info.audioChannels = m.atrac.channels;
        // The first decoded sample belongs to the first ATRAC3plus frame's time (FFmpeg 9 returns
        // every sample, no start delay added or removed: MOVIE.md "Sound start"). A build that drops
        // samples at the start (a decoder delay it trims) starts that much later.
        int64_t trimmed = std::max<int64_t>(0, rep.audioExpected - rep.audioFrames);
        info.audioOffsetUs = TicksToUs(m.audioUnits[0].displayPts - m.videoUnits[0].displayPts) +
                             trimmed * 1000000 / m.atrac.sampleRate;
    }

    info.width = m.sps.width;
    info.height = m.sps.height;
    info.sarWidth = m.sps.sarWidth > 0 ? m.sps.sarWidth : 1;
    info.sarHeight = m.sps.sarHeight > 0 ? m.sps.sarHeight : 1;
    info.fullRange = true;   // Motion JPEG from yuvj420p / yuv420p + pc range
    int64_t num = 30000, den = 1001;
    if (m.sps.timeScale && m.sps.numUnitsInTick) {
        num = m.sps.timeScale;
        den = 2 * (int64_t)m.sps.numUnitsInTick;
    } else if (m.frameDuration > 0) {
        num = 90000;
        den = m.frameDuration;
    }
    int64_t g = Gcd(num, den);
    info.fpsNum = (int)(num / g);
    info.fpsDen = (int)(den / g);
    std::vector<int64_t> times;
    int64_t t0 = m.videoUnits[0].displayPts;
    for (int i = 0; i < pictures; i++) {
        int64_t d = m.videoUnits[(size_t)i].displayPts;
        times.push_back(d == kNoPts || t0 == kNoPts ? (int64_t)i * 1000000 * info.fpsDen / info.fpsNum : TicksToUs(d - t0));
        if (i > 0 && times[(size_t)i] < times[(size_t)i - 1])
            times[(size_t)i] = times[(size_t)i - 1];
    }

    std::string partial = outPath + ".partial";
    if (!WriteMovieFile(partial, info, jpegs.data(), split, times, pcmData.data(), pcmData.size(), &err)) {
        fs::remove(partial, ec);
        return fail(err);
    }
    fs::rename(partial, outPath, ec);
    if (ec) {
        fs::remove(outPath, ec);
        fs::rename(partial, outPath, ec);
        if (ec) {
            fs::remove(partial, ec);
            return fail("cannot write " + outPath);
        }
    }
    rep.pictures = pictures;
    rep.width = info.width;
    rep.height = info.height;
    rep.jpegBytes = jpegs.size();
    rep.audioOffsetUs = info.audioOffsetUs;
    rep.fileBytes = (uint64_t)fs::file_size(outPath, ec);
    if (progress)
        progress(total, total);
    if (report)
        *report = rep;
    return true;
}

// ---- the importer's slot ----------------------------------------------------------------------

bool IntroMovieConverterReady(std::string* waitingFor)
{
    if (FindFFmpeg().Found())
        return true;
    if (waitingFor)
        *waitingFor = "FFmpeg not found; the intro movie is converted once it is installed";
    return false;
}

bool ConvertIntroMovie(const ConvertJob& job, std::string* error)
{
    std::string pmf;
    for (const std::string& in : job.inputs)
        if (EqualsNoCase(fs::path(in).extension().string(), ".pmf")) {
            pmf = in;
            break;
        }
    if (pmf.empty()) {
        if (error)
            *error = "no PSP movie stored";
        return false;
    }
    FFmpegTool ff = FindFFmpeg();
    if (!ff.Found()) {
        if (error)
            *error = "FFmpeg not found";
        return false;
    }
    std::error_code ec;
    fs::create_directories(job.paths->MovieDir(), ec);
    std::string out = (fs::path(job.paths->MovieDir()) / (std::string(kIntroMovieName) + movie::kMovieFileExtension)).string();
    std::string work = (fs::path(job.paths->MovieDir()) / "convert.partial").string();
    if (job.observer)
        job.observer->OnStage("Converting the intro movie");
    auto progress = [&job](uint64_t done, uint64_t total) {
        if (job.observer)
            job.observer->OnProgress(done, total, "Intro movie");
        return !(job.cancel && job.cancel->load());
    };
    return ConvertPmfToMovieFile(pmf, out, work, ff, progress, nullptr, error);
}

} } }
