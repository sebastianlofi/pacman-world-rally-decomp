#include "content/Texture.h"
#include "content/Inflate.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace pmr { namespace enh { namespace content {

static void Rgb565(uint16_t c, uint8_t* o)
{
    unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    o[0] = (uint8_t)(r << 3 | r >> 2);
    o[1] = (uint8_t)(g << 2 | g >> 4);
    o[2] = (uint8_t)(b << 3 | b >> 2);
    o[3] = 255;
}

// One 4x4 colour block: endpoints c0 / c1, 32 bits of 2-bit indices (bit order given by `idx`).
static void ColourBlock(uint16_t c0, uint16_t c1, bool forceFour, uint8_t pal[4][4])
{
    Rgb565(c0, pal[0]);
    Rgb565(c1, pal[1]);
    if (c0 > c1 || forceFour) {
        for (int k = 0; k < 3; k++) {
            pal[2][k] = (uint8_t)((2 * pal[0][k] + pal[1][k]) / 3);
            pal[3][k] = (uint8_t)((pal[0][k] + 2 * pal[1][k]) / 3);
        }
        pal[2][3] = pal[3][3] = 255;
    } else {
        for (int k = 0; k < 3; k++)
            pal[2][k] = (uint8_t)((pal[0][k] + pal[1][k]) / 2);
        pal[2][3] = 255;
        pal[3][0] = pal[3][1] = pal[3][2] = pal[3][3] = 0;
    }
}

size_t DxtSize(uint32_t w, uint32_t h, bool dxt5)
{
    size_t blocks = (size_t)((w + 3) / 4) * ((h + 3) / 4);
    return blocks * (dxt5 ? 16 : 8);
}

static void DecodeDxt(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba, bool dxt5)
{
    const uint8_t* p = src;
    for (uint32_t by = 0; by < h; by += 4) {
        for (uint32_t bx = 0; bx < w; bx += 4) {
            uint8_t alpha[16];
            bool hasAlpha = false;
            if (dxt5) {
                uint8_t a0 = p[0], a1 = p[1];
                uint64_t bits = 0;
                for (int i = 0; i < 6; i++)
                    bits |= (uint64_t)p[2 + i] << (8 * i);
                uint8_t tab[8];
                tab[0] = a0;
                tab[1] = a1;
                if (a0 > a1) {
                    for (int i = 0; i < 6; i++)
                        tab[2 + i] = (uint8_t)(((6 - i) * a0 + (1 + i) * a1) / 7);
                } else {
                    for (int i = 0; i < 4; i++)
                        tab[2 + i] = (uint8_t)(((4 - i) * a0 + (1 + i) * a1) / 5);
                    tab[6] = 0;
                    tab[7] = 255;
                }
                for (int i = 0; i < 16; i++)
                    alpha[i] = tab[(bits >> (3 * i)) & 7];
                hasAlpha = true;
                p += 8;
            }
            uint8_t pal[4][4];
            ColourBlock(Le16(p), Le16(p + 2), dxt5, pal);
            uint32_t bits = Le32(p + 4);
            p += 8;
            for (int i = 0; i < 16; i++) {
                uint32_t x = bx + (i & 3), y = by + (i >> 2);
                if (x >= w || y >= h)
                    continue;
                uint8_t* o = rgba + ((size_t)y * w + x) * 4;
                std::memcpy(o, pal[(bits >> (2 * i)) & 3], 4);
                if (hasAlpha)
                    o[3] = alpha[i];
            }
        }
    }
}

void DecodeDxt1(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba) { DecodeDxt(src, w, h, rgba, false); }
void DecodeDxt5(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba) { DecodeDxt(src, w, h, rgba, true); }

