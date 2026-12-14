#include "movie/Psmf.h"

#include <cstdio>
#include <cstring>

namespace pmr { namespace enh { namespace movie {

namespace {

uint16_t Be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
uint32_t Be32(const uint8_t* p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
int64_t Be48(const uint8_t* p) { return ((int64_t)Be16(p) << 32) | Be32(p + 2); }
void PutLe16(std::vector<uint8_t>& v, uint32_t x) { v.push_back((uint8_t)x); v.push_back((uint8_t)(x >> 8)); }
void PutLe32(std::vector<uint8_t>& v, uint32_t x) { PutLe16(v, x & 0xFFFF); PutLe16(v, x >> 16); }
void PutTag(std::vector<uint8_t>& v, const char* t) { v.insert(v.end(), t, t + 4); }

bool SetErr(std::string* err, const std::string& what)
{
    if (err)
        *err = what;
    return false;
}

std::string Hex(size_t v)
{
    char b[32];
    std::snprintf(b, sizeof(b), "0x%zX", v);
    return b;
}

// PSMF audio rate codes (only 2 seen; PSP movies are 44.1 kHz).
int RateFromCode(int code) { return code == 2 ? 44100 : 0; }

// ATRAC3plus codec parameter fields (the OMA / RIFF "codec params").
const int kAt3pRates[8] = { 32000, 44100, 48000, 88200, 96000, 0, 0, 0 };
const int kAt3pChannels[8] = { 0, 1, 2, 3, 4, 6, 7, 8 };

// Stream ids whose PES packets have no PES header extension (ISO 13818-1 2.4.3.7).
bool HasNoPesHeader(uint8_t id)
{
    return id == 0xBC || id == 0xBE || id == 0xBF || id == 0xF0 || id == 0xF1 || id == 0xFF || id == 0xF2 || id == 0xF8;
}

class BitReader
{
public:
    BitReader(const uint8_t* p, size_t n) : m_p(p), m_n(n) {}
    uint32_t U(int bits)
    {
        uint32_t v = 0;
        for (int i = 0; i < bits; i++) {
            v <<= 1;
            if (m_bit < m_n * 8)
                v |= (m_p[m_bit >> 3] >> (7 - (m_bit & 7))) & 1;
            else
                m_over = true;
            m_bit++;
        }
        return v;
    }
    uint32_t Ue()
    {
        int zeros = 0;
        while (U(1) == 0) {
            if (++zeros > 31 || m_over) {
                m_over = true;
                return 0;
            }
        }
        return zeros ? ((1u << zeros) - 1 + U(zeros)) : 0;
    }
    int32_t Se()
    {
        uint32_t k = Ue();
        return (k & 1) ? (int32_t)((k + 1) / 2) : -(int32_t)(k / 2);
    }
    bool Over() const { return m_over; }

private:
    const uint8_t* m_p;
    size_t m_n;
    size_t m_bit = 0;
    bool m_over = false;
};

void SkipScalingList(BitReader& br, int size)
{
    int last = 8, next = 8;
    for (int j = 0; j < size; j++) {
        if (next != 0)
            next = (last + br.Se() + 256) % 256;
        last = next == 0 ? last : next;
    }
}

} // namespace

// ------------------------------------------------------------------------------------------------

bool ParsePsmfHeader(const uint8_t* p, size_t n, PsmfHeader* out, std::string* err)
{
    if (n < 0x82 || std::memcmp(p, "PSMF", 4) != 0)
        return SetErr(err, "not a PSMF file (no \"PSMF\" magic)");
    PsmfHeader h;
    h.version.assign((const char*)p + 4, 4);
    h.streamOffset = Be32(p + 8);
    h.streamSize = Be32(p + 12);
    h.startPts = Be48(p + 0x54);
    h.endPts = Be48(p + 0x5A);
    if (h.streamOffset < 0x82 || h.streamOffset > n)
        return SetErr(err, "PSMF stream offset " + Hex(h.streamOffset) + " outside the file");
    int count = Be16(p + 0x80);
    if (0x82 + (size_t)count * 16 > h.streamOffset)
        return SetErr(err, "PSMF stream table overruns the header");
    for (int i = 0; i < count; i++) {
        const uint8_t* e = p + 0x82 + i * 16;
        PsmfStream s;
        s.streamId = e[0];
        s.privateId = e[1];
        if ((s.streamId & 0xF0) == 0xE0) {
            s.kind = PsmfStreamKind::Avc;
            s.channel = s.streamId & 0x0F;
            s.epMapOffset = Be32(e + 4);
            s.epMapEntries = Be32(e + 8);
            s.width = e[12] * 16;
            s.height = e[13] * 16;
        } else if (s.streamId == 0xBD) {
            s.kind = (s.privateId & 0xF0) == 0 ? PsmfStreamKind::Atrac3Plus
                   : (s.privateId & 0xF0) == 0x10 ? PsmfStreamKind::Pcm : PsmfStreamKind::Unknown;
            s.channel = s.privateId & 0x0F;
            s.channels = e[14];
            s.rateCode = e[15];
            s.sampleRate = RateFromCode(e[15]);
        }
        h.streams.push_back(s);
    }
    *out = h;
    return true;
}

int64_t ReadPesTimestamp(const uint8_t* b)
{
    return ((int64_t)((b[0] >> 1) & 7) << 30) | ((int64_t)b[1] << 22) | ((int64_t)(b[2] >> 1) << 15) |
           ((int64_t)b[3] << 7) | (b[4] >> 1);
}

bool ProgramStreamReader::Fail(const char* what)
{
    m_err = std::string(what) + " at " + Hex(m_pos);
    return false;
}

bool ProgramStreamReader::Next(PesPacket* out)
{
    for (;;) {
        if (m_pos + 4 > m_n) {
            m_pos = m_n;
            return false;
        }
        const uint8_t* s = m_p + m_pos;
        if (s[0] != 0 || s[1] != 0 || s[2] != 1) {
            // Zero padding after the last pack ends the stream; anything else is damage.
            for (size_t i = m_pos; i < m_n; i++)
                if (m_p[i] != 0)
                    return Fail("no MPEG start code");
            m_pos = m_n;
            return false;
        }
        uint8_t id = s[3];
        if (id == 0xB9) {   // program end code
            m_pos += 4;
            return false;
        }
        if (id == 0xBA) {   // pack header
            if (m_pos + 12 > m_n)
                return Fail("truncated pack header");
            if ((s[4] & 0xC0) == 0x40) {   // MPEG-2
                if (m_pos + 14 > m_n)
                    return Fail("truncated pack header");
                m_pos += 14 + (s[13] & 7);
            } else if ((s[4] & 0xF0) == 0x20) {   // MPEG-1
                m_pos += 12;
            } else {
                return Fail("unknown pack header");
            }
            m_packs++;
            continue;
        }
        if (id < 0xBB)
            return Fail("unexpected start code in a program stream");
        if (m_pos + 6 > m_n)
            return Fail("truncated packet");
        size_t len = Be16(s + 4);
        if (m_pos + 6 + len > m_n)
            return Fail("packet runs past the end of the stream");
        const uint8_t* body = s + 6;
        size_t start = m_pos;
        m_pos += 6 + len;
        if (id == 0xBB)     // system header
            continue;

        PesPacket pk;
        pk.streamId = id;
        pk.fileOffset = start;
        if (HasNoPesHeader(id)) {
            pk.payload = body;
            pk.payloadSize = len;
            *out = pk;
            return true;
        }
        size_t i = 0;
        if (len >= 3 && (body[0] & 0xC0) == 0x80) {   // MPEG-2 PES header
            uint8_t flags = body[1];
            size_t hl = body[2];
            if (3 + hl > len)
                return Fail("PES header longer than its packet");
            if ((flags & 0x80) && hl >= 5)
                pk.pts = pk.dts = ReadPesTimestamp(body + 3);
            if ((flags & 0xC0) == 0xC0 && hl >= 10)
                pk.dts = ReadPesTimestamp(body + 8);
            i = 3 + hl;
        } else {   // MPEG-1 packet header: stuffing, STD buffer, timestamps
            while (i < len && body[i] == 0xFF)
                i++;
            if (i < len && (body[i] & 0xC0) == 0x40)
                i += 2;
            if (i < len && (body[i] & 0xF0) == 0x20) {
                if (i + 5 > len)
                    return Fail("truncated PES timestamp");
                pk.pts = pk.dts = ReadPesTimestamp(body + i);
                i += 5;
            } else if (i < len && (body[i] & 0xF0) == 0x30) {
                if (i + 10 > len)
                    return Fail("truncated PES timestamp");
                pk.pts = ReadPesTimestamp(body + i);
                pk.dts = ReadPesTimestamp(body + i + 5);
                i += 10;
            } else if (i < len && body[i] == 0x0F) {
                i++;
            } else {
                return Fail("unknown PES header");
            }
        }
        pk.payload = body + i;
        pk.payloadSize = len - i;
        *out = pk;
        return true;
    }
}

// ------------------------------------------------------------------------------------------------

std::vector<uint8_t> NalToRbsp(const uint8_t* p, size_t n)
{
    std::vector<uint8_t> r;
    r.reserve(n);
    int zeros = 0;
    for (size_t i = 0; i < n; i++) {
        if (zeros >= 2 && p[i] == 3) {
            zeros = 0;
            continue;
        }
        zeros = p[i] == 0 ? zeros + 1 : 0;
        r.push_back(p[i]);
    }
    return r;
}

bool ParseH264Sps(const uint8_t* nal, size_t n, H264Sps* out)
{
    if (n < 4 || (nal[0] & 0x1F) != 7)
        return false;
    std::vector<uint8_t> rbsp = NalToRbsp(nal + 1, n - 1);
    BitReader br(rbsp.data(), rbsp.size());
    H264Sps s;
    s.profile = (int)br.U(8);
    s.constraints = (int)br.U(8);
    s.level = (int)br.U(8);
    br.Ue();   // seq_parameter_set_id
    switch (s.profile) {
    case 100: case 110: case 122: case 244: case 44: case 83: case 86: case 118: case 128: case 138: case 139: case 134: case 135:
        s.chromaFormat = (int)br.Ue();
        if (s.chromaFormat == 3)
            br.U(1);   // separate_colour_plane_flag
        s.bitDepthLuma = 8 + (int)br.Ue();
        s.bitDepthChroma = 8 + (int)br.Ue();
        br.U(1);       // qpprime_y_zero_transform_bypass_flag
        if (br.U(1)) { // seq_scaling_matrix_present_flag
            int lists = s.chromaFormat != 3 ? 8 : 12;
            for (int i = 0; i < lists; i++)
                if (br.U(1))
                    SkipScalingList(br, i < 6 ? 16 : 64);
        }
        break;
    default:
        break;
    }
    br.Ue();   // log2_max_frame_num_minus4
    s.pocType = (int)br.Ue();
    if (s.pocType == 0) {
        br.Ue();
    } else if (s.pocType == 1) {
        br.U(1);
        br.Se();
        br.Se();
        uint32_t cycle = br.Ue();
        if (cycle > 255)
            return false;
        for (uint32_t i = 0; i < cycle; i++)
            br.Se();
    }
    s.maxRefFrames = (int)br.Ue();
    br.U(1);   // gaps_in_frame_num_value_allowed_flag
    int mbw = (int)br.Ue() + 1;
    int mbh = (int)br.Ue() + 1;
    s.frameMbsOnly = br.U(1) != 0;
    if (!s.frameMbsOnly)
        br.U(1);
    br.U(1);   // direct_8x8_inference_flag
    s.codedWidth = mbw * 16;
    s.codedHeight = mbh * 16 * (s.frameMbsOnly ? 1 : 2);
    int cl = 0, cr = 0, ct = 0, cb = 0;
    if (br.U(1)) {
        cl = (int)br.Ue();
        cr = (int)br.Ue();
        ct = (int)br.Ue();
        cb = (int)br.Ue();
    }
    int cropX = s.chromaFormat == 1 || s.chromaFormat == 2 ? 2 : 1;
    int cropY = (s.chromaFormat == 1 ? 2 : 1) * (s.frameMbsOnly ? 1 : 2);
    s.width = s.codedWidth - (cl + cr) * cropX;
    s.height = s.codedHeight - (ct + cb) * cropY;
    if (br.U(1)) {   // vui_parameters_present_flag
        if (br.U(1)) {   // aspect_ratio_info_present_flag
            int idc = (int)br.U(8);
            static const int sar[17][2] = { { 0, 1 }, { 1, 1 }, { 12, 11 }, { 10, 11 }, { 16, 11 }, { 40, 33 }, { 24, 11 },
                { 20, 11 }, { 32, 11 }, { 80, 33 }, { 18, 11 }, { 15, 11 }, { 64, 33 }, { 160, 99 }, { 4, 3 }, { 3, 2 }, { 2, 1 } };
            if (idc == 255) {
                s.sarWidth = (int)br.U(16);
                s.sarHeight = (int)br.U(16);
            } else if (idc > 0 && idc < 17) {
                s.sarWidth = sar[idc][0];
                s.sarHeight = sar[idc][1];
            }
        }
        if (br.U(1))     // overscan_info_present_flag
            br.U(1);
        if (br.U(1)) {   // video_signal_type_present_flag
            br.U(3);
            s.fullRange = br.U(1) != 0;
            if (br.U(1)) {
                s.colourPrimaries = (int)br.U(8);
                s.transfer = (int)br.U(8);
                s.matrix = (int)br.U(8);
            }
        }
        if (br.U(1)) {   // chroma_loc_info_present_flag
            br.Ue();
            br.Ue();
        }
        if (br.U(1)) {   // timing_info_present_flag
            s.numUnitsInTick = br.U(32);
            s.timeScale = br.U(32);
            s.fixedFrameRate = br.U(1) != 0;
        }
    }
    if (br.Over() || s.width <= 0 || s.height <= 0)
        return false;
    s.valid = true;
    *out = s;
    return true;
}

std::vector<VideoUnit> SplitAccessUnits(const uint8_t* p, size_t n)
{
    std::vector<VideoUnit> units;
    bool open = false, hasVcl = false;
    VideoUnit cur;
    size_t i = 0;
    while (i + 3 <= n) {
        if (p[i] != 0 || p[i + 1] != 0 || p[i + 2] != 1) {
            i++;
            continue;
        }
        size_t h = i + 3;   // NAL header
        size_t start = (i > 0 && p[i - 1] == 0) ? i - 1 : i;
        if (h >= n)
            break;
        int type = p[h] & 0x1F;
        bool vcl = type >= 1 && type <= 5;
        bool begins = false;
        if (type == 9)
            begins = hasVcl || open;
        else if (hasVcl && (type == 6 || type == 7 || type == 8 || (type >= 14 && type <= 18)))
            begins = true;
        else if (hasVcl && vcl && h + 1 < n && (p[h + 1] & 0x80))   // first_mb_in_slice == 0
            begins = true;
        if (type == 9 && open && !hasVcl)
            begins = false;   // an AUD after a lone preamble: keep them together
        if (begins && open) {
            cur.size = start - cur.offset;
            units.push_back(cur);
            open = false;
        }
        if (!open) {
            cur = VideoUnit();
            cur.offset = start;
            open = true;
            hasVcl = false;
        }
        if (vcl) {
            hasVcl = true;
            if (type == 5)
                cur.idr = true;
        }
        i = h + 1;
    }
    if (open) {
        cur.size = n - cur.offset;
        units.push_back(cur);
    }
    return units;
}

// ------------------------------------------------------------------------------------------------

namespace {

struct Mark
{
    size_t begin, end;   // byte range of the packet's payload in the elementary stream
    int64_t pts, dts;
};

// Assigns each mark's timestamps to the first unit starting inside the mark's range.
template <class Unit, class Fn>
void ApplyMarks(std::vector<Unit>& units, const std::vector<Mark>& marks, Fn offsetOf)
{
    size_t u = 0;
    for (const Mark& m : marks) {
        while (u < units.size() && offsetOf(units[u]) < m.begin)
            u++;
        if (u < units.size() && offsetOf(units[u]) < m.end)
            units[u].pts = m.pts, units[u].dts = m.dts;
    }
}

} // namespace

bool DemuxPsmf(const uint8_t* p, size_t n, DemuxedMovie* out, std::string* err)
{
    DemuxedMovie m;
    if (!ParsePsmfHeader(p, n, &m.header, err))
        return false;
    for (size_t i = 0; i < m.header.streams.size(); i++) {
        const PsmfStream& s = m.header.streams[i];
        if (s.kind == PsmfStreamKind::Avc && m.videoStream < 0)
            m.videoStream = (int)i;
        if (s.kind == PsmfStreamKind::Atrac3Plus && m.audioStream < 0)
            m.audioStream = (int)i;
    }
    if (m.videoStream < 0)
        return SetErr(err, "PSMF file without an AVC video stream");
    const uint8_t videoId = m.header.streams[m.videoStream].streamId;
    const int audioPrivate = m.audioStream >= 0 ? m.header.streams[m.audioStream].privateId : -1;

    size_t end = n;
    if (m.header.streamSize && (uint64_t)m.header.streamOffset + m.header.streamSize < n)
        end = m.header.streamOffset + m.header.streamSize;
    ProgramStreamReader r(p, end, m.header.streamOffset);
    std::vector<Mark> vmarks;
    std::vector<uint8_t> rawAudio;   // ATRAC3plus frames with their 8-byte headers
    std::vector<Mark> amarks;        // begin = raw offset of the first frame starting in the packet
    PesPacket pk;
    while (r.Next(&pk)) {
        m.pesPackets++;
        if (pk.streamId == videoId) {
            if (pk.pts != kNoPts)
                vmarks.push_back({ m.video.size(), m.video.size() + pk.payloadSize, pk.pts, pk.dts });
            m.video.insert(m.video.end(), pk.payload, pk.payload + pk.payloadSize);
        } else if (pk.streamId == 0xBD && pk.payloadSize >= 4 && pk.payload[0] == audioPrivate) {
            size_t first = Be16(pk.payload + 2);
            size_t size = pk.payloadSize - 4;
            if (pk.pts != kNoPts && first < size)
                amarks.push_back({ rawAudio.size() + first, rawAudio.size() + size, pk.pts, pk.dts });
            rawAudio.insert(rawAudio.end(), pk.payload + 4, pk.payload + pk.payloadSize);
        }
    }
    if (!r.Error().empty())
        return SetErr(err, "PSMF program stream: " + r.Error());
    m.packs = r.Packs();

    // Video: access units, SPS, timestamps.
    m.videoUnits = SplitAccessUnits(m.video.data(), m.video.size());
    if (m.videoUnits.empty())
        return SetErr(err, "PSMF video stream is empty");
    ApplyMarks(m.videoUnits, vmarks, [](const VideoUnit& v) { return v.offset; });
    for (size_t i = 0; i + 4 < m.video.size() && !m.sps.valid; i++) {
        if (m.video[i] == 0 && m.video[i + 1] == 0 && m.video[i + 2] == 1 && (m.video[i + 3] & 0x1F) == 7) {
            size_t e = i + 3;
            while (e + 3 <= m.video.size() && !(m.video[e] == 0 && m.video[e + 1] == 0 && (m.video[e + 2] == 1 || m.video[e + 2] == 0)))
                e++;
            if (e + 3 > m.video.size())
                e = m.video.size();
            ParseH264Sps(m.video.data() + i + 3, e - (i + 3), &m.sps);
        }
    }
    if (m.sps.valid && m.sps.timeScale && m.sps.numUnitsInTick)
        m.frameDuration = (int64_t)((2.0 * kPtsClock * m.sps.numUnitsInTick) / m.sps.timeScale + 0.5);
    {
        // Display times: decode order is display order when pictures are not reordered
        // (pic_order_cnt_type 2, as in the PSP intro); otherwise only the stream's own PTS are kept.
        bool interpolate = m.sps.valid && m.sps.pocType == 2 && m.frameDuration > 0;
        int anchor = -1;
        for (size_t i = 0; i < m.videoUnits.size(); i++) {
            VideoUnit& v = m.videoUnits[i];
            if (v.pts != kNoPts) {
                v.displayPts = v.pts;
                if (anchor < 0 && interpolate)
                    for (size_t k = 0; k < i; k++)
                        m.videoUnits[k].displayPts = v.pts - (int64_t)(i - k) * m.frameDuration;
                anchor = (int)i;
            } else if (interpolate && anchor >= 0) {
                v.displayPts = m.videoUnits[anchor].pts + (int64_t)(i - anchor) * m.frameDuration;
            }
        }
    }

    // Audio: frames, parameters, timestamps.
    if (m.audioStream >= 0 && !rawAudio.empty()) {
        std::vector<size_t> rawStarts;
        size_t pos = 0;
        while (pos + 8 <= rawAudio.size()) {
            const uint8_t* f = rawAudio.data() + pos;
            if (f[0] != 0x0F || f[1] != 0xD0)
                return SetErr(err, "ATRAC3plus frame header missing at audio offset " + Hex(pos));
            int bytes = ((((f[2] & 3) << 8) | f[3]) + 1) * 8;
            if (m.audioUnits.empty()) {
                m.atrac.params[0] = f[2];
                m.atrac.params[1] = f[3];
                m.atrac.sampleRate = kAt3pRates[f[2] >> 5];
                m.atrac.channels = kAt3pChannels[(f[2] >> 2) & 7];
                m.atrac.frameBytes = bytes;
            } else if (f[2] != m.atrac.params[0] || f[3] != m.atrac.params[1]) {
                return SetErr(err, "ATRAC3plus parameters change at audio offset " + Hex(pos));
            }
            if (pos + 8 + bytes > rawAudio.size())
                break;   // a cut last frame is dropped
            AudioUnit a;
            a.offset = m.audio.size();
            m.audio.insert(m.audio.end(), f + 8, f + 8 + bytes);
            m.audioUnits.push_back(a);
            rawStarts.push_back(pos);
            pos += 8 + bytes;
        }
        size_t u = 0;
        for (const Mark& mk : amarks) {
            while (u < rawStarts.size() && rawStarts[u] < mk.begin)
                u++;
            if (u < rawStarts.size() && rawStarts[u] == mk.begin)
                m.audioUnits[u].pts = mk.pts;
        }
        if (m.atrac.sampleRate > 0) {
            const double step = (double)m.atrac.samplesPerFrame * kPtsClock / m.atrac.sampleRate;
            int anchor = -1;
            for (size_t i = 0; i < m.audioUnits.size(); i++) {
                AudioUnit& a = m.audioUnits[i];
                if (a.pts != kNoPts) {
                    a.displayPts = a.pts;
                    if (anchor < 0)
                        for (size_t k = 0; k < i; k++)
                            m.audioUnits[k].displayPts = a.pts - (int64_t)((double)(i - k) * step + 0.5);
                    anchor = (int)i;
                } else if (anchor >= 0) {
                    a.displayPts = m.audioUnits[anchor].pts + (int64_t)((double)(i - anchor) * step + 0.5);
                }
            }
        }
    }
    *out = std::move(m);
    return true;
}

std::vector<uint8_t> MakeAtrac3PlusWav(const DemuxedMovie& m)
{
    std::vector<uint8_t> w;
    if (m.audio.empty() || m.atrac.frameBytes <= 0 || m.atrac.sampleRate <= 0 || m.atrac.channels <= 0)
        return w;
    static const uint8_t kAtrac3PlusGuid[16] = { 0xBF, 0xAA, 0x23, 0xE9, 0x58, 0xCB, 0x71, 0x44,
                                                 0xA1, 0x19, 0xFF, 0xFA, 0x01, 0xE4, 0xCE, 0x62 };
    static const uint32_t kMasks[9] = { 0, 4, 3, 7, 0x33, 0, 0x3F, 0x13F, 0x63F };
    std::vector<uint8_t> fmt;
    PutLe16(fmt, 0xFFFE);                         // WAVE_FORMAT_EXTENSIBLE
    PutLe16(fmt, (uint32_t)m.atrac.channels);
    PutLe32(fmt, (uint32_t)m.atrac.sampleRate);
    PutLe32(fmt, (uint32_t)((uint64_t)m.atrac.frameBytes * m.atrac.sampleRate / m.atrac.samplesPerFrame));
    PutLe16(fmt, (uint32_t)m.atrac.frameBytes);   // block align = one frame
    PutLe16(fmt, 0);                              // bits per sample
    PutLe16(fmt, 34);                             // cbSize
    PutLe16(fmt, (uint32_t)m.atrac.samplesPerFrame);
    PutLe32(fmt, m.atrac.channels <= 8 ? kMasks[m.atrac.channels] : 0);
    fmt.insert(fmt.end(), kAtrac3PlusGuid, kAtrac3PlusGuid + 16);
    PutLe16(fmt, 1);                              // version
    fmt.push_back(m.atrac.params[0]);             // codec parameters, big-endian as in the frame header
    fmt.push_back(m.atrac.params[1]);
    fmt.insert(fmt.end(), 8, 0);

    PutTag(w, "RIFF");
    PutLe32(w, (uint32_t)(4 + 8 + fmt.size() + 8 + m.audio.size()));
    PutTag(w, "WAVE");
    PutTag(w, "fmt ");
    PutLe32(w, (uint32_t)fmt.size());
    w.insert(w.end(), fmt.begin(), fmt.end());
    PutTag(w, "data");
    PutLe32(w, (uint32_t)m.audio.size());
    w.insert(w.end(), m.audio.begin(), m.audio.end());
    return w;
}

} } }
