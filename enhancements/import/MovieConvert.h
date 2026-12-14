// The intro movie converter (content/MOVIE.md "Conversion"): the player's PSP Intro.pmf becomes
// content/movie/Intro.pmrmovie (movie/MovieFile.h), decoded once with the player's OWN FFmpeg.
//
// FFmpeg is never shipped, bundled or downloaded by this program. The importer looks for the
// `ffmpeg` program the player may already have (the PATH, then the usual install folders of the
// OS) and runs it as a separate program (import/Process.h). Without a usable FFmpeg the movie
// stays pending without any message, the game behaves like the PC original (no intro movie),
// and the movie is converted by the next import or game start that finds FFmpeg.
//
//   our demuxer (movie/Psmf.h)  Intro.pmf -> video.h264 (Annex B) + audio.at3 (ATRAC3plus in RIFF)
//   ffmpeg                      video.h264 -> video.mjpeg (Motion JPEG, q 3, 4:2:0, full range)
//                               audio.at3  -> audio.pcm (16-bit PCM; timestamps renumbered)
//   checks                      picture count and size, every picture split, the first and the
//                               last picture decoded by our JPEG decoder, sound length
//   WriteMovieFile              header, picture index with the PSMF display times, pictures, PCM
#pragma once

#include "import/Importer.h"
#include "import/Process.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace import {

const char* const kIntroMovieName = "Intro";

struct FFmpegTool
{
    std::string path;
    std::string version;            // "9.0.1" (from the banner), may be empty
    bool Found() const { return !path.empty(); }
};

// Where FFmpeg is looked for, in order (existence not checked): every PATH entry, then the usual
// install folders of this OS (macOS: Homebrew, MacPorts; Linux: /usr/bin, /usr/local/bin,
// Linuxbrew, ~/.local/bin, /snap/bin; Windows: WinGet, Scoop, Chocolatey, Program Files\ffmpeg,
// C:\ffmpeg). `env` reads an environment variable (tests); empty = std::getenv.
std::vector<std::string> FFmpegCandidates(const std::function<const char*(const char*)>& env = nullptr);

// Runs `<path> -codecs` and accepts it if it is FFmpeg with the H.264 and ATRAC3plus decoders and
// the Motion JPEG and 16-bit PCM encoders.
bool ProbeFFmpeg(const std::string& path, FFmpegTool* out, std::string* why = nullptr);

// The first usable candidate. A found FFmpeg is remembered for this run of the program; a missing
// one is looked for again on the next call (the player may install it while the game runs).
FFmpegTool FindFFmpeg();
void ForgetFFmpeg();

struct MovieConvertReport
{
    int pictures = 0;
    int width = 0, height = 0;
    uint64_t jpegBytes = 0;
    int64_t audioFrames = 0;        // PCM sample frames FFmpeg returned
    int64_t audioExpected = 0;      // ATRAC3plus frames * samples per frame
    int64_t audioOffsetUs = 0;      // written to the file
    uint64_t fileBytes = 0;
    std::string ffmpegVersion;
};

// The whole conversion of one .pmf into one .pmrmovie. `workDir` is created and removed. `progress`
// (may be empty) gets (done, total) and returns false to cancel.
bool ConvertPmfToMovieFile(const std::string& pmfPath, const std::string& outPath, const std::string& workDir,
                           const FFmpegTool& ffmpeg, const std::function<bool(uint64_t, uint64_t)>& progress,
                           MovieConvertReport* report, std::string* error);

// The importer's IntroMovie converter (Importer.cpp's slot) and its readiness check: not ready =
// no usable FFmpeg (the item then stays pending with `waitingFor` as the manifest note).
bool ConvertIntroMovie(const ConvertJob& job, std::string* error);
bool IntroMovieConverterReady(std::string* waitingFor);

// Tests: replace how programs are run and where FFmpeg is looked for (empty = the real ones).
typedef std::function<ProcessResult(const std::vector<std::string>& args, const std::string& logPath,
                                    const std::function<bool()>& keepGoing)> ProcessRunner;
void SetProcessRunnerForTests(ProcessRunner runner);
void SetFFmpegCandidatesForTests(std::function<std::vector<std::string>()> candidates);

} } }