void PspUnswizzle(const uint8_t* src, uint32_t rowBytes, uint32_t rows, uint8_t* dst)
{
    uint32_t bw = rowBytes / 16;
    const uint8_t* p = src;
    for (uint32_t by = 0; by < rows; by += 8)
        for (uint32_t bx = 0; bx < bw; bx++)
            for (uint32_t y = 0; y < 8; y++, p += 16)
                std::memcpy(dst + (size_t)(by + y) * rowBytes + bx * 16, p, 16);
}

void PspSwizzle(const uint8_t* src, uint32_t rowBytes, uint32_t rows, uint8_t* dst)
{
    uint32_t bw = rowBytes / 16;
    uint8_t* p = dst;
    for (uint32_t by = 0; by < rows; by += 8)
        for (uint32_t bx = 0; bx < bw; bx++)
            for (uint32_t y = 0; y < 8; y++, p += 16)
                std::memcpy(p, src + (size_t)(by + y) * rowBytes + bx * 16, 16);
}

void DecodeGcCmpr(const uint8_t* src, uint32_t w, uint32_t h, uint8_t* rgba)
{
    const uint8_t* p = src;
    for (uint32_t ty = 0; ty < h; ty += 8) {
        for (uint32_t tx = 0; tx < w; tx += 8) {
            for (int sub = 0; sub < 4; sub++) {
                uint32_t sx = tx + (sub & 1) * 4, sy = ty + (sub >> 1) * 4;
                uint8_t pal[4][4];
                ColourBlock(Be16(p), Be16(p + 2), false, pal);
                for (int row = 0; row < 4; row++) {
                    uint8_t bits = p[4 + row];
                    for (int col = 0; col < 4; col++) {
                        uint32_t x = sx + col, y = sy + row;
                        if (x < w && y < h)
                            std::memcpy(rgba + ((size_t)y * w + x) * 4, pal[(bits >> (6 - 2 * col)) & 3], 4);
                    }
                }
                p += 8;
            }
        }
    }
}

// Bits per pixel of a PSP texture format, and the GE minimum stride in pixels.
static bool PspFormat(uint8_t format, unsigned& bpp, unsigned& minStride)
{
    switch (format) {
    case 0x44: case 0xC4: bpp = 4; minStride = 32; return true;   // T4 (CLUT RGBA8888)
    case 0x48: case 0xC8: bpp = 8; minStride = 16; return true;   // T8 (CLUT RGBA8888)
    case 0x0F: case 0x10: bpp = 16; minStride = 8; return true;   // GE 5551
    case 0x18: bpp = 32; minStride = 4; return true;              // GE 8888
    default: return false;
    }
}

size_t PspPixelBytes(uint8_t format, uint32_t w, uint32_t h)
{
    unsigned bpp, minStride;
    if (!PspFormat(format, bpp, minStride))
        return 0;
    uint32_t stride = std::max<uint32_t>(w, minStride);
    uint32_t rows = (h + 7) & ~7u;
    return (size_t)stride * bpp / 8 * rows;
}

size_t PcTextureBytes(uint8_t format, uint8_t mips, uint32_t w, uint32_t h)
{
    if (format & 0x40) {
        // DXT: only the base level is read (the PC builds its own mips).
        return DxtSize(w, h, format == 0xC5);
    }
    size_t bpp = format == 0x18 ? 3 : 4;
    size_t total = 0;
    for (unsigned level = 0; level <= mips; level++) {
        total += bpp * w * h;
        if (w > 1) w >>= 1;
        if (h > 1) h >>= 1;
    }
    return total;
}

static bool Fail(std::string* e, const char* m)
{
    if (e)
        *e = m;
    return false;
}

static bool InData(const PackFile::Entry& e, uint64_t off, uint64_t n) { return off <= e.data.size() && n <= e.data.size() - off; }

