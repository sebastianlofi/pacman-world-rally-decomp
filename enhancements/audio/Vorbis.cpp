// Ogg Vorbis I decoder (see Vorbis.h). Section numbers refer to the Vorbis I specification.
#include "audio/Vorbis.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <string>

namespace pmr { namespace enh { namespace audio {

namespace {

const double kPi = 3.14159265358979323846;

uint32_t Le32(const uint8_t* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int ILog(uint32_t v)   // 9.2.1: bits needed for v
{
    int n = 0;
    while (v) {
        n++;
        v >>= 1;
    }
    return n;
}

// ---------------------------------------------------------------------------------------------
// Ogg framing (RFC 3533)

const uint32_t* CrcTable()
{
    static uint32_t table[256];
    static bool ready = false;
    if (!ready) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t r = i << 24;
            for (int k = 0; k < 8; k++)
                r = (r & 0x80000000u) ? (r << 1) ^ 0x04C11DB7u : (r << 1);
            table[i] = r;
        }
        ready = true;
    }
    return table;
}

struct OggPacket
{
    const uint8_t* data = nullptr;
    size_t size = 0;
    int64_t granule = -1;   // granule of the page, when this is the last packet completed on it
    bool eos = false;       // last packet of the logical stream
};

class OggReader
{
public:
    void Init(const uint8_t* data, size_t size)
    {
        m_data = data;
        m_size = size;
        m_next = 0;
        m_havePage = false;
        m_locked = false;
        m_partial.clear();
        m_inPartial = false;
    }

    bool NextPacket(OggPacket* p)
    {
        for (;;) {
            if (!m_havePage || m_seg >= m_nseg) {
                if (!LoadPage(m_next))
                    return false;
                bool continued = (m_flags & 1) != 0;
                if (!continued && m_inPartial) {   // the continuation is missing: drop the fragment
                    m_partial.clear();
                    m_inPartial = false;
                }
                if (continued && !m_inPartial) {   // the start of this packet is not ours
                    while (m_seg < m_nseg) {
                        int l = m_lacing[m_seg++];
                        m_bodyPos += (size_t)l;
                        if (l < 255)
                            break;
                    }
                    continue;
                }
            }
            size_t start = m_bodyPos;
            size_t len = 0;
            bool complete = false;
            while (m_seg < m_nseg) {
                int l = m_lacing[m_seg++];
                len += (size_t)l;
                if (l < 255) {
                    complete = true;
                    break;
                }
            }
            m_bodyPos += len;
            if (!complete) {
                m_partial.insert(m_partial.end(), m_body + start, m_body + start + len);
                m_inPartial = true;
                continue;
            }
            bool lastOnPage = true;
            for (int s = m_seg; s < m_nseg; s++) {
                if (m_lacing[s] < 255) {
                    lastOnPage = false;
                    break;
                }
            }
            if (m_inPartial) {
                m_partial.insert(m_partial.end(), m_body + start, m_body + start + len);
                m_packet.swap(m_partial);
                m_partial.clear();
                m_inPartial = false;
                p->data = m_packet.data();
                p->size = m_packet.size();
            } else {
                p->data = m_body + start;
                p->size = len;
            }
            p->granule = lastOnPage ? m_granule : -1;
            p->eos = lastOnPage && ((m_flags & 4) != 0 || m_next >= m_size);
            return true;
        }
    }

    // Granule position of the last page of the stream (-1 if none).
    int64_t LastGranule()
    {
        OggReader scan = *this;
        scan.m_next = 0;
        int64_t g = -1;
        while (scan.LoadPage(scan.m_next)) {
            if (scan.m_granule >= 0)
                g = scan.m_granule;
        }
        return g;
    }

private:
    bool LoadPage(size_t from)
    {
        const uint32_t* crcTable = CrcTable();
        size_t pos = from;
        while (pos + 27 <= m_size) {
            if (std::memcmp(m_data + pos, "OggS", 4) != 0 || m_data[pos + 4] != 0) {
                const void* hit = std::memchr(m_data + pos + 1, 'O', m_size - pos - 1);
                if (!hit)
                    return false;
                pos = (size_t)((const uint8_t*)hit - m_data);
                continue;
            }
            int nseg = m_data[pos + 26];
            if (pos + 27 + (size_t)nseg > m_size)
                return false;
            size_t bodyLen = 0;
            for (int i = 0; i < nseg; i++)
                bodyLen += m_data[pos + 27 + i];
            size_t end = pos + 27 + (size_t)nseg + bodyLen;
            if (end > m_size)
                return false;
            uint32_t crc = 0;
            for (size_t i = pos; i < end; i++) {
                uint8_t b = (i >= pos + 22 && i < pos + 26) ? 0 : m_data[i];
                crc = (crc << 8) ^ crcTable[((crc >> 24) & 0xFF) ^ b];
            }
            if (crc != Le32(m_data + pos + 22)) {
                pos++;
                continue;
            }
            uint32_t serial = Le32(m_data + pos + 14);
            if (!m_locked) {
                m_locked = true;
                m_serial = serial;
            } else if (serial != m_serial) {
                pos = end;
                continue;
            }
            m_flags = m_data[pos + 5];
            uint64_t g = (uint64_t)Le32(m_data + pos + 6) | ((uint64_t)Le32(m_data + pos + 10) << 32);
            m_granule = (int64_t)g;
            m_lacing = m_data + pos + 27;
            m_nseg = nseg;
            m_seg = 0;
            m_body = m_data + pos + 27 + nseg;
            m_bodyPos = 0;
            m_next = end;
            m_havePage = true;
            return true;
        }
        return false;
    }

