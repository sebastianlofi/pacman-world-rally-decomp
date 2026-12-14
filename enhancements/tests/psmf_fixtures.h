// Synthetic PSMF files for the movie tests (test_movie.cpp, test_movie_convert.cpp): H.264 and
// ATRAC3plus framing only (no real pictures or sound), no game data.
#pragma once

#include "movie/Psmf.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace psmf_test {

using pmr::enh::movie::kNoPts;

typedef std::vector<uint8_t> Bytes;


class BitWriter
{
public:
    void U(int bits, uint32_t v)
    {
        for (int i = bits - 1; i >= 0; i--)
            Bit((v >> i) & 1);
    }
    void Ue(uint32_t v)
    {
        uint32_t x = v + 1;
        int len = 0;
        while ((x >> len) > 1)
            len++;
        U(len, 0);
        U(len + 1, x);
    }
    void Se(int32_t v) { Ue(v > 0 ? (uint32_t)(2 * v - 1) : (uint32_t)(-2 * v)); }
    Bytes Rbsp()   // with the stop bit and alignment
    {
        Bit(1);
        while (m_n & 7)
            Bit(0);
        return m_b;
    }

private:
    void Bit(int b)
    {
        if ((m_n & 7) == 0)
            m_b.push_back(0);
        if (b)
            m_b.back() |= (uint8_t)(0x80 >> (m_n & 7));
        m_n++;
    }
    Bytes m_b;
    size_t m_n = 0;
};

inline Bytes Escape(const Bytes& rbsp)
{
    Bytes o;
    int zeros = 0;
    for (uint8_t b : rbsp) {
        if (zeros >= 2 && b <= 3) {
            o.push_back(3);
            zeros = 0;
        }
        o.push_back(b);
        zeros = b == 0 ? zeros + 1 : 0;
    }
    return o;
}

struct SpsDesc
{
    int profile = 77, level = 21;
    int mbw = 30, mbh = 17;
    int poc = 2;
    int cropBottom = 0;     // in chroma rows (2 luma rows for 4:2:0)
    bool vui = true, fullRange = true, timing = true;
    uint32_t units = 4004, scale = 240000;
};

inline Bytes BuildSps(const SpsDesc& d)
{
    BitWriter w;
    w.U(8, (uint32_t)d.profile);
    w.U(8, 0x40);
    w.U(8, (uint32_t)d.level);
    w.Ue(0);                 // sps id
    if (d.profile == 100) {
        w.Ue(1);             // chroma 4:2:0
        w.Ue(0);
        w.Ue(0);
        w.U(1, 0);
        w.U(1, 0);           // no scaling matrix
    }
    w.Ue(0);                 // log2_max_frame_num_minus4
    w.Ue((uint32_t)d.poc);
    if (d.poc == 0)
        w.Ue(2);
    w.Ue(1);                 // max_num_ref_frames
    w.U(1, 0);
    w.Ue((uint32_t)d.mbw - 1);
    w.Ue((uint32_t)d.mbh - 1);
    w.U(1, 1);               // frame_mbs_only
    w.U(1, 0);               // direct_8x8_inference
    w.U(1, d.cropBottom ? 1 : 0);
    if (d.cropBottom) {
        w.Ue(0);
        w.Ue(0);
        w.Ue(0);
        w.Ue((uint32_t)d.cropBottom);
    }
    w.U(1, d.vui ? 1 : 0);
    if (d.vui) {
        w.U(1, 1);           // aspect_ratio_info_present
        w.U(8, 1);           // 1:1
        w.U(1, 0);           // overscan
        w.U(1, 1);           // video_signal_type_present
        w.U(3, 5);
        w.U(1, d.fullRange ? 1 : 0);
        w.U(1, 1);
        w.U(8, 6);
        w.U(8, 6);
        w.U(8, 6);
        w.U(1, 0);           // chroma_loc
        w.U(1, d.timing ? 1 : 0);
        if (d.timing) {
            w.U(32, d.units);
            w.U(32, d.scale);
            w.U(1, 1);
        }
        w.U(1, 0);           // nal_hrd
        w.U(1, 0);           // vcl_hrd
        w.U(1, 0);           // pic_struct_present
        w.U(1, 0);           // bitstream_restriction
    }
    Bytes nal = { 0x67 };
    Bytes e = Escape(w.Rbsp());
    nal.insert(nal.end(), e.begin(), e.end());
    return nal;
}