bool DecodeTexture(const PackFile& pack, const PackFile::Entry& e, const TexDesc& d, Image& out, std::string* error)
{
    if (d.log2W > 12 || d.log2H > 12)
        return Fail(error, "bad texture size");
    uint32_t w = d.Width(), h = d.Height();
    out.w = w;
    out.h = h;
    out.rgba.assign((size_t)w * h * 4, 0);
    const uint8_t* base = e.data.data();
    switch (pack.platform) {
    case PackPlatform::PC:
    case PackPlatform::Xbox: {
        size_t need = PcTextureBytes(d.format, 0, w, h);
        if (!InData(e, d.b, need))
            return Fail(error, "texture data out of range");
        const uint8_t* p = base + d.b;
        if (d.format & 0x40) {
            if (d.format == 0xC5)
                DecodeDxt5(p, w, h, out.rgba.data());
            else
                DecodeDxt1(p, w, h, out.rgba.data());
        } else if (d.format == 0x18) {
            for (size_t i = 0; i < (size_t)w * h; i++) {
                std::memcpy(&out.rgba[i * 4], p + i * 3, 3);
                out.rgba[i * 4 + 3] = 255;
            }
        } else {
            std::memcpy(out.rgba.data(), p, out.rgba.size());
        }
        return true;
    }
    case PackPlatform::PSP: {
        unsigned bpp, minStride;
        if (!PspFormat(d.format, bpp, minStride))
            return Fail(error, "unsupported PSP texture format");
        if (!InData(e, d.a, 8))
            return Fail(error, "texture record out of range");
        uint32_t clutOff = Rd32(base + d.a, pack.bigEndian), pixOff = Rd32(base + d.a + 4, pack.bigEndian);
        uint32_t stride = std::max<uint32_t>(w, minStride);
        uint32_t rowBytes = stride * bpp / 8, rows = (h + 7) & ~7u;
        size_t size = (size_t)rowBytes * rows;
        if (!InData(e, pixOff, size))
            return Fail(error, "texture pixels out of range");
        Bytes lin(size);
        PspUnswizzle(base + pixOff, rowBytes, rows, lin.data());
        if (bpp <= 8) {
            unsigned entries = 1u << bpp;
            if (!InData(e, clutOff, entries * 4))
                return Fail(error, "texture CLUT out of range");
            const uint8_t* clut = base + clutOff;
            for (uint32_t y = 0; y < h; y++) {
                const uint8_t* row = lin.data() + (size_t)y * rowBytes;
                for (uint32_t x = 0; x < w; x++) {
                    unsigned v = bpp == 8 ? row[x] : (x & 1 ? row[x >> 1] >> 4 : row[x >> 1] & 15);
                    std::memcpy(&out.rgba[((size_t)y * w + x) * 4], clut + v * 4, 4);
                }
            }
        } else if (bpp == 16) {
            for (uint32_t y = 0; y < h; y++)
                for (uint32_t x = 0; x < w; x++) {
                    uint16_t c = Le16(lin.data() + (size_t)y * rowBytes + x * 2);
                    uint8_t* o = &out.rgba[((size_t)y * w + x) * 4];
                    unsigned r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
                    o[0] = (uint8_t)(r << 3 | r >> 2);
                    o[1] = (uint8_t)(g << 3 | g >> 2);
                    o[2] = (uint8_t)(b << 3 | b >> 2);
                    o[3] = (c & 0x8000) ? 255 : 0;
                }
        } else {
            for (uint32_t y = 0; y < h; y++)
                std::memcpy(&out.rgba[(size_t)y * w * 4], lin.data() + (size_t)y * rowBytes, (size_t)w * 4);
        }
        return true;
    }
    case PackPlatform::GameCube: {
        size_t plane = (size_t)((w + 7) & ~7u) * ((h + 7) & ~7u) / 2;
        if (d.format != 0x41 && d.format != 0xC1)
            return Fail(error, "unsupported GameCube texture format");
        if (!InData(e, d.b, plane))
            return Fail(error, "texture data out of range");
        DecodeGcCmpr(base + d.b, w, h, out.rgba.data());
        if (d.format == 0xC1 && d.a) {
            if (!InData(e, d.a, plane))
                return Fail(error, "alpha plane out of range");
            Bytes alpha((size_t)w * h * 4);
            DecodeGcCmpr(base + d.a, w, h, alpha.data());
            for (size_t i = 0; i < (size_t)w * h; i++)
                out.rgba[i * 4 + 3] = alpha[i * 4 + 1];
        }
        return true;
    }
    default:
        return Fail(error, "texture decoding not supported for this platform's packs");
    }
}

