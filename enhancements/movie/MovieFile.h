// The converted movie file (content/movie/<Name>.pmrmovie) and its decoder for the player.
//
// The importer makes it once from the player's own PSP Intro.pmf with the player's own FFmpeg
// (import/MovieConvert.h); the enhanced build plays it with our own code: baseline JPEG pictures
// (movie/Jpeg.h) and 16-bit PCM. Format (content/MOVIE.md "The converted movie file"), all
// integers little-endian:
//
//   0   8  magic "PMRMOVIE"
//   8   4  format version (1)
//   12  4  header size (96)
//   16  4  width, 20 height (pixels)
//   24  2  sample aspect width, 26 height
//   28  4  nominal picture rate numerator, 32 denominator
//   36  4  picture count
//   40  1  picture codec (1 = baseline JPEG, one picture per entry)
//   41  1  full range (1) or limited (0) Y'CbCr, BT.601
//   42  1  sound codec (0 = none, 1 = 16-bit signed PCM, interleaved)
//   43  1  sound channels
//   44  4  sound sample rate
//   48  8  sound offset in microseconds (signed): when the first sample plays relative to the first
//          picture; negative = the sound starts first (the PSP intro: -54,789)
//   56  8  sound length in sample frames
//   64  8  offset of the picture index
//   72  8  offset of the sound data, 80 8 its size in bytes
//   88  8  reserved (0)
//   index: picture count entries of 24 bytes: 8 offset of the JPEG data, 4 its size, 4 reserved,
//          8 display time in microseconds from the first picture (signed, increasing)
//   then the JPEG pictures back to back, then the sound.
#pragma once

#include "movie/Jpeg.h"
#include "movie/MoviePlayer.h"

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace movie {

const char* const kMovieFileExtension = ".pmrmovie";
const int kMovieFileVersion = 1;
const int kMovieHeaderSize = 96;
const int kMovieIndexEntrySize = 24;

struct MovieFileHeader
{
    MovieInfo info;
    int pictures = 0;
    int64_t audioFrames = 0;
    uint64_t indexOffset = 0, audioOffset = 0, audioBytes = 0;
};

struct MovieFilePicture
{
    uint64_t offset = 0;
    uint32_t size = 0;
    int64_t timeUs = 0;
};

// Builds the file in memory: pictures (JPEG bytes) with their times, then interleaved PCM.
// info.audioRate / audioChannels = 0 for a movie without sound.
std::vector<uint8_t> WriteMovieFile(const MovieInfo& info, const std::vector<std::vector<uint8_t>>& jpegs,
                                    const std::vector<int64_t>& timesUs, const int16_t* pcm, int64_t pcmFrames);
// The same written straight to `path` (pictures given as ranges of one buffer: the Motion JPEG
// stream FFmpeg wrote). The PCM is read from `pcm` (bytes, little-endian). False on a write error.
bool WriteMovieFile(const std::string& path, const MovieInfo& info, const uint8_t* jpegData,
                    const std::vector<std::pair<size_t, size_t>>& jpegs, const std::vector<int64_t>& timesUs,
                    const uint8_t* pcm, size_t pcmBytes, std::string* err);

bool ParseMovieHeader(const uint8_t* p, size_t n, uint64_t fileSize, MovieFileHeader* out, std::string* err);

// IMovieDecoder over a .pmrmovie: reads one picture at a time (the file stays open), decodes it
// with JpegDecoder and hands Y'CbCr 4:2:0 to the player (4:2:2 / 4:4:4 / grey pictures are
// reduced to 4:2:0 here). The sound is read in pieces as the player asks for it.
class MovieFileDecoder : public IMovieDecoder
{
public:
    ~MovieFileDecoder() override;
    // From a file, or from bytes in memory (tests). False with a message if the file is not a
    // movie this build reads.
    bool Open(const std::string& path, std::string* err);
    bool OpenMemory(std::vector<uint8_t> bytes, std::string* err);

    const MovieInfo& Info() const override { return m_head.info; }
    bool NextFrame(VideoFrame* out) override;
    int ReadAudio(int16_t* out, int frames) override;
    bool Failed() const override { return m_failed; }
    const std::string& Error() const { return m_err; }

    int Pictures() const { return m_head.pictures; }
    // Random access (tools, tests): decodes picture i without moving the playback position.
    bool DecodePicture(int i, VideoFrame* out);

private:
    bool Load(std::string* err);
    bool ReadAt(uint64_t off, void* dst, size_t n);
    bool Fail(const std::string& what);

    std::FILE* m_file = nullptr;
    std::vector<uint8_t> m_mem;
    bool m_inMemory = false;
    uint64_t m_size = 0;
    MovieFileHeader m_head;
    std::vector<MovieFilePicture> m_index;
    int m_next = 0;
    int64_t m_audioPos = 0;           // sample frames handed out
    std::vector<uint8_t> m_jpeg;
    JpegDecoder m_jpegDecoder;
    JpegImage m_image;
    std::vector<uint8_t> m_u, m_v;    // chroma reduced to 4:2:0 (or grey), when the picture is not 4:2:0
    std::vector<uint8_t> m_pcmBytes;
    bool m_failed = false;
    std::string m_err;
};

// The installed movie `name` ("Intro") in `movieDir` (content/movie/): <name>.pmrmovie, the name
// compared without regard to case. nullptr if there is none or it does not open.
std::unique_ptr<IMovieDecoder> OpenInstalledMovie(const std::string& movieDir, const std::string& name, std::string* err = nullptr);
// A MovieOpener (movie/MoviePlayer.h) over OpenInstalledMovie, for EnhancedFMVideo.
MovieOpener InstalledMovieOpener(const std::string& movieDir);

} } }
