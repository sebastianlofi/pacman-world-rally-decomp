// pmr_movie: inspect, demux and convert the player's PSP intro movie (movies/PSP/Intro.pmf).
//
//   pmr_movie info    <Intro.pmf>             header, streams, timing, codec parameters
//   pmr_movie demux   <Intro.pmf> <outbase>   writes <outbase>.h264 (Annex B) and <outbase>.at3
//                                             (ATRAC3plus in RIFF), the inputs a decoder reads
//   pmr_movie convert <Intro.pmf> <out.pmrmovie> [--ffmpeg <path>]
//                                             what the importer does: the player's own FFmpeg
//                                             (found like the importer finds it, or the path given)
//   pmr_movie check   <file.pmrmovie>         header, decodes every picture with our JPEG decoder
//   pmr_movie frames  <file.pmrmovie> <out.yuv> [<out.pcm>]
//                                             our decode as raw yuv420p (+ the PCM), for comparisons
//
// Reads the player's own file only; writes only where asked. content/MOVIE.md.
#include "import/MovieConvert.h"
#include "movie/MovieFile.h"
#include "movie/Psmf.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace pmr::enh::movie;
namespace import = pmr::enh::import;

static bool ReadFile(const char* path, std::vector<uint8_t>& out)
{
    std::FILE* f = std::fopen(path, "rb");
    if (!f)
        return false;
    std::fseek(f, 0, SEEK_END);
    long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? (size_t)n : 0);
    bool ok = n >= 0 && std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}

static bool WriteFile(const std::string& path, const std::vector<uint8_t>& data)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    return std::fclose(f) == 0 && ok;
}

static const char* KindName(PsmfStreamKind k)
{
    switch (k) {
    case PsmfStreamKind::Avc: return "AVC (H.264)";
    case PsmfStreamKind::Atrac3Plus: return "ATRAC3plus";
    case PsmfStreamKind::Pcm: return "PCM";
    default: return "unknown";
    }
}

static int Info(const DemuxedMovie& m)
{
    const PsmfHeader& h = m.header;
    std::printf("PSMF version %s, stream data at 0x%X (%u bytes)\n", h.version.c_str(), h.streamOffset, h.streamSize);
    std::printf("presentation %lld .. %lld (90 kHz) = %.3f s\n", (long long)h.startPts, (long long)h.endPts,
                (double)(h.endPts - h.startPts) / kPtsClock);
    for (size_t i = 0; i < h.streams.size(); i++) {
        const PsmfStream& s = h.streams[i];
        std::printf("stream %zu: id 0x%02X/0x%02X %s", i, s.streamId, s.privateId, KindName(s.kind));
        if (s.kind == PsmfStreamKind::Avc)
            std::printf(", %dx%d, EP map %u entries at 0x%X", s.width, s.height, s.epMapEntries, s.epMapOffset);
        else
            std::printf(", %d channels, rate code %d (%d Hz)", s.channels, s.rateCode, s.sampleRate);
        std::printf("\n");
    }
    std::printf("program stream: %d packs, %d packets\n", m.packs, m.pesPackets);
    int idr = 0, withPts = 0;
    for (const VideoUnit& v : m.videoUnits) {
        idr += v.idr;
        withPts += v.pts != kNoPts;
    }
    const H264Sps& s = m.sps;
    std::printf("video: %zu bytes, %zu pictures (%d IDR, %d with PTS)\n", m.video.size(), m.videoUnits.size(), idr, withPts);
    if (s.valid) {
        std::printf("  SPS: profile %d, level %d.%d, %dx%d, chroma %d, %d-bit, poc type %d, %d ref frames, %s range\n",
                    s.profile, s.level / 10, s.level % 10, s.width, s.height, s.chromaFormat, s.bitDepthLuma, s.pocType,
                    s.maxRefFrames, s.fullRange ? "full" : "limited");
        if (s.timeScale)
            std::printf("  timing: %u / (2 x %u) = %.3f fps, %lld ticks per picture\n", s.timeScale, s.numUnitsInTick,
                        s.timeScale / (2.0 * s.numUnitsInTick), (long long)m.frameDuration);
    }
    if (!m.videoUnits.empty())
        std::printf("  first / last display PTS %lld / %lld\n", (long long)m.videoUnits.front().displayPts,
                    (long long)m.videoUnits.back().displayPts);
    if (!m.audioUnits.empty()) {
        const Atrac3PlusInfo& a = m.atrac;
        int withApts = 0;
        for (const AudioUnit& u : m.audioUnits)
            withApts += u.pts != kNoPts;
        std::printf("audio: ATRAC3plus %d Hz, %d channels, params %02X %02X, %d bytes x %zu frames (%d with PTS) = %.3f s, %.1f kbit/s\n",
                    a.sampleRate, a.channels, a.params[0], a.params[1], a.frameBytes, m.audioUnits.size(), withApts,
                    (double)m.audioUnits.size() * a.samplesPerFrame / a.sampleRate,
                    a.frameBytes * 8.0 * a.sampleRate / a.samplesPerFrame / 1000.0);
        std::printf("  first / last display PTS %lld / %lld\n", (long long)m.audioUnits.front().displayPts,
                    (long long)m.audioUnits.back().displayPts);
    }
    return 0;
}