Bytes EncodePcRgba(const Image& img) { return img.rgba; }

Image Downscale(const Image& img, uint32_t w, uint32_t h)
{
    Image out;
    out.w = w;
    out.h = h;
    out.rgba.assign((size_t)w * h * 4, 0);
    if (!w || !h || !img.w || !img.h)
        return out;
    uint32_t fx = std::max<uint32_t>(1, img.w / w), fy = std::max<uint32_t>(1, img.h / h);
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++) {
            uint32_t sum[4] = { 0, 0, 0, 0 };
            for (uint32_t j = 0; j < fy; j++)
                for (uint32_t i = 0; i < fx; i++) {
                    uint32_t sx = std::min(img.w - 1, x * img.w / w + i), sy = std::min(img.h - 1, y * img.h / h + j);
                    const uint8_t* s = &img.rgba[((size_t)sy * img.w + sx) * 4];
                    for (int k = 0; k < 4; k++)
                        sum[k] += s[k];
                }
            for (int k = 0; k < 4; k++)
                out.rgba[((size_t)y * w + x) * 4 + k] = (uint8_t)(sum[k] / (fx * fy));
        }
    return out;
}

double MeanAbsDiff(const Image& a, const Image& b)
{
    if (a.w != b.w || a.h != b.h || a.rgba.size() != b.rgba.size() || a.rgba.empty())
        return 255.0;
    double total = 0;
    size_t n = (size_t)a.w * a.h;
    for (size_t i = 0; i < n; i++) {
        const uint8_t* p = &a.rgba[i * 4];
        const uint8_t* q = &b.rgba[i * 4];
        // Colour only matters where at least one of them is visible.
        double wgt = std::max(p[3], q[3]) / 255.0;
        double c = (std::abs(p[0] - q[0]) + std::abs(p[1] - q[1]) + std::abs(p[2] - q[2])) / 3.0;
        total += c * wgt + std::abs(p[3] - q[3]) * 0.25;
    }
    return total / (double)n;
}

static uint32_t Adler32(const uint8_t* p, size_t n)
{
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

Bytes EncodePng(const Image& img)
{
    Bytes raw;
    raw.reserve((size_t)(img.w * 4 + 1) * img.h);
    for (uint32_t y = 0; y < img.h; y++) {
        raw.push_back(0);
        raw.insert(raw.end(), img.rgba.begin() + (long)((size_t)y * img.w * 4), img.rgba.begin() + (long)((size_t)(y + 1) * img.w * 4));
    }
    Bytes z{ 0x78, 0x01 };
    for (size_t p = 0; p < raw.size() || p == 0; p += 65535) {
        size_t n = std::min<size_t>(65535, raw.size() - p);
        bool last = p + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back((uint8_t)n);
        z.push_back((uint8_t)(n >> 8));
        z.push_back((uint8_t)~n);
        z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), raw.begin() + (long)p, raw.begin() + (long)(p + n));
        if (last)
            break;
    }
    uint32_t ad = Adler32(raw.data(), raw.size());
    uint8_t adb[4];
    PutBe32(adb, ad);
    z.insert(z.end(), adb, adb + 4);
    Bytes png = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    auto chunk = [&](const char* type, const Bytes& data) {
        uint8_t len[4];
        PutBe32(len, (uint32_t)data.size());
        png.insert(png.end(), len, len + 4);
        size_t start = png.size();
        png.insert(png.end(), type, type + 4);
        png.insert(png.end(), data.begin(), data.end());
        uint8_t crc[4];
        PutBe32(crc, Crc32(png.data() + start, png.size() - start));
        png.insert(png.end(), crc, crc + 4);
    };
    Bytes ihdr(13);
    PutBe32(ihdr.data(), img.w);
    PutBe32(ihdr.data() + 4, img.h);
    ihdr[8] = 8;
    ihdr[9] = 6;
    chunk("IHDR", ihdr);
    chunk("IDAT", z);
    chunk("IEND", Bytes());
    return png;
}

