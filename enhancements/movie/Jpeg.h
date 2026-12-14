// A small baseline JPEG decoder for the converted intro movie (content/MOVIE.md): the pictures the
// importer makes with the player's own FFmpeg are Motion JPEG (one baseline JPEG per picture,
// 4:2:0, full range). Our own code, MIT like the rest of enhancements/; no third-party code.
//
// What it reads (ITU-T T.81): SOF0 / SOF1 (sequential DCT, Huffman, 8-bit samples), one or three
// components with sampling factors 1 or 2 (4:2:0, 4:2:2, 4:4:4, 4:4:0, grey), any number of
// scans in component order (interleaved or not), DQT (8 or 16-bit), DHT, DRI restart intervals,
// APPn / COM skipped. Refused with a message: progressive, lossless, arithmetic coding, 12-bit,
// DNL. Output: one plane per component at its own resolution (no colour conversion; the movie
// path hands Y'CbCr to the output, movie/Yuv.h converts where needed).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace movie {

struct JpegImage
{
    int width = 0, height = 0;
    int components = 0;               // 1 (grey) or 3 (Y'CbCr)
    int hmax = 1, vmax = 1;           // largest sampling factors
    struct Plane
    {
        int h = 1, v = 1;             // sampling factors
        int width = 0, height = 0;    // samples that belong to the picture: ceil(width * h / hmax) ...
        int stride = 0;               // allocated row length (whole blocks of the MCU grid)
        std::vector<uint8_t> data;    // stride * (allocated rows), rows beyond `height` are padding
    } planes[3];
};

// Header facts without decoding the picture (the converter checks size and layout with it).
struct JpegHeader
{
    int width = 0, height = 0, components = 0;
    int h[3] = { 0, 0, 0 }, v[3] = { 0, 0, 0 };
    int sof = -1;                     // SOF marker number (0 = baseline)
};
bool ReadJpegHeader(const uint8_t* p, size_t n, JpegHeader* out, std::string* err);

class JpegDecoder
{
public:
    // Decodes one picture into `out` (its planes are reused between calls). False with a message on
    // anything it does not read or on damaged data.
    bool Decode(const uint8_t* p, size_t n, JpegImage* out, std::string* err);

private:
    struct Huffman
    {
        bool defined = false;
        // Fast path: the next 9 bits -> (length << 8) | symbol, 0 = longer code.
        uint16_t fast[512];
        // Canonical code tables by length (1..16): codes of length l are mincode[l] .. maxcode[l].
        int32_t maxcode[18];
        int32_t valptr[17];
        int32_t mincode[17];
        uint8_t symbols[256];
    };
    struct Component
    {
        int id = 0, h = 1, v = 1, tq = 0;
        int td = 0, ta = 0;           // table selectors of the current scan
        int dcPred = 0;
    };
    bool BuildHuffman(Huffman& t, const uint8_t counts[16], const uint8_t* symbols, int nsym, std::string* err);
    int DecodeSymbol(const Huffman& t);
    int Receive(int s);
    bool DecodeBlock(Component& c, uint8_t* dst, int stride);
    void Fill();
    bool Scan(const uint8_t* p, size_t n, size_t* pos, const int* scomp, int ns, JpegImage* out, std::string* err);

    uint16_t m_q[4][64];              // quantisation tables in zigzag order
    bool m_qDefined[4] = { false, false, false, false };
    Huffman m_dc[4], m_ac[4];
    Component m_comp[3];
    int m_ncomp = 0;
    int m_restart = 0;

    // Entropy-coded data reader.
    const uint8_t* m_p = nullptr;
    size_t m_n = 0, m_pos = 0;
    uint64_t m_bits = 0;
    int m_nbits = 0;
    bool m_marker = false;            // a marker stopped the data: zeros are fed from here on
    int m_pad = 0;                    // zero bytes fed after the data ended (reading them = damage)
};

// Splits a Motion JPEG stream (pictures back to back, as FFmpeg's "mjpeg" output writes them) into
// pictures: offset and size of each SOI .. EOI. False with a message on damage.
bool SplitJpegStream(const uint8_t* p, size_t n, std::vector<std::pair<size_t, size_t>>* out, std::string* err);

} } }