    const uint8_t* m_data = nullptr;
    size_t m_size = 0;
    size_t m_next = 0;
    bool m_havePage = false;
    bool m_locked = false;
    uint32_t m_serial = 0;
    uint8_t m_flags = 0;
    int64_t m_granule = -1;
    const uint8_t* m_lacing = nullptr;
    int m_nseg = 0;
    int m_seg = 0;
    const uint8_t* m_body = nullptr;
    size_t m_bodyPos = 0;
    std::vector<uint8_t> m_partial;
    bool m_inPartial = false;
    std::vector<uint8_t> m_packet;
};

// ---------------------------------------------------------------------------------------------
// Bit packing (2.1.4): least significant bit first.

struct BitReader
{
    const uint8_t* p;
    size_t n;
    size_t pos = 0;
    int bit = 0;
    bool eop = false;

    BitReader(const uint8_t* data, size_t size) : p(data), n(size) {}

    uint32_t Read(int bits)
    {
        uint32_t v = 0;
        for (int i = 0; i < bits; i++) {
            if (pos >= n) {
                eop = true;
                return v;
            }
            v |= (uint32_t)((p[pos] >> bit) & 1) << i;
            if (++bit == 8) {
                bit = 0;
                pos++;
            }
        }
        return v;
    }
    int ReadBit()
    {
        if (pos >= n) {
            eop = true;
            return 0;
        }
        int b = (p[pos] >> bit) & 1;
        if (++bit == 8) {
            bit = 0;
            pos++;
        }
        return b;
    }
};

float Float32Unpack(uint32_t x)   // 9.2.2
{
    int32_t mantissa = (int32_t)(x & 0x1FFFFF);
    uint32_t sign = x & 0x80000000u;
    int exponent = (int)((x & 0x7FE00000u) >> 21);
    if (sign)
        mantissa = -mantissa;
    return (float)std::ldexp((double)mantissa, exponent - 788);
}

int Lookup1Values(int entries, int dims)   // 9.2.3
{
    int r = (int)std::floor(std::pow((double)entries, 1.0 / dims));
    for (;;) {   // correct pow rounding in either direction
        double next = std::pow((double)(r + 1), dims);
        if (next <= entries)
            r++;
        else
            break;
    }
    while (r > 0 && std::pow((double)r, dims) > entries)
        r--;
    return r;
}

// ---------------------------------------------------------------------------------------------
// Codebooks (3)

struct Codebook
{
    int dims = 0;
    int entries = 0;
    std::vector<int32_t> nodes;   // two per node: 0 none, > 0 node index, < 0 leaf -(entry + 1)
    std::vector<uint8_t> full;
    int lookupType = 0;
    std::vector<float> vq;        // entries * dims

    int NewNode()
    {
        nodes.push_back(0);
        nodes.push_back(0);
        full.push_back(0);
        return (int)full.size() - 1;
    }

    void UpdateFull(int node)
    {
        bool f = true;
        for (int b = 0; b < 2; b++) {
            int c = nodes[(size_t)node * 2 + b];
            if (c == 0 || (c > 0 && !full[(size_t)c]))
                f = false;
        }
        full[(size_t)node] = f ? 1 : 0;
    }

    // Leftmost free codeword of length `len` under `node` (the lowest-valued one: 3.2.1).
    bool Insert(int node, int depth, int len, int entry)
    {
        if (full[(size_t)node])
            return false;
        for (int b = 0; b < 2; b++) {
            int c = nodes[(size_t)node * 2 + b];
            if (depth + 1 == len) {
                if (c == 0) {
                    nodes[(size_t)node * 2 + b] = -(entry + 1);
                    UpdateFull(node);
                    return true;
                }
                continue;
            }
            if (c < 0)
                continue;
            if (c == 0) {
                c = NewNode();
                nodes[(size_t)node * 2 + b] = c;
            }
            if (Insert(c, depth + 1, len, entry)) {
                UpdateFull(node);
                return true;
            }
        }
        return false;
    }

    int DecodeScalar(BitReader& br) const
    {
        int node = 0;
        for (;;) {
            int b = br.ReadBit();
            if (br.eop)
                return -1;
            int c = nodes[(size_t)node * 2 + b];
            if (c < 0)
                return -c - 1;
            if (c == 0)
                return -1;
            node = c;
        }
    }

