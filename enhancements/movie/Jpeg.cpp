#include "movie/Jpeg.h"

#include <algorithm>
#include <cstring>

namespace pmr { namespace enh { namespace movie {

namespace {

// Zigzag position -> natural (row-major) position in the 8x8 block.
const uint8_t kZigzag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

// 8-point inverse DCT basis: kIdct[u][x] = round(C(u) / 2 * cos((2x + 1) u pi / 16) * 2^13),
// C(0) = 1 / sqrt(2), else 1. The 2-D inverse is this applied to rows, then to columns.
const int32_t kIdct[8][8] = {
    { 2896,  2896,  2896,  2896,  2896,  2896,  2896,  2896 },
    { 4017,  3406,  2276,   799,  -799, -2276, -3406, -4017 },
    { 3784,  1567, -1567, -3784, -3784, -1567,  1567,  3784 },
    { 3406,  -799, -4017, -2276,  2276,  4017,   799, -3406 },
    { 2896, -2896, -2896,  2896,  2896, -2896, -2896,  2896 },
    { 2276, -4017,   799,  3406, -3406,  -799,  4017, -2276 },
    { 1567, -3784,  3784, -1567, -1567,  3784, -3784,  1567 },
    {  799, -2276,  3406, -4017,  4017, -3406,  2276,  -799 },
};

inline int32_t Clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

// coef: dequantised coefficients in natural order, each within +-32767. Writes 8x8 samples.
void InverseDct(const int32_t* coef, uint8_t* dst, int stride)
{
    // Rows: 3 fractional bits kept. |sum| <= 8 * 32767 * 4017 < 2^31.
    int32_t r[64];
    for (int v = 0; v < 8; v++) {
        const int32_t* f = coef + v * 8;
        int32_t* o = r + v * 8;
        bool ac = false;
        for (int u = 1; u < 8; u++)
            ac |= f[u] != 0;
        if (!ac) {
            int32_t dc = Clamp((f[0] * kIdct[0][0] + (1 << 9)) >> 10, -65535, 65535);
            for (int x = 0; x < 8; x++)
                o[x] = dc;
            continue;
        }
        for (int x = 0; x < 8; x++) {
            int32_t s = 0;
            for (int u = 0; u < 8; u++)
                s += f[u] * kIdct[u][x];
            o[x] = Clamp((s + (1 << 9)) >> 10, -65535, 65535);   // valid data stays within 2^15
        }
    }
    // Columns: 2^13 * 2^3 = 2^16 to remove. |sum| <= 8 * 65535 * 4017 < 2^31.
    for (int x = 0; x < 8; x++)
        for (int y = 0; y < 8; y++) {
            int32_t s = 0;
            for (int v = 0; v < 8; v++)
                s += r[v * 8 + x] * kIdct[v][y];
            dst[y * stride + x] = (uint8_t)Clamp(((s + (1 << 15)) >> 16) + 128, 0, 255);
        }
}

inline int Be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }

bool Fail(std::string* err, const std::string& what)
{
    if (err)
        *err = what;
    return false;
}

const char* SofName(int m)
{
    switch (m) {
    case 0xC2: return "progressive JPEG";
    case 0xC3: return "lossless JPEG";
    case 0xC5: case 0xC6: case 0xC7: return "hierarchical JPEG";
    case 0xC9: case 0xCA: case 0xCB: case 0xCD: case 0xCE: case 0xCF: return "arithmetic-coded JPEG";
    default: return nullptr;
    }
}

}

// ---- headers --------------------------------------------------------------------------------

bool ReadJpegHeader(const uint8_t* p, size_t n, JpegHeader* out, std::string* err)
{
    if (n < 4 || p[0] != 0xFF || p[1] != 0xD8)
        return Fail(err, "not a JPEG picture (no SOI)");
    size_t i = 2;
    while (i + 4 <= n) {
        if (p[i] != 0xFF)
            return Fail(err, "JPEG: marker expected");
        while (i + 1 < n && p[i + 1] == 0xFF)
            i++;
        if (i + 4 > n)
            break;
        int m = p[i + 1];
        if (m == 0xD9 || m == 0xDA)
            break;
        if ((m >= 0xD0 && m <= 0xD7) || m == 0x01) {
            i += 2;
            continue;
        }
        size_t len = (size_t)Be16(p + i + 2);
        if (len < 2 || i + 2 + len > n)
            return Fail(err, "JPEG: segment runs past the end");
        if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
            const uint8_t* s = p + i + 4;
            if (len < 8)
                return Fail(err, "JPEG: short frame header");
            out->sof = m - 0xC0;
            out->height = Be16(s + 1);
            out->width = Be16(s + 3);
            out->components = s[5];
            if (len < 8 + 3 * (size_t)out->components)
                return Fail(err, "JPEG: short frame header");
            for (int c = 0; c < out->components && c < 3; c++) {
                out->h[c] = s[6 + c * 3 + 1] >> 4;
                out->v[c] = s[6 + c * 3 + 1] & 15;
            }
            return true;
        }
        i += 2 + len;
    }
    return Fail(err, "JPEG: no frame header");
}

bool SplitJpegStream(const uint8_t* p, size_t n, std::vector<std::pair<size_t, size_t>>* out, std::string* err)
{
    out->clear();
    size_t pos = 0;
    while (pos < n) {
        if (pos + 4 > n || p[pos] != 0xFF || p[pos + 1] != 0xD8)
            return Fail(err, "Motion JPEG: picture " + std::to_string(out->size()) + " does not start with SOI");
        size_t i = pos + 2;
        for (;;) {
            if (i + 2 > n)
                return Fail(err, "Motion JPEG: picture " + std::to_string(out->size()) + " is cut short");
            if (p[i] != 0xFF)
                return Fail(err, "Motion JPEG: marker expected in picture " + std::to_string(out->size()));
            if (p[i + 1] == 0xFF) {
                i++;
                continue;
            }
            int m = p[i + 1];
            if (m == 0xD9) {
                i += 2;
                break;
            }
            if ((m >= 0xD0 && m <= 0xD7) || m == 0x01) {
                i += 2;
                continue;
            }
            if (i + 4 > n)
                return Fail(err, "Motion JPEG: picture " + std::to_string(out->size()) + " is cut short");
            size_t end = i + 2 + (size_t)Be16(p + i + 2);
            if (end > n || end < i + 4)
                return Fail(err, "Motion JPEG: segment runs past the end in picture " + std::to_string(out->size()));
            i = end;
            if (m == 0xDA) {
                // Entropy-coded data up to the next marker that is not a restart marker.
                while (i + 1 < n && !(p[i] == 0xFF && p[i + 1] != 0x00 && !(p[i + 1] >= 0xD0 && p[i + 1] <= 0xD7)))
                    i++;
                if (i + 1 >= n)
                    return Fail(err, "Motion JPEG: picture " + std::to_string(out->size()) + " is cut short");
            }
        }
        out->push_back(std::make_pair(pos, i - pos));
        pos = i;
    }
    return true;
}

// ---- entropy-coded data -----------------------------------------------------------------------

bool JpegDecoder::BuildHuffman(Huffman& t, const uint8_t counts[16], const uint8_t* symbols, int nsym, std::string* err)
{
    std::memset(t.fast, 0, sizeof(t.fast));
    std::memcpy(t.symbols, symbols, (size_t)nsym);
    int32_t code = 0;
    int k = 0;
    for (int l = 1; l <= 16; l++) {
        int c = counts[l - 1];
        t.valptr[l] = k;
        t.mincode[l] = code;
        for (int j = 0; j < c; j++, k++, code++)
            if (l <= 9) {
                int shift = 9 - l;
                for (int f = 0; f < (1 << shift); f++)
                    t.fast[(code << shift) | f] = (uint16_t)((l << 8) | symbols[k]);
            }
        t.maxcode[l] = c ? code - 1 : -1;
        if (code > (1 << l))
            return Fail(err, "JPEG: invalid Huffman table");
        code <<= 1;
    }
    t.maxcode[17] = 0x7FFFFFFF;
    t.defined = true;
    return true;
}

void JpegDecoder::Fill()
{
    while (m_nbits <= 56) {
        uint8_t b = 0;
        if (!m_marker && m_pos < m_n) {
            b = m_p[m_pos];
            if (b == 0xFF) {
                uint8_t next = m_pos + 1 < m_n ? m_p[m_pos + 1] : 0xD9;
                if (next == 0x00) {
                    m_pos += 2;
                } else {
                    m_marker = true;   // stays on the marker
                    b = 0;
                    m_pad++;
                }
            } else {
                m_pos++;
            }
        } else {
            m_pad++;
        }
        m_bits = (m_bits << 8) | b;
        m_nbits += 8;
    }
}

int JpegDecoder::DecodeSymbol(const Huffman& t)
{
    if (m_nbits < 16)
        Fill();
    int peek = (int)((m_bits >> (m_nbits - 9)) & 511);
    int f = t.fast[peek];
    if (f) {
        m_nbits -= f >> 8;
        return f & 255;
    }
    for (int l = 10; l <= 16; l++) {
        int32_t code = (int32_t)((m_bits >> (m_nbits - l)) & ((1u << l) - 1));
        if (t.maxcode[l] >= 0 && code <= t.maxcode[l] && code >= t.mincode[l]) {
            m_nbits -= l;
            return t.symbols[t.valptr[l] + code - t.mincode[l]];
        }
    }
    return -1;
}

int JpegDecoder::Receive(int s)
{
    if (s == 0)
        return 0;
    if (m_nbits < s)
        Fill();
    int v = (int)((m_bits >> (m_nbits - s)) & ((1u << s) - 1));
    m_nbits -= s;
    return v < (1 << (s - 1)) ? v - (1 << s) + 1 : v;   // T.81 F.2.2.1 EXTEND
}

bool JpegDecoder::DecodeBlock(Component& c, uint8_t* dst, int stride)
{
    int32_t coef[64];
    std::memset(coef, 0, sizeof(coef));
    const uint16_t* q = m_q[c.tq];
    int t = DecodeSymbol(m_dc[c.td]);
    if (t < 0 || t > 15)
        return false;
    c.dcPred = Clamp(c.dcPred + Receive(t), -65535, 65535);
    coef[0] = (int32_t)std::max<int64_t>(-32767, std::min<int64_t>(32767, (int64_t)c.dcPred * q[0]));
    for (int k = 1; k < 64;) {
        int rs = DecodeSymbol(m_ac[c.ta]);
        if (rs < 0)
            return false;
        int r = rs >> 4, s = rs & 15;
        if (s == 0) {
            if (r != 15)
                break;           // end of block
            k += 16;
            continue;
        }
        k += r;
        if (k > 63)
            return false;
        int64_t v = (int64_t)Receive(s) * q[k];
        coef[kZigzag[k]] = (int32_t)std::max<int64_t>(-32767, std::min<int64_t>(32767, v));
        k++;
    }
    if (m_nbits < (int)m_pad * 8)
        return false;            // read past the end of the data
    InverseDct(coef, dst, stride);
    return true;
}

bool JpegDecoder::Scan(const uint8_t* p, size_t n, size_t* pos, const int* scomp, int ns, JpegImage* out, std::string* err)
{
    m_p = p;
    m_n = n;
    m_pos = *pos;
    m_bits = 0;
    m_nbits = 0;
    m_pad = 0;
    m_marker = false;
    for (int i = 0; i < m_ncomp; i++)
        m_comp[i].dcPred = 0;

    int mcusX, mcusY;
    if (ns == 1) {
        const JpegImage::Plane& pl = out->planes[scomp[0]];
        mcusX = (pl.width + 7) / 8;
        mcusY = (pl.height + 7) / 8;
    } else {
        mcusX = (out->width + 8 * out->hmax - 1) / (8 * out->hmax);
        mcusY = (out->height + 8 * out->vmax - 1) / (8 * out->vmax);
    }
    int sinceRestart = 0;
    for (int my = 0; my < mcusY; my++)
        for (int mx = 0; mx < mcusX; mx++) {
            if (m_restart && sinceRestart == m_restart) {
                // Byte-aligned restart marker: drop the bits left, expect RSTn, reset the predictors.
                if (m_nbits < (int)m_pad * 8)
                    return Fail(err, "JPEG: entropy-coded data ends early");
                m_bits = 0;
                m_nbits = 0;
                m_pad = 0;
                if (!m_marker) {
                    // Skip to the marker (only padding bits can be left).
                    while (m_pos < m_n && m_p[m_pos] != 0xFF)
                        m_pos++;
                }
                while (m_pos + 1 < m_n && m_p[m_pos] == 0xFF && m_p[m_pos + 1] == 0xFF)
                    m_pos++;
                if (m_pos + 1 >= m_n || m_p[m_pos] != 0xFF || m_p[m_pos + 1] < 0xD0 || m_p[m_pos + 1] > 0xD7)
                    return Fail(err, "JPEG: restart marker missing");
                m_pos += 2;
                m_marker = false;
                for (int i = 0; i < m_ncomp; i++)
                    m_comp[i].dcPred = 0;
                sinceRestart = 0;
            }
            for (int s = 0; s < ns; s++) {
                Component& c = m_comp[scomp[s]];
                JpegImage::Plane& pl = out->planes[scomp[s]];
                int bh = ns == 1 ? 1 : c.h, bv = ns == 1 ? 1 : c.v;
                for (int by = 0; by < bv; by++)
                    for (int bx = 0; bx < bh; bx++) {
                        int x = (mx * bh + bx) * 8, y = (my * bv + by) * 8;
                        if (!DecodeBlock(c, pl.data.data() + (size_t)y * pl.stride + x, pl.stride))
                            return Fail(err, "JPEG: damaged entropy-coded data");
                    }
            }
            sinceRestart++;
        }
    // Continue at the marker after the data.
    if (!m_marker)
        while (m_pos < m_n && !(m_p[m_pos] == 0xFF && m_pos + 1 < m_n && m_p[m_pos + 1] != 0x00))
            m_pos++;
    *pos = m_pos;
    return true;
}

// ---- pictures ---------------------------------------------------------------------------------

bool JpegDecoder::Decode(const uint8_t* p, size_t n, JpegImage* out, std::string* err)
{
    if (n < 4 || p[0] != 0xFF || p[1] != 0xD8)
        return Fail(err, "not a JPEG picture (no SOI)");
    m_restart = 0;
    m_ncomp = 0;
    bool frame = false;
    bool scanned[3] = { false, false, false };
    size_t i = 2;
    for (;;) {
        if (i >= n)
            break;               // no EOI: accepted when every component was decoded
        if (p[i] != 0xFF)
            return Fail(err, "JPEG: marker expected");
        while (i + 1 < n && p[i + 1] == 0xFF)
            i++;
        if (i + 1 >= n)
            break;
        int m = p[i + 1];
        if (m == 0xD9)
            break;
        if (m == 0xD8 || (m >= 0xD0 && m <= 0xD7))
            return Fail(err, "JPEG: unexpected marker");
        if (m == 0x01) {
            i += 2;
            continue;
        }
        if (i + 4 > n)
            return Fail(err, "JPEG: cut short");
        size_t len = (size_t)Be16(p + i + 2);
        if (len < 2 || i + 2 + len > n)
            return Fail(err, "JPEG: segment runs past the end");
        const uint8_t* s = p + i + 4;
        size_t sl = len - 2;
        size_t next = i + 2 + len;
        if (const char* what = SofName(m))
            return Fail(err, std::string("JPEG: ") + what + " is not supported (baseline only)");
        switch (m) {
        case 0xC0:
        case 0xC1: {
            if (frame)
                return Fail(err, "JPEG: second frame header");
            if (sl < 6)
                return Fail(err, "JPEG: short frame header");
            if (s[0] != 8)
                return Fail(err, "JPEG: only 8-bit samples are supported");
            int h = Be16(s + 1), w = Be16(s + 3), nc = s[5];
            if (h == 0)
                return Fail(err, "JPEG: height in a DNL marker is not supported");
            if (w == 0 || w > 8192 || h > 8192)
                return Fail(err, "JPEG: picture size out of range");
            if (nc != 1 && nc != 3)
                return Fail(err, "JPEG: only grey or 3-component pictures are supported");
            if (sl < 6 + 3 * (size_t)nc)
                return Fail(err, "JPEG: short frame header");
            out->width = w;
            out->height = h;
            out->components = nc;
            out->hmax = out->vmax = 1;
            for (int c = 0; c < nc; c++) {
                Component& k = m_comp[c];
                k.id = s[6 + c * 3];
                k.h = s[7 + c * 3] >> 4;
                k.v = s[7 + c * 3] & 15;
                k.tq = s[8 + c * 3];
                if (k.h < 1 || k.h > 2 || k.v < 1 || k.v > 2 || k.tq > 3)
                    return Fail(err, "JPEG: sampling factors or table number out of range");
                out->hmax = std::max(out->hmax, k.h);
                out->vmax = std::max(out->vmax, k.v);
            }
            int mcusX = (w + 8 * out->hmax - 1) / (8 * out->hmax), mcusY = (h + 8 * out->vmax - 1) / (8 * out->vmax);
            for (int c = 0; c < nc; c++) {
                JpegImage::Plane& pl = out->planes[c];
                pl.h = m_comp[c].h;
                pl.v = m_comp[c].v;
                pl.width = (w * pl.h + out->hmax - 1) / out->hmax;
                pl.height = (h * pl.v + out->vmax - 1) / out->vmax;
                pl.stride = mcusX * pl.h * 8;
                size_t need = (size_t)pl.stride * (size_t)(mcusY * pl.v * 8);
                if (pl.data.size() < need)
                    pl.data.resize(need);
            }
            for (int c = nc; c < 3; c++)
                out->planes[c] = JpegImage::Plane();
            m_ncomp = nc;
            frame = true;
            break;
        }
        case 0xC4: {
            size_t k = 0;
            while (k < sl) {
                if (sl - k < 17)
                    return Fail(err, "JPEG: short Huffman table");
                int tc = s[k] >> 4, th = s[k] & 15;
                if (tc > 1 || th > 3)
                    return Fail(err, "JPEG: Huffman table number out of range");
                int total = 0;
                for (int l = 0; l < 16; l++)
                    total += s[k + 1 + l];
                if (total > 256 || sl - k - 17 < (size_t)total)
                    return Fail(err, "JPEG: short Huffman table");
                if (!BuildHuffman(tc ? m_ac[th] : m_dc[th], s + k + 1, s + k + 17, total, err))
                    return false;
                k += 17 + (size_t)total;
            }
            break;
        }
        case 0xDB: {
            size_t k = 0;
            while (k < sl) {
                int pq = s[k] >> 4, tq = s[k] & 15;
                if (pq > 1 || tq > 3)
                    return Fail(err, "JPEG: quantisation table number out of range");
                size_t sz = pq ? 128 : 64;
                if (sl - k - 1 < sz)
                    return Fail(err, "JPEG: short quantisation table");
                for (int j = 0; j < 64; j++)
                    m_q[tq][j] = (uint16_t)(pq ? Be16(s + k + 1 + j * 2) : s[k + 1 + j]);
                m_qDefined[tq] = true;
                k += 1 + sz;
            }
            break;
        }
        case 0xDD:
            if (sl < 2)
                return Fail(err, "JPEG: short restart interval");
            m_restart = Be16(s);
            break;
        case 0xDC:
            return Fail(err, "JPEG: DNL is not supported");
        case 0xDA: {
            if (!frame)
                return Fail(err, "JPEG: scan before the frame header");
            if (sl < 1)
                return Fail(err, "JPEG: short scan header");
            int ns = s[0];
            if (ns < 1 || ns > m_ncomp || sl < 4 + 2 * (size_t)ns)
                return Fail(err, "JPEG: bad scan header");
            int scomp[3];
            int blocks = 0;
            for (int j = 0; j < ns; j++) {
                int id = s[1 + j * 2], c = -1;
                for (int q = 0; q < m_ncomp; q++)
                    if (m_comp[q].id == id)
                        c = q;
                if (c < 0)
                    return Fail(err, "JPEG: scan names an unknown component");
                for (int q = 0; q < j; q++)
                    if (scomp[q] == c)
                        return Fail(err, "JPEG: component twice in a scan");
                scomp[j] = c;
                m_comp[c].td = s[2 + j * 2] >> 4;
                m_comp[c].ta = s[2 + j * 2] & 15;
                if (m_comp[c].td > 3 || m_comp[c].ta > 3 || !m_dc[m_comp[c].td].defined || !m_ac[m_comp[c].ta].defined)
                    return Fail(err, "JPEG: scan uses an undefined Huffman table");
                if (!m_qDefined[m_comp[c].tq])
                    return Fail(err, "JPEG: undefined quantisation table");
                blocks += m_comp[c].h * m_comp[c].v;
            }
            if (ns > 1 && blocks > 10)
                return Fail(err, "JPEG: too many blocks in an MCU");
            const uint8_t* t = s + 1 + 2 * ns;
            if (t[0] != 0 || t[1] != 63 || t[2] != 0)
                return Fail(err, "JPEG: not a sequential scan");
            size_t pos = next;
            if (!Scan(p, n, &pos, scomp, ns, out, err))
                return false;
            for (int j = 0; j < ns; j++)
                scanned[scomp[j]] = true;
            next = pos;
            break;
        }
        default:
            break;               // APPn, COM and the rest: skipped
        }
        i = next;
    }
    if (!frame)
        return Fail(err, "JPEG: no frame header");
    for (int c = 0; c < m_ncomp; c++)
        if (!scanned[c])
            return Fail(err, "JPEG: a component has no scan");
    return true;
}

} } }