inline void Append(Bytes& a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); }
inline void Put16(Bytes& a, uint32_t v) { a.push_back((uint8_t)(v >> 8)); a.push_back((uint8_t)v); }

// Picture i of the synthetic stream: AUD (+ SPS + PPS + IDR slice for i == 0), else a P slice.
inline Bytes Picture(int i, const Bytes& sps, int sliceBytes)
{
    Bytes p = { 0, 0, 0, 1, 0x09, 0x10 };
    if (i == 0) {
        Append(p, { 0, 0, 0, 1 });
        Append(p, sps);
        Append(p, { 0, 0, 0, 1, 0x68, 0xCE, 0x38, 0x80 });
        Append(p, { 0, 0, 1, 0x65, 0x88 });
    } else {
        Append(p, { 0, 0, 1, 0x41, 0x9A });
    }
    p.insert(p.end(), (size_t)sliceBytes, (uint8_t)(0x50 + i));
    return p;
}

inline Bytes Ts(int prefix, int64_t t)
{
    return { (uint8_t)((prefix << 4) | (((t >> 30) & 7) << 1) | 1), (uint8_t)(t >> 22), (uint8_t)((((t >> 15) & 0x7F) << 1) | 1),
             (uint8_t)(t >> 7), (uint8_t)(((t & 0x7F) << 1) | 1) };
}

inline Bytes PackHeader(int stuffing)
{
    Bytes p = { 0, 0, 1, 0xBA, 0x44, 0x00, 0x04, 0x00, 0x04, 0x01, 0x01, 0x89, 0xC3, (uint8_t)(0xF8 | stuffing) };
    p.insert(p.end(), (size_t)stuffing, 0xFF);
    return p;
}

inline Bytes Pes(uint8_t id, const Bytes& payload, int64_t pts = kNoPts, int64_t dts = kNoPts)
{
    Bytes h = { 0x81, 0x00, 0x00 };
    if (pts != kNoPts && dts != kNoPts) {
        h[1] = 0xC0;
        Append(h, Ts(3, pts));
        Append(h, Ts(1, dts));
    } else if (pts != kNoPts) {
        h[1] = 0x80;
        Append(h, Ts(2, pts));
    }
    h[2] = (uint8_t)(h.size() - 3);
    Bytes p = { 0, 0, 1, id };
    Put16(p, (uint32_t)(h.size() + payload.size()));
    Append(p, h);
    Append(p, payload);
    return p;
}

inline Bytes RawPacket(uint8_t id, const Bytes& body)
{
    Bytes p = { 0, 0, 1, id };
    Put16(p, (uint32_t)body.size());
    Append(p, body);
    return p;
}

inline Bytes PsmfHeaderBytes(uint32_t streamSize, bool audio)
{
    Bytes h(0x800, 0);
    std::memcpy(h.data(), "PSMF0015", 8);
    h[8] = 0; h[9] = 0; h[10] = 0x08; h[11] = 0;
    h[12] = (uint8_t)(streamSize >> 24); h[13] = (uint8_t)(streamSize >> 16); h[14] = (uint8_t)(streamSize >> 8); h[15] = (uint8_t)streamSize;
    const uint8_t start[6] = { 0, 0, 0, 1, 0x5F, 0x90 }, end[6] = { 0, 0, 0, 2, 0x3F, 0x11 };
    std::memcpy(&h[0x54], start, 6);
    std::memcpy(&h[0x5A], end, 6);
    h[0x81] = audio ? 2 : 1;
    uint8_t* v = &h[0x82];
    v[0] = 0xE0; v[1] = 0; v[12] = 30; v[13] = 17;
    if (audio) {
        uint8_t* a = &h[0x92];
        a[0] = 0xBD; a[1] = 0x00; a[14] = 2; a[15] = 2;
    }
    return h;
}