static int Convert(int argc, char** argv)
{
    import::FFmpegTool ff;
    std::string why;
    if (argc >= 6 && std::strcmp(argv[4], "--ffmpeg") == 0) {
        if (!import::ProbeFFmpeg(argv[5], &ff, &why)) {
            std::fprintf(stderr, "%s\n", why.c_str());
            return 1;
        }
    } else {
        ff = import::FindFFmpeg();
        if (!ff.Found()) {
            std::fprintf(stderr, "FFmpeg not found (looked in the PATH and the usual install folders)\n");
            return 1;
        }
    }
    std::printf("FFmpeg %s: %s\n", ff.version.c_str(), ff.path.c_str());
    std::string out = argv[3];
    import::MovieConvertReport rep;
    std::string err;
    auto t0 = std::chrono::steady_clock::now();
    if (!import::ConvertPmfToMovieFile(argv[2], out, out + ".work", ff, nullptr, &rep, &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("wrote %s: %llu bytes (%d pictures %dx%d, %llu bytes of JPEG; %lld sound frames, %lld expected; sound offset %lld us) in %.2f s\n",
                out.c_str(), (unsigned long long)rep.fileBytes, rep.pictures, rep.width, rep.height,
                (unsigned long long)rep.jpegBytes, (long long)rep.audioFrames, (long long)rep.audioExpected,
                (long long)rep.audioOffsetUs, s);
    return 0;
}

static int Check(int argc, char** argv)
{
    MovieFileDecoder d;
    std::string err;
    if (!d.Open(argv[2], &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    const MovieInfo& i = d.Info();
    std::printf("%dx%d, SAR %d:%d, %s range, %d / %d fps, %d pictures; sound %d Hz x %d, offset %lld us\n", i.width, i.height,
                i.sarWidth, i.sarHeight, i.fullRange ? "full" : "limited", i.fpsNum, i.fpsDen, d.Pictures(), i.audioRate,
                i.audioChannels, (long long)i.audioOffsetUs);
    std::FILE* yuv = argc >= 4 ? std::fopen(argv[3], "wb") : nullptr;
    if (argc >= 4 && !yuv) {
        std::fprintf(stderr, "cannot write %s\n", argv[3]);
        return 1;
    }
    auto t0 = std::chrono::steady_clock::now();
    VideoFrame f;
    int n = 0;
    int64_t last = 0;
    while (d.NextFrame(&f)) {
        last = f.timeUs;
        if (yuv) {
            for (int y = 0; y < f.height; y++)
                std::fwrite(f.y + (size_t)y * f.strideY, 1, (size_t)f.width, yuv);
            int cw = (f.width + 1) / 2, ch = (f.height + 1) / 2;
            for (int y = 0; y < ch; y++)
                std::fwrite(f.u + (size_t)y * f.strideU, 1, (size_t)cw, yuv);
            for (int y = 0; y < ch; y++)
                std::fwrite(f.v + (size_t)y * f.strideV, 1, (size_t)cw, yuv);
        }
        n++;
    }
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (yuv)
        std::fclose(yuv);
    if (d.Failed()) {
        std::fprintf(stderr, "%s\n", d.Error().c_str());
        return 1;
    }
    std::printf("decoded %d pictures in %.2f s (%.1f per second), last at %.3f s\n", n, s, n / (s > 0 ? s : 1), last / 1e6);
    if (argc >= 5) {
        std::FILE* pcm = std::fopen(argv[4], "wb");
        if (!pcm) {
            std::fprintf(stderr, "cannot write %s\n", argv[4]);
            return 1;
        }
        std::vector<int16_t> buf(4096 * (size_t)(i.audioChannels ? i.audioChannels : 1));
        long long total = 0;
        int got;
        while ((got = d.ReadAudio(buf.data(), 4096)) > 0) {
            for (int k = 0; k < got * i.audioChannels; k++) {
                uint8_t b[2] = { (uint8_t)((uint16_t)buf[(size_t)k] & 0xFF), (uint8_t)((uint16_t)buf[(size_t)k] >> 8) };
                std::fwrite(b, 1, 2, pcm);
            }
            total += got;
        }
        std::fclose(pcm);
        std::printf("sound: %lld sample frames = %.3f s\n", total, i.audioRate ? (double)total / i.audioRate : 0.0);
    }
    return 0;
}

int main(int argc, char** argv)
{
    const char* cmd = argc >= 2 ? argv[1] : "";
    bool ok = (!std::strcmp(cmd, "info") && argc >= 3) || (!std::strcmp(cmd, "demux") && argc >= 4) ||
              (!std::strcmp(cmd, "convert") && argc >= 4) || (!std::strcmp(cmd, "check") && argc >= 3) ||
              (!std::strcmp(cmd, "frames") && argc >= 4);
    if (!ok) {
        std::fprintf(stderr, "usage:\n  pmr_movie info <file.pmf>\n  pmr_movie demux <file.pmf> <outbase>\n"
                             "  pmr_movie convert <file.pmf> <out.pmrmovie> [--ffmpeg <path>]\n  pmr_movie check <file.pmrmovie>\n"
                             "  pmr_movie frames <file.pmrmovie> <out.yuv> [<out.pcm>]\n");
        return 2;
    }
    if (!std::strcmp(cmd, "convert"))
        return Convert(argc, argv);
    if (!std::strcmp(cmd, "check"))
        return Check(2 + 1, argv);
    if (!std::strcmp(cmd, "frames"))
        return Check(argc, argv);
    std::vector<uint8_t> file;
    if (!ReadFile(argv[2], file)) {
        std::fprintf(stderr, "cannot read %s\n", argv[2]);
        return 1;
    }
    DemuxedMovie m;
    std::string err;
    if (!DemuxPsmf(file.data(), file.size(), &m, &err)) {
        std::fprintf(stderr, "%s: %s\n", argv[2], err.c_str());
        return 1;
    }
    if (std::strcmp(argv[1], "info") == 0)
        return Info(m);
    std::string base = argv[3];
    if (!WriteFile(base + ".h264", m.video)) {
        std::fprintf(stderr, "cannot write %s.h264\n", base.c_str());
        return 1;
    }
    std::printf("wrote %s.h264 (%zu bytes, %zu pictures)\n", base.c_str(), m.video.size(), m.videoUnits.size());
    std::vector<uint8_t> wav = MakeAtrac3PlusWav(m);
    if (!wav.empty()) {
        if (!WriteFile(base + ".at3", wav)) {
            std::fprintf(stderr, "cannot write %s.at3\n", base.c_str());
            return 1;
        }
        std::printf("wrote %s.at3 (%zu bytes, %zu frames)\n", base.c_str(), wav.size(), m.audioUnits.size());
    }
    return 0;
}