    const float* DecodeVq(BitReader& br) const
    {
        int e = DecodeScalar(br);
        if (e < 0 || lookupType == 0)
            return nullptr;
        return &vq[(size_t)e * (size_t)dims];
    }
};

bool ReadCodebook(BitReader& br, Codebook* cb)
{
    if (br.Read(24) != 0x564342)
        return false;
    cb->dims = (int)br.Read(16);
    cb->entries = (int)br.Read(24);
    if (br.eop || cb->entries <= 0)
        return false;
    std::vector<uint8_t> lengths((size_t)cb->entries, 0);
    bool ordered = br.Read(1) != 0;
    if (!ordered) {
        bool sparse = br.Read(1) != 0;
        for (int i = 0; i < cb->entries; i++) {
            if (sparse && !br.Read(1))
                continue;
            lengths[(size_t)i] = (uint8_t)(br.Read(5) + 1);
        }
    } else {
        int cur = 0;
        int len = (int)br.Read(5) + 1;
        while (cur < cb->entries) {
            int number = (int)br.Read(ILog((uint32_t)(cb->entries - cur)));
            if (cur + number > cb->entries || len > 32)
                return false;
            for (int i = 0; i < number; i++)
                lengths[(size_t)(cur + i)] = (uint8_t)len;
            cur += number;
            len++;
            if (br.eop)
                return false;
        }
    }
    if (br.eop)
        return false;
    cb->nodes.clear();
    cb->full.clear();
    cb->NewNode();
    for (int i = 0; i < cb->entries; i++) {
        if (lengths[(size_t)i] && !cb->Insert(0, 0, lengths[(size_t)i], i))
            return false;   // overspecified tree
    }
    cb->lookupType = (int)br.Read(4);
    if (cb->lookupType == 0)
        return !br.eop;
    if (cb->lookupType > 2 || cb->dims <= 0)
        return false;
    float minimum = Float32Unpack(br.Read(32));
    float delta = Float32Unpack(br.Read(32));
    int valueBits = (int)br.Read(4) + 1;
    bool sequenceP = br.Read(1) != 0;
    int lookupValues = cb->lookupType == 1 ? Lookup1Values(cb->entries, cb->dims) : cb->entries * cb->dims;
    if (lookupValues <= 0)
        return false;
    std::vector<uint32_t> mult((size_t)lookupValues);
    for (int i = 0; i < lookupValues; i++)
        mult[(size_t)i] = br.Read(valueBits);
    if (br.eop)
        return false;
    cb->vq.assign((size_t)cb->entries * (size_t)cb->dims, 0.0f);
    for (int e = 0; e < cb->entries; e++) {
        float last = 0.0f;
        int indexDivisor = 1;
        for (int i = 0; i < cb->dims; i++) {
            int off = cb->lookupType == 1 ? (e / indexDivisor) % lookupValues : e * cb->dims + i;
            float v = (float)mult[(size_t)off] * delta + minimum + last;
            if (sequenceP)
                last = v;
            cb->vq[(size_t)e * (size_t)cb->dims + (size_t)i] = v;
            if (cb->lookupType == 1)
                indexDivisor *= lookupValues;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// Floor 1 (7), residues (8), mappings, modes (4.2.4)

struct Floor1
{
    int partitions = 0;
    int classList[32] = {};
    int classDims[16] = {};
    int classSub[16] = {};
    int classMaster[16] = {};
    int subBooks[16][8] = {};
    int multiplier = 1;
    int values = 0;
    std::vector<int> x;
    std::vector<int> sorted;   // indices in ascending x order
    std::vector<int> low, high;
};

struct Residue
{
    int type = 0;
    uint32_t begin = 0, end = 0;
    int partSize = 0;
    int classifications = 0;
    int classbook = 0;
    int books[64][8] = {};
};

struct Mapping
{
    int submaps = 1;
    std::vector<int> magnitude, angle;
    std::vector<int> mux;
    int submapFloor[16] = {};
    int submapResidue[16] = {};
};

struct Mode
{
    int blockflag = 0;
    int mapping = 0;
};

struct Cpx
{
    float re, im;
};

// IMDCT through an n/4-point complex FFT (DCT-IV of n/2 coefficients, then unfolded).
struct Mdct
{
    int n = 0;
    std::vector<Cpx> twiddle;   // e^(-i pi (8j + 1) / (8M)), M = n/2, j < n/4
    std::vector<Cpx> fftTw;     // e^(-2 pi i k / Q), Q = n/4
    std::vector<int> rev;
    std::vector<Cpx> work;
    std::vector<float> u;

    explicit Mdct(int size) : n(size)
    {
        int m = n / 2;
        int q = n / 4;
        twiddle.resize((size_t)q);
        for (int j = 0; j < q; j++) {
            double a = -kPi * (8.0 * j + 1.0) / (8.0 * m);
            twiddle[(size_t)j] = { (float)std::cos(a), (float)std::sin(a) };
        }
        fftTw.resize((size_t)(q / 2 > 0 ? q / 2 : 1));
        for (int k = 0; k < q / 2; k++) {
            double a = -2.0 * kPi * k / q;
            fftTw[(size_t)k] = { (float)std::cos(a), (float)std::sin(a) };
        }
        rev.resize((size_t)q);
        int bits = 0;
        while ((1 << bits) < q)
            bits++;
        for (int i = 0; i < q; i++) {
            int r = 0;
            for (int b = 0; b < bits; b++)
                if (i & (1 << b))
                    r |= 1 << (bits - 1 - b);
            rev[(size_t)i] = r;
        }
        work.resize((size_t)q);
        u.resize((size_t)m);
    }

    void Inverse(const float* in, float* out)
    {
        int m = n / 2;
        int q = n / 4;
        for (int j = 0; j < q; j++) {
            float a = in[2 * j], b = in[m - 1 - 2 * j];
            const Cpx& w = twiddle[(size_t)j];
            work[(size_t)rev[(size_t)j]] = { a * w.re - b * w.im, a * w.im + b * w.re };
        }
        for (int len = 2; len <= q; len <<= 1) {
            int half = len / 2;
            int step = q / len;
            for (int i = 0; i < q; i += len) {
                for (int j = 0; j < half; j++) {
                    const Cpx& w = fftTw[(size_t)(j * step)];
                    Cpx& x0 = work[(size_t)(i + j)];
                    Cpx& x1 = work[(size_t)(i + j + half)];
                    Cpx v = { x1.re * w.re - x1.im * w.im, x1.re * w.im + x1.im * w.re };
                    x1 = { x0.re - v.re, x0.im - v.im };
                    x0 = { x0.re + v.re, x0.im + v.im };
                }
            }
        }
        for (int k = 0; k < q; k++) {
            const Cpx& t = work[(size_t)k];
            const Cpx& w = twiddle[(size_t)k];
            float re = t.re * w.re - t.im * w.im;
            float im = t.re * w.im + t.im * w.re;
            u[(size_t)(2 * k)] = re;
            u[(size_t)(m - 1 - 2 * k)] = -im;
        }
        int h = m / 2;
        for (int i = 0; i < h; i++)
            out[i] = u[(size_t)(i + h)];
        for (int i = h; i < 3 * h; i++)
            out[i] = -u[(size_t)(3 * h - 1 - i)];
        for (int i = 3 * h; i < 2 * m; i++)
            out[i] = -u[(size_t)(i - 3 * h)];
    }
};

float InverseDbValue(int i)
{
    // floor1_inverse_dB_table (10.1): 256 steps of 140/256 dB up to 0 dB (1.0649863e-07 .. 1.0;
    // within 1e-6 of the specification's printed values).
    static float table[256];
    static bool ready = false;
    if (!ready) {
        for (int k = 0; k < 256; k++)
            table[k] = (float)std::pow(10.0, (k - 255) * (140.0 / 256.0) / 20.0);
        ready = true;
    }
    return table[i < 0 ? 0 : (i > 255 ? 255 : i)];
}

int RenderPoint(int x0, int y0, int x1, int y1, int x)   // 9.2.6
{
    int dy = y1 - y0;
    int adx = x1 - x0;
    if (adx <= 0)
        return y0;
    int ady = std::abs(dy);
    int err = ady * (x - x0);
    int off = err / adx;
    return dy < 0 ? y0 - off : y0 + off;
}

void RenderLine(int x0, int y0, int x1, int y1, int limit, int* v)   // 9.2.7
{
    int dy = y1 - y0;
    int adx = x1 - x0;
    if (adx <= 0)
        return;
    int ady = std::abs(dy);
    int base = dy / adx;
    int x = x0;
    int y = y0;
    int err = 0;
    int sy = dy < 0 ? base - 1 : base + 1;
    ady -= std::abs(base) * adx;
    if (x < limit)
        v[x] = y;
    for (x = x0 + 1; x < x1; x++) {
        err += ady;
        if (err >= adx) {
            err -= adx;
            y += sy;
        } else {
            y += base;
        }
        if (x < limit)
            v[x] = y;
    }
}

const int kFloor1Range[4] = { 256, 128, 86, 64 };

} // namespace

// ---------------------------------------------------------------------------------------------

struct VorbisDecoder::Impl
{
    const uint8_t* data = nullptr;
    size_t size = 0;
    OggReader ogg;
    OggReader audioStart;   // reader state just after the setup header
    std::string error;

    int channels = 0;
    int rate = 0;
    int blocksize[2] = { 0, 0 };
    std::vector<Codebook> books;
    std::vector<Floor1> floors;
    std::vector<Residue> residues;
    std::vector<Mapping> mappings;
    std::vector<Mode> modes;
    int modeBits = 0;
    std::vector<float> slope[2];   // window slopes of bs0/2 and bs1/2 samples
    std::unique_ptr<Mdct> mdct[2];
    uint64_t totalFrames = 0;

    // decode state
    bool havePrev = false;
    int prevN = 0;
    std::vector<std::vector<float>> prevRight;   // windowed right half of the previous block
    std::vector<std::vector<float>> vec;         // residue / spectrum per channel (n/2)
    std::vector<std::vector<float>> pcm;         // IMDCT output per channel (n)
    std::vector<std::vector<int>> floorY;
    std::vector<int> floorCurve;
    std::vector<float> interleave;
    std::vector<int> classifications;
    std::vector<float> out;                      // decoded, not yet returned (interleaved)
    size_t outPos = 0;
    uint64_t emitted = 0;
    bool ended = false;

    bool Fail(const char* what)
    {
        error = what;
        return false;
    }

    bool ReadHeaders();
    bool ReadSetup(BitReader& br);
    void ResetDecode();
    int DecodePacket(const OggPacket& p);
    bool DecodeFloor1(const Floor1& f, BitReader& br, int* y);
    void Floor1Curve(const Floor1& f, const int* y, int n2);
    void DecodeResidue(const Residue& r, BitReader& br, int n2, float** v, const bool* dnd, int ch);
    void DecodeResidueCore(const Residue& r, BitReader& br, int actual, float** v, const bool* dnd, int ch, int format);
};

bool VorbisDecoder::Impl::ReadHeaders()
{
    ogg.Init(data, size);
    OggPacket p;
    // identification header (4.2.2)
    if (!ogg.NextPacket(&p) || p.size < 30 || p.data[0] != 1 || std::memcmp(p.data + 1, "vorbis", 6) != 0)
        return Fail("not an Ogg Vorbis stream");
    {
        BitReader br(p.data + 7, p.size - 7);
        uint32_t version = br.Read(32);
        channels = (int)br.Read(8);
        rate = (int)br.Read(32);
        br.Read(32);
        br.Read(32);
        br.Read(32);
        int b0 = (int)br.Read(4);
        int b1 = (int)br.Read(4);
        int framing = (int)br.Read(1);
        if (version != 0 || channels <= 0 || channels > 8 || rate <= 0 || !framing)
            return Fail("bad identification header");
        if (b0 < 6 || b1 > 13 || b0 > b1)
            return Fail("bad block sizes");
        blocksize[0] = 1 << b0;
        blocksize[1] = 1 << b1;
    }
    // comment header (5)
    if (!ogg.NextPacket(&p) || p.size < 7 || p.data[0] != 3 || std::memcmp(p.data + 1, "vorbis", 6) != 0)
        return Fail("missing comment header");
    // setup header (4.2.4)
    if (!ogg.NextPacket(&p) || p.size < 7 || p.data[0] != 5 || std::memcmp(p.data + 1, "vorbis", 6) != 0)
        return Fail("missing setup header");
    BitReader br(p.data + 7, p.size - 7);
    if (!ReadSetup(br))
        return false;
    audioStart = ogg;
    for (int i = 0; i < 2; i++) {
        int half = blocksize[i] / 2;
        slope[i].resize((size_t)half);
        for (int k = 0; k < half; k++) {
            double s = std::sin((k + 0.5) / half * kPi / 2);
            slope[i][(size_t)k] = (float)std::sin(kPi / 2 * s * s);
        }
        mdct[i].reset(new Mdct(blocksize[i]));
    }
    int64_t g = ogg.LastGranule();
    totalFrames = g > 0 ? (uint64_t)g : 0;
    prevRight.assign((size_t)channels, std::vector<float>((size_t)blocksize[1] / 2));
    vec.assign((size_t)channels, std::vector<float>((size_t)blocksize[1] / 2));
    pcm.assign((size_t)channels, std::vector<float>((size_t)blocksize[1]));
    floorCurve.assign((size_t)blocksize[1] / 2, 0);
    ResetDecode();
    return true;
}

bool VorbisDecoder::Impl::ReadSetup(BitReader& br)
{
    int count = (int)br.Read(8) + 1;
    books.resize((size_t)count);
    for (int i = 0; i < count; i++)
        if (!ReadCodebook(br, &books[(size_t)i]))
            return Fail("bad codebook");
    count = (int)br.Read(6) + 1;   // time domain transforms: placeholders
    for (int i = 0; i < count; i++)
        if (br.Read(16) != 0)
            return Fail("bad time domain transform");
    int nbooks = (int)books.size();
    count = (int)br.Read(6) + 1;
    floors.resize((size_t)count);
    for (int i = 0; i < count; i++) {
        int type = (int)br.Read(16);
        if (type == 0)
            return Fail("floor type 0 is not supported");
        if (type != 1)
            return Fail("bad floor type");
        Floor1& f = floors[(size_t)i];
        f.partitions = (int)br.Read(5);
        int maxClass = -1;
        for (int k = 0; k < f.partitions; k++) {
            f.classList[k] = (int)br.Read(4);
            maxClass = std::max(maxClass, f.classList[k]);
        }
        for (int c = 0; c <= maxClass; c++) {
            f.classDims[c] = (int)br.Read(3) + 1;
            f.classSub[c] = (int)br.Read(2);
            if (f.classSub[c]) {
                f.classMaster[c] = (int)br.Read(8);
                if (f.classMaster[c] >= nbooks)
                    return Fail("bad floor book");
            }
            for (int k = 0; k < (1 << f.classSub[c]); k++) {
                f.subBooks[c][k] = (int)br.Read(8) - 1;
                if (f.subBooks[c][k] >= nbooks)
                    return Fail("bad floor book");
            }
        }
        f.multiplier = (int)br.Read(2) + 1;
        int rangebits = (int)br.Read(4);
        f.x.clear();
        f.x.push_back(0);
        f.x.push_back(1 << rangebits);
        for (int k = 0; k < f.partitions; k++) {
            int c = f.classList[k];
            for (int j = 0; j < f.classDims[c]; j++)
                f.x.push_back((int)br.Read(rangebits));
        }
        f.values = (int)f.x.size();
        if (f.values > 65)
            return Fail("bad floor");
        f.sorted.resize((size_t)f.values);
        for (int k = 0; k < f.values; k++)
            f.sorted[(size_t)k] = k;
        std::stable_sort(f.sorted.begin(), f.sorted.end(), [&f](int a, int b) { return f.x[(size_t)a] < f.x[(size_t)b]; });
        f.low.assign((size_t)f.values, 0);
        f.high.assign((size_t)f.values, 1);
        for (int k = 2; k < f.values; k++) {
            int lo = -1, hi = -1;
            for (int j = 0; j < k; j++) {
                if (f.x[(size_t)j] < f.x[(size_t)k] && (lo < 0 || f.x[(size_t)j] > f.x[(size_t)lo]))
                    lo = j;
                if (f.x[(size_t)j] > f.x[(size_t)k] && (hi < 0 || f.x[(size_t)j] < f.x[(size_t)hi]))
                    hi = j;
            }
            if (lo < 0 || hi < 0)
                return Fail("bad floor x list");
            f.low[(size_t)k] = lo;
            f.high[(size_t)k] = hi;
        }
    }
    count = (int)br.Read(6) + 1;
    residues.resize((size_t)count);
    for (int i = 0; i < count; i++) {
        Residue& r = residues[(size_t)i];
        r.type = (int)br.Read(16);
        if (r.type > 2)
            return Fail("bad residue type");
        r.begin = br.Read(24);
        r.end = br.Read(24);
        r.partSize = (int)br.Read(24) + 1;
        r.classifications = (int)br.Read(6) + 1;
        r.classbook = (int)br.Read(8);
        if (r.classbook >= nbooks)
            return Fail("bad residue book");
        int cascade[64];
        for (int c = 0; c < r.classifications; c++) {
            int lowBits = (int)br.Read(3);
            int highBits = br.Read(1) ? (int)br.Read(5) : 0;
            cascade[c] = highBits * 8 + lowBits;
        }
        for (int c = 0; c < r.classifications; c++) {
            for (int k = 0; k < 8; k++) {
                if (cascade[c] & (1 << k)) {
                    r.books[c][k] = (int)br.Read(8);
                    if (r.books[c][k] >= nbooks || books[(size_t)r.books[c][k]].lookupType == 0)
                        return Fail("bad residue book");
                } else {
                    r.books[c][k] = -1;
                }
            }
        }
    }
    count = (int)br.Read(6) + 1;
    mappings.resize((size_t)count);
    for (int i = 0; i < count; i++) {
        Mapping& mp = mappings[(size_t)i];
        if (br.Read(16) != 0)
            return Fail("bad mapping type");
        mp.submaps = br.Read(1) ? (int)br.Read(4) + 1 : 1;
        if (br.Read(1)) {
            int steps = (int)br.Read(8) + 1;
            int bits = ILog((uint32_t)(channels - 1));
            for (int s = 0; s < steps; s++) {
                int mag = (int)br.Read(bits);
                int ang = (int)br.Read(bits);
                if (mag == ang || mag >= channels || ang >= channels)
                    return Fail("bad coupling");
                mp.magnitude.push_back(mag);
                mp.angle.push_back(ang);
            }
        }
        if (br.Read(2) != 0)
            return Fail("bad mapping");
        mp.mux.assign((size_t)channels, 0);
        if (mp.submaps > 1) {
            for (int c = 0; c < channels; c++) {
                mp.mux[(size_t)c] = (int)br.Read(4);
                if (mp.mux[(size_t)c] >= mp.submaps)
                    return Fail("bad mapping mux");
            }
        }
        for (int s = 0; s < mp.submaps; s++) {
            br.Read(8);
            mp.submapFloor[s] = (int)br.Read(8);
            mp.submapResidue[s] = (int)br.Read(8);
            if (mp.submapFloor[s] >= (int)floors.size() || mp.submapResidue[s] >= (int)residues.size())
                return Fail("bad mapping submap");
        }
    }
    count = (int)br.Read(6) + 1;
    modes.resize((size_t)count);
    for (int i = 0; i < count; i++) {
        Mode& md = modes[(size_t)i];
        md.blockflag = (int)br.Read(1);
        uint32_t window = br.Read(16);
        uint32_t transform = br.Read(16);
        md.mapping = (int)br.Read(8);
        if (window != 0 || transform != 0 || md.mapping >= (int)mappings.size())
            return Fail("bad mode");
    }
    if (!br.Read(1) || br.eop)
        return Fail("bad setup header framing");
    modeBits = ILog((uint32_t)(count - 1));
    return true;
}

void VorbisDecoder::Impl::ResetDecode()
{
    ogg = audioStart;
    havePrev = false;
    prevN = 0;
    out.clear();
    outPos = 0;
    emitted = 0;
    ended = false;
}

bool VorbisDecoder::Impl::DecodeFloor1(const Floor1& f, BitReader& br, int* y)
{
    if (!br.Read(1) || br.eop)
        return false;
    int range = kFloor1Range[f.multiplier - 1];
    int bits = ILog((uint32_t)(range - 1));
    y[0] = (int)br.Read(bits);
    y[1] = (int)br.Read(bits);
    int off = 2;
    for (int i = 0; i < f.partitions; i++) {
        int c = f.classList[i];
        int cdim = f.classDims[c];
        int cbits = f.classSub[c];
        int csub = (1 << cbits) - 1;
        int cval = 0;
        if (cbits) {
            cval = books[(size_t)f.classMaster[c]].DecodeScalar(br);
            if (cval < 0)
                return false;
        }
        for (int j = 0; j < cdim; j++) {
            int book = f.subBooks[c][cval & csub];
            cval >>= cbits;
            if (book >= 0) {
                int v = books[(size_t)book].DecodeScalar(br);
                if (v < 0)
                    return false;
                y[off + j] = v;
            } else {
                y[off + j] = 0;
            }
        }
        off += cdim;
    }
    return !br.eop;
}

void VorbisDecoder::Impl::Floor1Curve(const Floor1& f, const int* y, int n2)
{
    int range = kFloor1Range[f.multiplier - 1];
    int finalY[65];
    bool step2[65];
    finalY[0] = y[0];
    finalY[1] = y[1];
    step2[0] = step2[1] = true;
    for (int i = 2; i < f.values; i++) {
        int lo = f.low[(size_t)i], hi = f.high[(size_t)i];
        int predicted = RenderPoint(f.x[(size_t)lo], finalY[lo], f.x[(size_t)hi], finalY[hi], f.x[(size_t)i]);
        int val = y[i];
        int highroom = range - predicted;
        int lowroom = predicted;
        int room = (highroom < lowroom ? highroom : lowroom) * 2;
        if (val) {
            step2[lo] = step2[hi] = step2[i] = true;
            if (val >= room)
                finalY[i] = highroom > lowroom ? val - lowroom + predicted : predicted - val + highroom - 1;
            else
                finalY[i] = (val & 1) ? predicted - (val + 1) / 2 : predicted + val / 2;
        } else {
            step2[i] = false;
            finalY[i] = predicted;
        }
    }
    int* curve = floorCurve.data();
    int lx = 0, ly = finalY[0] * f.multiplier, hx = 0, hy = 0;
    for (int s = 1; s < f.values; s++) {
        int i = f.sorted[(size_t)s];
        if (step2[i]) {
            hy = finalY[i] * f.multiplier;
            hx = f.x[(size_t)i];
            RenderLine(lx, ly, hx, hy, n2, curve);
            lx = hx;
            ly = hy;
        }
    }
    if (hx < n2)
        RenderLine(hx, hy, n2, hy, n2, curve);
}

void VorbisDecoder::Impl::DecodeResidueCore(const Residue& r, BitReader& br, int actual, float** v, const bool* dnd,
                                            int ch, int format)
{
    int begin = (int)std::min<uint32_t>(r.begin, (uint32_t)actual);
    int end = (int)std::min<uint32_t>(r.end, (uint32_t)actual);
    const Codebook& cbook = books[(size_t)r.classbook];
    int cpc = cbook.dims;
    if (cpc <= 0)
        return;
    int nToRead = end - begin;
    if (nToRead <= 0)
        return;
    int parts = nToRead / r.partSize;
    int stride = parts + cpc;
    classifications.assign((size_t)stride * (size_t)ch, 0);
    for (int pass = 0; pass < 8; pass++) {
        int pc = 0;
        while (pc < parts) {
            if (pass == 0) {
                for (int j = 0; j < ch; j++) {
                    if (dnd[j])
                        continue;
                    int temp = cbook.DecodeScalar(br);
                    if (temp < 0)
                        return;
                    for (int i = cpc - 1; i >= 0; i--) {
                        classifications[(size_t)(j * stride + i + pc)] = temp % r.classifications;
                        temp /= r.classifications;
                    }
                }
            }
            for (int i = 0; i < cpc && pc < parts; i++) {
                for (int j = 0; j < ch; j++) {
                    if (dnd[j])
                        continue;
                    int vqclass = classifications[(size_t)(j * stride + pc)];
                    int book = r.books[vqclass][pass];
                    if (book < 0)
                        continue;
                    const Codebook& b = books[(size_t)book];
                    float* dst = v[j] + begin + pc * r.partSize;
                    int dims = b.dims;
                    if (format == 0) {
                        int step = r.partSize / dims;
                        for (int k = 0; k < step; k++) {
                            const float* e = b.DecodeVq(br);
                            if (!e)
                                return;
                            for (int d = 0; d < dims; d++)
                                dst[k + d * step] += e[d];
                        }
                    } else {
                        int k = 0;
                        while (k < r.partSize) {
                            const float* e = b.DecodeVq(br);
                            if (!e)
                                return;
                            for (int d = 0; d < dims && k < r.partSize; d++)
                                dst[k++] += e[d];
                        }
                    }
                }
                pc++;
            }
        }
    }
}

void VorbisDecoder::Impl::DecodeResidue(const Residue& r, BitReader& br, int n2, float** v, const bool* dnd, int ch)
{
    if (r.type != 2) {
        DecodeResidueCore(r, br, n2, v, dnd, ch, r.type);
        return;
    }
    bool any = false;
    for (int j = 0; j < ch; j++)
        if (!dnd[j])
            any = true;
    if (!any)
        return;
    int total = n2 * ch;
    interleave.assign((size_t)total, 0.0f);
    float* iv = interleave.data();
    bool no = false;
    DecodeResidueCore(r, br, total, &iv, &no, 1, 1);
    for (int i = 0; i < n2; i++)
        for (int j = 0; j < ch; j++)
            v[j][i] = iv[i * ch + j];
}

int VorbisDecoder::Impl::DecodePacket(const OggPacket& p)
{
    BitReader br(p.data, p.size);
    if (p.size == 0 || br.Read(1) != 0)
        return 0;   // not an audio packet
    int modeNum = (int)br.Read(modeBits);
    if (br.eop || modeNum >= (int)modes.size())
        return 0;
    const Mode& mode = modes[(size_t)modeNum];
    int n = blocksize[mode.blockflag];
    int n2 = n / 2;
    int prevFlag = 0, nextFlag = 0;
    if (mode.blockflag) {
        prevFlag = (int)br.Read(1);
        nextFlag = (int)br.Read(1);
    }
    const Mapping& mp = mappings[(size_t)mode.mapping];

    // floors (4.3.2)
    bool floorUsed[8], noResidue[8];
    floorY.resize((size_t)channels);
    for (int c = 0; c < channels; c++) {
        const Floor1& f = floors[(size_t)mp.submapFloor[mp.mux[(size_t)c]]];
        floorY[(size_t)c].resize((size_t)f.values);
        floorUsed[c] = DecodeFloor1(f, br, floorY[(size_t)c].data());
        noResidue[c] = !floorUsed[c];
        std::fill(vec[(size_t)c].begin(), vec[(size_t)c].begin() + n2, 0.0f);
    }
    for (size_t s = 0; s < mp.magnitude.size(); s++) {
        int a = mp.magnitude[s], b = mp.angle[s];
        if (!noResidue[a] || !noResidue[b])
            noResidue[a] = noResidue[b] = false;
    }
    // residues per submap (4.3.4)
    for (int s = 0; s < mp.submaps; s++) {
        float* v[8];
        bool dnd[8];
        int ch = 0;
        for (int c = 0; c < channels; c++) {
            if (mp.mux[(size_t)c] != s)
                continue;
            v[ch] = vec[(size_t)c].data();
            dnd[ch] = noResidue[c];
            ch++;
        }
        DecodeResidue(residues[(size_t)mp.submapResidue[s]], br, n2, v, dnd, ch);
    }
    // inverse coupling (4.3.5)
    for (int s = (int)mp.magnitude.size() - 1; s >= 0; s--) {
        float* mv = vec[(size_t)mp.magnitude[(size_t)s]].data();
        float* av = vec[(size_t)mp.angle[(size_t)s]].data();
        for (int i = 0; i < n2; i++) {
            float m = mv[i], a = av[i];
            float nm, na;
            if (m > 0) {
                if (a > 0) {
                    nm = m;
                    na = m - a;
                } else {
                    na = m;
                    nm = m + a;
                }
            } else {
                if (a > 0) {
                    nm = m;
                    na = m + a;
                } else {
                    na = m;
                    nm = m - a;
                }
            }
            mv[i] = nm;
            av[i] = na;
        }
    }
    // floor curve x residue, IMDCT, window (4.3.6 - 4.3.7)
    int leftStart, leftN, rightStart, rightN;
    if (mode.blockflag && !prevFlag) {
        leftN = blocksize[0] / 2;
        leftStart = n / 4 - blocksize[0] / 4;
    } else {
        leftN = n2;
        leftStart = 0;
    }
    if (mode.blockflag && !nextFlag) {
        rightN = blocksize[0] / 2;
        rightStart = n * 3 / 4 - blocksize[0] / 4;
    } else {
        rightN = n2;
        rightStart = n2;
    }
    const std::vector<float>& ls = slope[leftN == blocksize[0] / 2 ? 0 : 1];
    const std::vector<float>& rs = slope[rightN == blocksize[0] / 2 ? 0 : 1];
    for (int c = 0; c < channels; c++) {
        float* v = vec[(size_t)c].data();
        float* o = pcm[(size_t)c].data();
        if (floorUsed[c]) {
            Floor1Curve(floors[(size_t)mp.submapFloor[mp.mux[(size_t)c]]], floorY[(size_t)c].data(), n2);
            for (int i = 0; i < n2; i++)
                v[i] *= InverseDbValue(floorCurve[(size_t)i]);
            mdct[mode.blockflag]->Inverse(v, o);
        } else {
            std::fill(o, o + n, 0.0f);
            continue;
        }
        for (int i = 0; i < leftStart; i++)
            o[i] = 0.0f;
        for (int i = 0; i < leftN; i++)
            o[leftStart + i] *= ls[(size_t)i];
        for (int i = 0; i < rightN; i++)
            o[rightStart + i] *= rs[(size_t)(rightN - 1 - i)];
        for (int i = rightStart + rightN; i < n; i++)
            o[i] = 0.0f;
    }
    // overlap-add with the previous block (4.3.8): from its centre to the centre of this one
    int produced = 0;
    if (havePrev) {
        produced = prevN / 4 + n / 4;
        size_t base = out.size();
        out.resize(base + (size_t)produced * (size_t)channels);
        float* dst = out.data() + base;
        int shift = prevN / 2 - prevN * 3 / 4 + n / 4;   // current index = k + shift
        for (int k = 0; k < produced; k++) {
            for (int c = 0; c < channels; c++) {
                float s = 0.0f;
                int pi = k;   // index into the previous right half
                if (pi < prevN / 2)
                    s += prevRight[(size_t)c][(size_t)pi];
                int ci = k + shift;
                if (ci >= 0 && ci < n2)
                    s += pcm[(size_t)c][(size_t)ci];
                dst[(size_t)k * (size_t)channels + (size_t)c] = s;
            }
        }
    }
    for (int c = 0; c < channels; c++)
        std::copy(pcm[(size_t)c].begin() + n2, pcm[(size_t)c].begin() + n, prevRight[(size_t)c].begin());
    prevN = n;
    havePrev = true;

    // the last page's granule position gives the exact length (A.2)
    if (produced > 0 && p.eos && p.granule >= 0) {
        int64_t allowed = p.granule - (int64_t)emitted;
        if (allowed < produced) {
            int keep = allowed > 0 ? (int)allowed : 0;
            out.resize(out.size() - (size_t)(produced - keep) * (size_t)channels);
            produced = keep;
        }
    }
    emitted += (uint64_t)produced;
    return produced;
}

// ---------------------------------------------------------------------------------------------

VorbisDecoder::VorbisDecoder() : m(new Impl) {}
VorbisDecoder::~VorbisDecoder() {}

bool VorbisDecoder::Open(const uint8_t* data, size_t size)
{
    m.reset(new Impl);
    m->data = data;
    m->size = size;
    if (!data || size < 58)
        return m->Fail("not an Ogg Vorbis stream");
    return m->ReadHeaders();
}

int VorbisDecoder::Channels() const { return m->channels; }
int VorbisDecoder::Rate() const { return m->rate; }
uint64_t VorbisDecoder::TotalFrames() const { return m->totalFrames; }
const char* VorbisDecoder::Error() const { return m->error.c_str(); }

int VorbisDecoder::Read(float* dst, int frames)
{
    if (m->channels <= 0)
        return 0;
    int done = 0;
    size_t ch = (size_t)m->channels;
    while (done < frames) {
        size_t avail = (m->out.size() - m->outPos) / ch;
        if (avail == 0) {
            m->out.clear();
            m->outPos = 0;
            if (m->ended)
                break;
            OggPacket p;
            if (!m->ogg.NextPacket(&p)) {
                m->ended = true;
                break;
            }
            m->DecodePacket(p);
            if (p.eos)
                m->ended = true;
            continue;
        }
        size_t take = std::min(avail, (size_t)(frames - done));
        std::memcpy(dst + (size_t)done * ch, m->out.data() + m->outPos, take * ch * sizeof(float));
        m->outPos += take * ch;
        done += (int)take;
    }
    return done;
}

bool VorbisDecoder::Rewind()
{
    if (m->channels <= 0)
        return false;
    m->ResetDecode();
    return true;
}

void VorbisDecoder::InverseMdct(int n, const float* in, float* out)
{
    Mdct t(n);
    t.Inverse(in, out);
}

float VorbisDecoder::InverseDb(int i)
{
    return InverseDbValue(i);
}

bool DecodeVorbisAll(const uint8_t* data, size_t size, std::vector<float>* pcm, int* channels, int* rate)
{
    VorbisDecoder d;
    if (!d.Open(data, size))
        return false;
    *channels = d.Channels();
    *rate = d.Rate();
    pcm->clear();
    std::vector<float> buf((size_t)4096 * (size_t)d.Channels());
    for (;;) {
        int n = d.Read(buf.data(), 4096);
        if (n <= 0)
            break;
        pcm->insert(pcm->end(), buf.begin(), buf.begin() + (size_t)n * (size_t)d.Channels());
    }
    return true;
}

} } }