struct Synthetic
{
    Bytes file;
    Bytes video;                         // the elementary stream as built
    Bytes audioPayload;                  // ATRAC3plus payloads without headers
    std::vector<size_t> pictureOffsets;
};

const int kPictures = 6;
const int kAudioFrames = 5;
const int kAt3Bytes = 744;               // params 28 5C: (0x5C + 1) * 8

inline Synthetic BuildPsmf(bool audio = true, bool corruptAudio = false)
{
    Synthetic s;
    SpsDesc d;
    Bytes sps = BuildSps(d);
    for (int i = 0; i < kPictures; i++) {
        s.pictureOffsets.push_back(s.video.size());
        Append(s.video, Picture(i, sps, 300 + 17 * i));
    }
    // Video packets of 200 bytes; each picture is longer, so at most one picture starts per packet.
    // PTS on the packets where pictures 0 and 3 start (with DTS on the first).
    std::vector<Bytes> vpk;
    for (size_t off = 0; off < s.video.size(); off += 200) {
        size_t n = std::min<size_t>(200, s.video.size() - off);
        Bytes chunk(s.video.begin() + off, s.video.begin() + off + n);
        int64_t pts = kNoPts, dts = kNoPts;
        if (off == 0)
            pts = 90000, dts = 90000 - 3003;
        if (s.pictureOffsets[3] >= off && s.pictureOffsets[3] < off + n)
            pts = 90000 + 3 * 3003;
        vpk.push_back(Pes(0xE0, chunk, pts, dts));
    }
    // Audio: 5 frames with their 8-byte headers, cut into packets of 2000 and 1760 bytes.
    Bytes raw;
    for (int f = 0; f < kAudioFrames; f++) {
        Append(raw, { 0x0F, 0xD0, 0x28, 0x5C, 0, 0, 0, 0 });
        if (corruptAudio && f == 3)
            raw[raw.size() - 7] = 0xC0;
        Bytes payload((size_t)kAt3Bytes, (uint8_t)(0xA0 + f));
        Append(raw, payload);
        Append(s.audioPayload, payload);
    }
    std::vector<Bytes> apk;
    {
        Bytes a0 = { 0x00, 0x00, 0x00, 0x00 };
        a0.insert(a0.end(), raw.begin(), raw.begin() + 2000);
        apk.push_back(Pes(0xBD, a0, 85069));
        Bytes a1 = { 0x00, 0x00, 0x01, 0x00 };   // first frame starting here: 2256 - 2000 = 256
        a1.insert(a1.end(), raw.begin() + 2000, raw.end());
        apk.push_back(Pes(0xBD, a1, 97608));
    }
    Bytes ps;
    Append(ps, PackHeader(0));
    Append(ps, RawPacket(0xBB, { 0x80, 0xC3, 0x51, 0x80, 0xF0, 0x7F, 0xB9, 0xE0, 0xFB, 0xBD, 0xE0, 0x08 }));
    Append(ps, RawPacket(0xBF, Bytes(20, 0x11)));
    size_t a = 0;
    for (size_t i = 0; i < vpk.size(); i++) {
        Append(ps, PackHeader(i % 3 == 1 ? 2 : 0));
        Append(ps, vpk[i]);
        if (audio && i % 4 == 0 && a < apk.size())
            Append(ps, apk[a++]);
        if (i % 5 == 2)
            Append(ps, RawPacket(0xBE, Bytes(30, 0xFF)));
    }
    while (audio && a < apk.size())
        Append(ps, apk[a++]);
    Append(ps, { 0, 0, 1, 0xB9 });
    ps.insert(ps.end(), 64, 0);   // sector padding after the end code
    s.file = PsmfHeaderBytes((uint32_t)ps.size(), audio);
    Append(s.file, ps);
    return s;
}

}
