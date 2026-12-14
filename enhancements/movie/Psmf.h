// PSMF (PSP movie format, .pmf) demuxer: splits the player's PSP intro movie
// (movies/PSP/Intro.pmf) into its H.264 video and ATRAC3plus audio elementary streams, with
// timestamps. Format notes and the playback design: content/MOVIE.md. No decoding here.
//
// Layout (all big-endian; checked on the PSP EU v1.03 Intro.pmf, MOVIE.md "The file"):
//   0x000  "PSMF", version "0014" / "0015"
//   0x008  offset of the stream data (0x800), 0x00C its size
//   0x054  presentation start, 0x05A end (48-bit, 90 kHz)
//   0x080  number of streams; 16-byte entries from 0x082:
//            +0 stream id (0xE0-0xEF video, 0xBD private stream 1), +1 private id (audio: 0x0n
//            ATRAC3plus channel n, 0x1n PCM), +4 EP map offset, +8 EP map entries (video),
//            +12 / +13 width / height in macroblocks (video), +14 channels, +15 rate code (audio)
//   0x800  an MPEG-2 program stream: pack headers (0x1BA), system headers (0x1BB), padding (0x1BE),
//          private stream 2 (0x1BF), video PES (0x1E0) and private stream 1 PES (0x1BD) whose payload
//          starts with 4 bytes {sub-stream id, 0, offset of the first ATRAC3plus frame starting in
//          this packet (16-bit, from the end of these 4 bytes)}.
//   ATRAC3plus frames carry an 8-byte header 0F D0 p0 p1 00 00 00 00; p0:p1 = the codec parameters
//   (3 bits rate code, 3 bits channel code, 10 bits (payload bytes / 8) - 1).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace movie {

const int64_t kNoPts = -1;            // a unit without its own timestamp
const int kPtsClock = 90000;          // MPEG system clock for PTS / DTS

enum class PsmfStreamKind { Avc, Atrac3Plus, Pcm, Unknown };

struct PsmfStream
{
    PsmfStreamKind kind = PsmfStreamKind::Unknown;
    uint8_t streamId = 0;             // PES stream id
    uint8_t privateId = 0;            // sub-stream id (private stream 1)
    int channel = 0;                  // low nibble: which video / audio stream of this kind
    // video
    int width = 0, height = 0;        // pixels (macroblocks * 16)
    uint32_t epMapOffset = 0, epMapEntries = 0;
    // audio
    int channels = 0;
    int rateCode = 0;                 // as stored (2 = 44100 Hz)
    int sampleRate = 0;               // 0 if the code is unknown
};

struct PsmfHeader
{
    std::string version;              // "0014", "0015"
    uint32_t streamOffset = 0;        // start of the program stream (0x800)
    uint32_t streamSize = 0;
    int64_t startPts = 0, endPts = 0; // presentation start / end, 90 kHz
    std::vector<PsmfStream> streams;
};

bool ParsePsmfHeader(const uint8_t* p, size_t n, PsmfHeader* out, std::string* err);

// --- MPEG-2 program stream ----------------------------------------------------------------

struct PesPacket
{
    uint8_t streamId = 0;
    int64_t pts = kNoPts, dts = kNoPts;
    const uint8_t* payload = nullptr; // after the PES header (private stream 1: before the sub-header)
    size_t payloadSize = 0;
    size_t fileOffset = 0;            // of the 00 00 01 xx start code
};

// Walks the packs and PES packets of a program stream held in memory.
class ProgramStreamReader
{
public:
    ProgramStreamReader(const uint8_t* p, size_t n, size_t start) : m_p(p), m_n(n), m_pos(start) {}
    // Next PES packet (any stream id >= 0xBC, including padding and private stream 2).
    // False at the end (end code or end of data) or on an error (Error() not empty).
    bool Next(PesPacket* out);
    const std::string& Error() const { return m_err; }
    int Packs() const { return m_packs; }

private:
    bool Fail(const char* what);
    const uint8_t* m_p;
    size_t m_n;
    size_t m_pos;
    int m_packs = 0;
    std::string m_err;
};

