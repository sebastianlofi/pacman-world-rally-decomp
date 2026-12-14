// Hand-made baseline JPEG streams for the movie tests (test_movie.cpp, test_movie_convert.cpp).
// No encoder: the test chooses the quantised DCT coefficients of every block directly
// (`CoefFn`), this file only writes the markers and the Huffman-coded data for them, and
// `Reference` computes the expected samples with a double-precision inverse DCT (T.81 A.3.3).
// No game data, no third-party code.
#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace jpeg_test {

typedef std::vector<uint8_t> Bytes;

const uint8_t kZigzag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

struct HuffSpec
{
    uint8_t counts[16];
    std::vector<uint8_t> symbols;
};

// DC: categories 0..11 (the code lengths of T.81 Table K.3).
inline HuffSpec DcTable()
{
    HuffSpec h = { { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, {} };
    for (int i = 0; i < 12; i++)
        h.symbols.push_back((uint8_t)i);
    return h;
}

// AC: all 162 run / size symbols; eight short codes, the rest 10 to 15 bits long (so the decoder's
// table lookup and its long-code path both run).
inline HuffSpec AcTable()
{
    HuffSpec h = { { 0, 1, 1, 1, 1, 1, 1, 1, 1, 4, 8, 16, 32, 64, 30, 0 }, {} };
    const uint8_t first[8] = { 0x00, 0x01, 0x02, 0x11, 0x03, 0x21, 0x04, 0xF0 };
    h.symbols.assign(first, first + 8);
    for (int r = 0; r < 16; r++)
        for (int s = 1; s <= 10; s++) {
            uint8_t v = (uint8_t)((r << 4) | s);
            bool have = false;
            for (uint8_t f : first)
                have |= f == v;
            if (!have)
                h.symbols.push_back(v);
        }
    return h;
}

struct Code
{
    uint32_t bits = 0;
    int len = 0;
};

inline std::map<int, Code> Codes(const HuffSpec& h)
{
    std::map<int, Code> m;
    uint32_t code = 0;
    size_t k = 0;
    for (int l = 1; l <= 16; l++) {
        for (int j = 0; j < h.counts[l - 1]; j++, k++, code++)
            m[h.symbols[k]] = Code{ code, l };
        code <<= 1;
    }
    return m;
}

class EntropyWriter
{
public:
    explicit EntropyWriter(Bytes& out) : m_out(out) {}
    void Bits(uint32_t v, int n)
    {
        for (int i = n - 1; i >= 0; i--) {
            m_acc = (uint8_t)((m_acc << 1) | ((v >> i) & 1));
            if (++m_n == 8)
                Flush();
        }
    }
    void Align()   // pad with 1 bits
    {
        while (m_n)
            Bits(1, 1);
    }
    bool stuffed = false;

private:
    void Flush()
    {
        m_out.push_back(m_acc);
        if (m_acc == 0xFF) {
            m_out.push_back(0x00);
            stuffed = true;
        }
        m_acc = 0;
        m_n = 0;
    }
    Bytes& m_out;
    uint8_t m_acc = 0;
    int m_n = 0;
};

struct Comp
{
    int id = 1, h = 1, v = 1, tq = 0;
};

struct Spec
{
    int width = 16, height = 16;
    std::vector<Comp> comps;
    uint16_t q[2][64];                // zigzag order
    bool q16 = false;                 // 16-bit DQT entries
    int restart = 0;                  // DRI (MCUs), 0 = none
    bool interleaved = true;          // one scan with every component, else one scan each
    int sof = 0xC0;
    int precision = 8;
    bool extras = true;               // APP0 + COM segments the decoder skips

    int Hmax() const { int m = 1; for (const Comp& c : comps) m = c.h > m ? c.h : m; return m; }
    int Vmax() const { int m = 1; for (const Comp& c : comps) m = c.v > m ? c.v : m; return m; }
    int PlaneW(int c) const { return (width * comps[(size_t)c].h + Hmax() - 1) / Hmax(); }
    int PlaneH(int c) const { return (height * comps[(size_t)c].v + Vmax() - 1) / Vmax(); }
};

// 4:2:0 (Y 2x2, Cb / Cr 1x1), 4:2:2 (2x1), 4:4:4, grey.
inline Spec MakeSpec(int w, int h, int hy, int vy, int ncomp = 3)
{
    Spec s;
    s.width = w;
    s.height = h;
    s.comps.push_back(Comp{ 1, hy, vy, 0 });
    if (ncomp == 3) {
        s.comps.push_back(Comp{ 2, 1, 1, 1 });
        s.comps.push_back(Comp{ 3, 1, 1, 1 });
    }
    for (int k = 0; k < 64; k++) {
        s.q[0][k] = (uint16_t)(1 + (k * 7) % 9);    // varied, so a zigzag mix-up shows
        s.q[1][k] = (uint16_t)(2 + (k * 5) % 7);
    }
    return s;
}

// Quantised coefficient of component c, block (bx, by), natural index k (row-major).
typedef std::function<int(int c, int bx, int by, int k)> CoefFn;

// A deterministic pseudo-random coefficient set: DC within +-60, sparse small AC values, now and
// then a large one (all Huffman categories up to 10).
inline int Hash(int c, int bx, int by, int k, int salt)
{
    uint32_t x = (uint32_t)(c * 73856093) ^ (uint32_t)(bx * 19349663) ^ (uint32_t)(by * 83492791) ^ (uint32_t)(k * 2654435761u) ^ (uint32_t)salt;
    x ^= x >> 13;
    x *= 0x5bd1e995u;
    x ^= x >> 15;
    return (int)(x & 0x7FFFFFFF);
}
inline CoefFn RandomCoefs(int salt)
{
    return [salt](int c, int bx, int by, int k) {
        int r = Hash(c, bx, by, k, salt);
        if (k == 0)
            return r % 121 - 60;
        int zz = 0;
        while (kZigzag[zz] != k)
            zz++;
        int p = r % 1000;
        if (p < 3)
            return (r / 1000) % 2 ? 300 + (r / 2000) % 700 : -(300 + (r / 2000) % 700);
        if (p < (zz < 12 ? 400 : zz < 30 ? 120 : 30))
            return (r / 1000) % 41 - 20;
        return 0;
    };
}

inline int Category(int v)
{
    int a = v < 0 ? -v : v, n = 0;
    while (a) {
        n++;
        a >>= 1;
    }
    return n;
}

inline void Put16(Bytes& b, int v)
{
    b.push_back((uint8_t)(v >> 8));
    b.push_back((uint8_t)v);
}

inline void Segment(Bytes& b, int marker, const Bytes& body)
{
    b.push_back(0xFF);
    b.push_back((uint8_t)marker);
    Put16(b, (int)body.size() + 2);
    b.insert(b.end(), body.begin(), body.end());
}

inline Bytes Encode(const Spec& s, const CoefFn& coef, bool* stuffed = nullptr)
{
    Bytes b = { 0xFF, 0xD8 };
    if (s.extras) {
        Segment(b, 0xE0, { 'J', 'F', 'I', 'F', 0, 1, 2, 0, 0, 1, 0, 1, 0, 0 });
        Segment(b, 0xFE, { 't', 'e', 's', 't' });
    }
    for (int t = 0; t < 2; t++) {
        Bytes q = { (uint8_t)((s.q16 ? 0x10 : 0) | t) };
        for (int k = 0; k < 64; k++) {
            if (s.q16)
                q.push_back((uint8_t)(s.q[t][k] >> 8));
            q.push_back((uint8_t)s.q[t][k]);
        }
        Segment(b, 0xDB, q);
    }
    Bytes sof = { (uint8_t)s.precision };
    Put16(sof, s.height);
    Put16(sof, s.width);
    sof.push_back((uint8_t)s.comps.size());
    for (const Comp& c : s.comps) {
        sof.push_back((uint8_t)c.id);
        sof.push_back((uint8_t)((c.h << 4) | c.v));
        sof.push_back((uint8_t)c.tq);
    }
    Segment(b, s.sof, sof);
    HuffSpec dc = DcTable(), ac = AcTable();
    for (int t = 0; t < 2; t++)
        for (int cls = 0; cls < 2; cls++) {
            const HuffSpec& h = cls ? ac : dc;
            Bytes d = { (uint8_t)((cls << 4) | t) };
            d.insert(d.end(), h.counts, h.counts + 16);
            d.insert(d.end(), h.symbols.begin(), h.symbols.end());
            Segment(b, 0xC4, d);
        }
    if (s.restart) {
        Bytes r;
        Put16(r, s.restart);
        Segment(b, 0xDD, r);
    }
    std::map<int, Code> dcc = Codes(dc), acc = Codes(ac);
    bool anyStuffed = false;

    std::vector<std::vector<int>> scans;
    if (s.interleaved) {
        std::vector<int> all;
        for (size_t c = 0; c < s.comps.size(); c++)
            all.push_back((int)c);
        scans.push_back(all);
    } else {
        for (size_t c = 0; c < s.comps.size(); c++)
            scans.push_back({ (int)c });
    }
    for (const std::vector<int>& sc : scans) {
        Bytes sos = { (uint8_t)sc.size() };
        for (int c : sc) {
            sos.push_back((uint8_t)s.comps[(size_t)c].id);
            int t = c == 0 ? 0 : 1;
            sos.push_back((uint8_t)((t << 4) | t));
        }
        sos.push_back(0);
        sos.push_back(63);
        sos.push_back(0);
        Segment(b, 0xDA, sos);
        EntropyWriter w(b);
        int pred[3] = { 0, 0, 0 };
        int mcusX, mcusY;
        if (sc.size() == 1) {
            mcusX = (s.PlaneW(sc[0]) + 7) / 8;
            mcusY = (s.PlaneH(sc[0]) + 7) / 8;
        } else {
            mcusX = (s.width + 8 * s.Hmax() - 1) / (8 * s.Hmax());
            mcusY = (s.height + 8 * s.Vmax() - 1) / (8 * s.Vmax());
        }
        int mcu = 0, rst = 0;
        for (int my = 0; my < mcusY; my++)
            for (int mx = 0; mx < mcusX; mx++) {
                if (s.restart && mcu > 0 && mcu % s.restart == 0) {
                    w.Align();
                    b.push_back(0xFF);
                    b.push_back((uint8_t)(0xD0 + (rst++ & 7)));
                    pred[0] = pred[1] = pred[2] = 0;
                }
                for (int c : sc) {
                    const Comp& cp = s.comps[(size_t)c];
                    int bh = sc.size() == 1 ? 1 : cp.h, bv = sc.size() == 1 ? 1 : cp.v;
                    int t = c == 0 ? 0 : 1;
                    (void)t;
                    for (int by = 0; by < bv; by++)
                        for (int bx = 0; bx < bh; bx++) {
                            int X = mx * bh + bx, Y = my * bv + by;
                            int v0 = coef(c, X, Y, 0);
                            int diff = v0 - pred[c];
                            pred[c] = v0;
                            int cat = Category(diff);
                            w.Bits(dcc[cat].bits, dcc[cat].len);
                            if (cat)
                                w.Bits((uint32_t)(diff < 0 ? diff + (1 << cat) - 1 : diff), cat);
                            int run = 0;
                            for (int zz = 1; zz < 64; zz++) {
                                int v = coef(c, X, Y, kZigzag[zz]);
                                if (!v) {
                                    run++;
                                    continue;
                                }
                                while (run > 15) {
                                    w.Bits(acc[0xF0].bits, acc[0xF0].len);
                                    run -= 16;
                                }
                                int sz = Category(v);
                                int sym = (run << 4) | sz;
                                w.Bits(acc[sym].bits, acc[sym].len);
                                w.Bits((uint32_t)(v < 0 ? v + (1 << sz) - 1 : v), sz);
                                run = 0;
                            }
                            if (run)
                                w.Bits(acc[0x00].bits, acc[0x00].len);
                        }
                }
                mcu++;
            }
        w.Align();
        anyStuffed |= w.stuffed;
    }
    b.push_back(0xFF);
    b.push_back(0xD9);
    if (stuffed)
        *stuffed = anyStuffed;
    return b;
}

// Expected sample (x, y) of plane c: the block's dequantised coefficients through the inverse DCT
// of T.81 A.3.3 in double precision, + 128, rounded and clamped.
inline int Reference(const Spec& s, const CoefFn& coef, int c, int x, int y)
{
    const double pi = 3.14159265358979323846;
    int bx = x / 8, by = y / 8, px = x % 8, py = y % 8;
    const uint16_t* q = s.q[s.comps[(size_t)c].tq];
    double sum = 0;
    for (int zz = 0; zz < 64; zz++) {
        int k = kZigzag[zz];
        int v = coef(c, bx, by, k);
        if (!v)
            continue;
        int fv = k / 8, fu = k % 8;
        double cu = fu ? 1.0 : 1.0 / std::sqrt(2.0), cv = fv ? 1.0 : 1.0 / std::sqrt(2.0);
        double d = (double)v * q[zz];
        if (d > 32767)
            d = 32767;
        if (d < -32767)
            d = -32767;
        sum += cu * cv * d * std::cos((2 * px + 1) * fu * pi / 16) * std::cos((2 * py + 1) * fv * pi / 16);
    }
    double r = sum / 4 + 128;
    int i = (int)std::floor(r + 0.5);
    return i < 0 ? 0 : i > 255 ? 255 : i;
}

// A flat-colour 4:2:0 picture (DC only): luma `y`, chroma `cb` / `cr` everywhere (+-1 after the
// rounding of the DC level). The converter tests use it for FFmpeg's stand-in output.
inline Bytes FlatPicture(int w, int h, int y, int cb, int cr)
{
    Spec s = MakeSpec(w, h, 2, 2);
    for (int k = 0; k < 64; k++)
        s.q[0][k] = s.q[1][k] = 1;
    s.extras = false;
    int lv[3] = { y, cb, cr };
    // DC coefficient (quantiser 1) for level L: (L - 128) * 8.
    return Encode(s, [lv](int c, int, int, int k) { return k == 0 ? (lv[c] - 128) * 8 : 0; });
}

}