static uint8_t Paeth(int a, int b, int c)
{
    int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    return (uint8_t)(pa <= pb && pa <= pc ? a : (pb <= pc ? b : c));
}

bool DecodePng(const uint8_t* data, size_t size, Image* out)
{
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    if (!data || size < 8 + 25 || std::memcmp(data, sig, 8) != 0)
        return false;
    uint32_t w = 0, h = 0;
    int type = -1;
    Bytes idat;
    bool end = false;
    for (size_t p = 8; p + 12 <= size && !end;) {
        uint32_t len = Be32(data + p);
        if (len > size - p - 12)
            return false;
        const uint8_t* t = data + p + 4;
        const uint8_t* d = t + 4;
        if (Crc32(t, (size_t)len + 4) != Be32(d + len))
            return false;
        if (std::memcmp(t, "IHDR", 4) == 0) {
            if (len != 13)
                return false;
            w = Be32(d);
            h = Be32(d + 4);
            type = d[9];
            if (d[8] != 8 || d[10] != 0 || d[11] != 0 || d[12] != 0)
                return false;   // 8-bit, deflate, adaptive filtering, no interlace only
            if (type != 0 && type != 2 && type != 4 && type != 6)
                return false;
        } else if (std::memcmp(t, "IDAT", 4) == 0) {
            idat.insert(idat.end(), d, d + len);
        } else if (std::memcmp(t, "IEND", 4) == 0) {
            end = true;
        }
        p += (size_t)len + 12;
    }
    if (!end || type < 0 || w == 0 || h == 0 || w > 16384 || h > 16384)
        return false;
    const int channels = type == 0 ? 1 : type == 2 ? 3 : type == 4 ? 2 : 4;
    const size_t stride = (size_t)w * (size_t)channels;
    Bytes raw;
    if (!InflateZlib(idat.data(), idat.size(), raw, (stride + 1) * h) || raw.size() != (stride + 1) * h)
        return false;
    Bytes cur(stride), prev(stride, 0);
    out->w = w;
    out->h = h;
    out->rgba.assign((size_t)w * h * 4, 0);
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t* row = raw.data() + (size_t)y * (stride + 1);
        int filter = row[0];
        for (size_t i = 0; i < stride; i++) {
            int a = i >= (size_t)channels ? cur[i - (size_t)channels] : 0;
            int b = prev[i];
            int c = i >= (size_t)channels ? prev[i - (size_t)channels] : 0;
            int x = row[1 + i];
            switch (filter) {
            case 0: break;
            case 1: x += a; break;
            case 2: x += b; break;
            case 3: x += (a + b) / 2; break;
            case 4: x += Paeth(a, b, c); break;
            default: return false;
            }
            cur[i] = (uint8_t)x;
        }
        uint8_t* o = out->rgba.data() + (size_t)y * w * 4;
        for (uint32_t i = 0; i < w; i++) {
            const uint8_t* s = cur.data() + (size_t)i * (size_t)channels;
            switch (channels) {
            case 1: o[0] = o[1] = o[2] = s[0]; o[3] = 255; break;
            case 2: o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; break;
            case 3: o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = 255; break;
            default: o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = s[3]; break;
            }
            o += 4;
        }
        std::swap(cur, prev);
    }
    return true;
}

} } }