// 33-bit timestamp from the 5-byte PES form.
int64_t ReadPesTimestamp(const uint8_t* b);

// --- H.264 ----------------------------------------------------------------------------------

// Removes emulation prevention bytes (00 00 03 -> 00 00).
std::vector<uint8_t> NalToRbsp(const uint8_t* p, size_t n);

struct H264Sps
{
    bool valid = false;
    int profile = 0, constraints = 0, level = 0;
    int chromaFormat = 1;
    int bitDepthLuma = 8, bitDepthChroma = 8;
    int pocType = 0;
    int maxRefFrames = 0;
    bool frameMbsOnly = true;
    int width = 0, height = 0;        // after cropping
    int codedWidth = 0, codedHeight = 0;
    // VUI
    bool fullRange = false;           // video_full_range_flag
    int colourPrimaries = 2, transfer = 2, matrix = 2;   // 2 = unspecified
    uint32_t numUnitsInTick = 0, timeScale = 0;          // frame rate = timeScale / (2 * numUnitsInTick)
    bool fixedFrameRate = false;
    int sarWidth = 1, sarHeight = 1;
};

// `nal` = one NAL unit without its start code (first byte = the NAL header, type 7).
bool ParseH264Sps(const uint8_t* nal, size_t n, H264Sps* out);

// --- demuxed movie --------------------------------------------------------------------------

struct VideoUnit                      // one access unit (picture) of the Annex B stream
{
    size_t offset = 0, size = 0;      // in DemuxedMovie::video, start code(s) included
    int64_t pts = kNoPts, dts = kNoPts;   // from the PES header if one starts in this unit's packet
    int64_t displayPts = kNoPts;      // pts, else interpolated (exact without picture reordering)
    bool idr = false;
};

struct AudioUnit                      // one ATRAC3plus frame
{
    size_t offset = 0;                // in DemuxedMovie::audio (payload only, no 8-byte header)
    int64_t pts = kNoPts;             // from the PES header (first frame starting in the packet)
    int64_t displayPts = kNoPts;      // pts, else interpolated from the nearest earlier one
};

struct Atrac3PlusInfo
{
    uint8_t params[2] = { 0, 0 };     // codec parameters from the frame header
    int sampleRate = 0;
    int channels = 0;
    int frameBytes = 0;               // payload bytes per frame (header excluded)
    int samplesPerFrame = 2048;
};

struct DemuxedMovie
{
    PsmfHeader header;
    int videoStream = -1, audioStream = -1;   // index into header.streams, -1 if absent
    std::vector<uint8_t> video;       // H.264 Annex B
    std::vector<VideoUnit> videoUnits;
    H264Sps sps;                      // the first SPS
    int64_t frameDuration = 0;        // 90 kHz ticks per picture (VUI; 0 if unknown)
    std::vector<uint8_t> audio;       // ATRAC3plus frames back to back, headers removed
    std::vector<AudioUnit> audioUnits;
    Atrac3PlusInfo atrac;
    int pesPackets = 0, packs = 0;
};

// Demuxes the first AVC stream and the first ATRAC3plus stream of a whole .pmf held in memory.
bool DemuxPsmf(const uint8_t* p, size_t n, DemuxedMovie* out, std::string* err);

// Splits an Annex B stream into access units (at access unit delimiters, else at the first
// slice of a new picture or the SPS / PPS / SEI before it).
std::vector<VideoUnit> SplitAccessUnits(const uint8_t* p, size_t n);

// The audio as a RIFF WAVE file (WAVE_FORMAT_EXTENSIBLE with the ATRAC3plus sub-format, Sony's
// .at3 layout), the form decoders read ATRAC3plus from. Empty if there is no audio.
std::vector<uint8_t> MakeAtrac3PlusWav(const DemuxedMovie& m);

} } }
