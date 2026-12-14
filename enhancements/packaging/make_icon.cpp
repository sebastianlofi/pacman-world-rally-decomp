// Draws the program's icon and writes it as PNG files and a Windows .ico: "PM" over "WR" in our bubble
// font (setup/BubbleFont.h, drawn to match the game's menu lettering: gold fill, dark outline) on a
// royal-blue rounded square with a faded star, like the game's menus. No game art. Used by
// packaging/Packaging.cmake at build time:
//   pmr_make_icon <out-dir>   -> icon_16.png ... icon_1024.png, PMR.ico, and an iconset folder
//                                (PMR.iconset/icon_16x16.png ...) for macOS iconutil
#include "setup/BubbleFont.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

uint32_t Crc(const uint8_t* p, size_t n, uint32_t c = 0)
{
    c = ~c;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}

void Be32(std::vector<uint8_t>& v, uint32_t x)
{
    v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16)); v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x);
}

void Chunk(std::vector<uint8_t>& png, const char* type, const std::vector<uint8_t>& data)
{
    Be32(png, (uint32_t)data.size());
    size_t start = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), data.begin(), data.end());
    Be32(png, Crc(&png[start], png.size() - start));
}

// Deflate with the fixed Huffman code; the only matches are "repeat the previous pixel"
// (distance 4), which is all a flat-colour icon needs.
struct BitWriter
{
    std::vector<uint8_t>& out;
    uint32_t acc = 0;
    int n = 0;
    void Put(uint32_t bits, int count)   // LSB first
    {
        acc |= bits << n;
        n += count;
        while (n >= 8) { out.push_back((uint8_t)acc); acc >>= 8; n -= 8; }
    }
    void Code(uint32_t code, int len)    // Huffman codes go MSB first
    {
        uint32_t r = 0;
        for (int i = 0; i < len; i++)
            r |= ((code >> i) & 1) << (len - 1 - i);
        Put(r, len);
    }
    void Flush() { if (n) out.push_back((uint8_t)acc); acc = 0; n = 0; }
};

void Sym(BitWriter& bw, int v)
{
    if (v < 144) bw.Code(0x30 + v, 8);
    else if (v < 256) bw.Code(0x190 + (v - 144), 9);
    else if (v < 280) bw.Code(v - 256, 7);
    else bw.Code(0xC0 + (v - 280), 8);
}

void Length(BitWriter& bw, int len)
{
    static const int base[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const int extra[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    int i = 28;
    while (base[i] > len)
        i--;
    Sym(bw, 257 + i);
    if (extra[i])
        bw.Put((uint32_t)(len - base[i]), extra[i]);
    bw.Code(3, 5);   // distance 4
}

std::vector<uint8_t> Png(const std::vector<uint8_t>& rgba, int w, int h)
{
    std::vector<uint8_t> raw;
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        raw.insert(raw.end(), rgba.begin() + (size_t)y * w * 4, rgba.begin() + (size_t)(y + 1) * w * 4);
    }
    std::vector<uint8_t> z = { 0x78, 0x01 };
    BitWriter bw{ z };
    bw.Put(1, 1);   // final block
    bw.Put(1, 2);   // fixed Huffman
    size_t i = 0;
    while (i < raw.size()) {
        size_t run = 0;
        if (i >= 4)
            while (i + run < raw.size() && run < 258 && raw[i + run] == raw[i + run - 4])
                run++;
        if (run >= 3) {
            Length(bw, (int)run);
            i += run;
        } else {
            Sym(bw, raw[i]);
            i++;
        }
    }
    Sym(bw, 256);
    bw.Flush();
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    Be32(z, (b << 16) | a);
    std::vector<uint8_t> png = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    std::vector<uint8_t> ihdr;
    Be32(ihdr, (uint32_t)w); Be32(ihdr, (uint32_t)h);
    ihdr.push_back(8); ihdr.push_back(6); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    Chunk(png, "IHDR", ihdr);
    Chunk(png, "IDAT", z);
    Chunk(png, "IEND", {});
    return png;
}

float Clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

const int kMaster = 1024;

// Inside a five-pointed star (centre, outer radius, rotation)?
bool InStar(float x, float y, float cx, float cy, float r, float rot)
{
    float a = std::atan2(y - cy, x - cx) - rot + 3.14159265f / 2.0f, d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
    float seg = 2.0f * 3.14159265f / 5.0f;
    float t = std::fmod(std::fmod(a, seg) + seg, seg) / seg;          // 0..1 across one point
    float edge = r * (0.45f + 0.55f * std::fabs(1.0f - 2.0f * t));     // linear between the tips and the notches
    return d < edge;
}

// The icon at kMaster x kMaster, RGBA float.
std::vector<float> DrawMaster()
{
    using namespace pmr::enh::bubble;
    const int s = kMaster;
    std::vector<float> img((size_t)s * s * 4, 0.0f);
    // Background: rounded square (margin 6 %, corner radius 22 %), royal blue, lighter in the middle, a faded star.
    const int ss = 2;
    for (int y = 0; y < s; y++)
        for (int x = 0; x < s; x++) {
            float acc[4] = { 0, 0, 0, 0 };
            for (int sy = 0; sy < ss; sy++)
                for (int sx = 0; sx < ss; sx++) {
                    float u = (x + (sx + 0.5f) / ss) / s, v = (y + (sy + 0.5f) / ss) / s;
                    float m = 0.06f, r = 0.22f;
                    float qx = std::fabs(u - 0.5f) - (0.5f - m - r), qy = std::fabs(v - 0.5f) - (0.5f - m - r);
                    float d = std::sqrt(std::fmax(qx, 0.f) * std::fmax(qx, 0.f) + std::fmax(qy, 0.f) * std::fmax(qy, 0.f)) - r;
                    if (d > 0)
                        continue;
                    float c = std::sqrt((u - 0.5f) * (u - 0.5f) + (v - 0.45f) * (v - 0.45f)) / 0.62f;
                    float col[3] = { (40 + (10 - 40) * c) / 255.0f, (78 + (22 - 78) * c) / 255.0f, (255 + (150 - 255) * c) / 255.0f };
                    if (InStar(u, v, 0.5f, 0.52f, 0.47f, 0.18f)) {
                        col[0] += (120 / 255.0f - col[0]) * 0.22f; col[1] += (160 / 255.0f - col[1]) * 0.22f; col[2] += (1.0f - col[2]) * 0.22f;
                    }
                    if (d > -0.012f) {   // a light rim, like the menus' boxes
                        col[0] = 150 / 255.0f; col[1] = 200 / 255.0f; col[2] = 1.0f;
                    }
                    acc[0] += col[0]; acc[1] += col[1]; acc[2] += col[2]; acc[3] += 1.0f;
                }
            float* p = &img[((size_t)y * s + x) * 4];
            float a = acc[3] / (ss * ss);
            for (int k = 0; k < 3; k++)
                p[k] = a ? acc[k] / acc[3] : 0;
            p[3] = a;
        }
    // Lettering: "PM" over "WR", centred, the wider line 76 % of the icon wide.
    const char* lines[2] = { "PM", "WR" };
    float wmax = std::fmax(Width(lines[0]), Width(lines[1]));
    float scale = s * 0.76f / wmax;                         // pixels per unit
    float lineH = 24.0f * scale;                            // the letters' height (y 4 .. 30 units, lines overlap a little)
    float top = s * 0.5f - lineH - 2.0f * scale;
    std::vector<float> outer((size_t)s * s, 0.0f), fill((size_t)s * s, 0.0f), shadow((size_t)s * s, 0.0f);
    for (int l = 0; l < 2; l++) {
        float x = s * 0.5f - Width(lines[l]) * scale * 0.5f, y = top + l * lineH - 4.0f * scale;
        for (const char* c = lines[l]; *c; c++) {
            Raster(*c, Layer::Outer, scale, x, y, s, s, outer);
            Raster(*c, Layer::Fill, scale, x, y, s, s, fill);
            Raster(*c, Layer::Outer, scale, x + 0.6f * scale, y + 1.0f * scale, s, s, shadow);
            x += Advance(*c) * scale;
        }
    }
    const float edge[3] = { 56 / 255.0f, 26 / 255.0f, 4 / 255.0f };
    for (int y = 0; y < s; y++) {
        // The fill's gradient runs over each line's letters: gold at the top, orange at the bottom.
        int l = y < top + lineH + 2.0f * scale ? 0 : 1;
        float t = Clamp01((y - (top + l * lineH)) / lineH);
        const float fc[3] = { 1.0f, (226 + (132 - 226) * t) / 255.0f, (84 + (16 - 84) * t) / 255.0f };
        for (int x = 0; x < s; x++) {
            size_t k = (size_t)y * s + x;
            float* p = &img[k * 4];
            if (p[3] <= 0)
                continue;
            float sh = shadow[k] * 0.45f;
            for (int c = 0; c < 3; c++) {
                p[c] *= 1.0f - sh;
                p[c] += (edge[c] - p[c]) * outer[k];
                p[c] += (fc[c] - p[c]) * fill[k];
            }
        }
    }
    return img;
}

// Box-filtered down from the master to s x s, 8-bit RGBA (colour premultiplied while averaging).
std::vector<uint8_t> Draw(const std::vector<float>& master, int s)
{
    std::vector<uint8_t> img((size_t)s * s * 4);
    const float f = (float)kMaster / s;
    for (int y = 0; y < s; y++)
        for (int x = 0; x < s; x++) {
            float acc[4] = { 0, 0, 0, 0 };
            int y0 = (int)(y * f), y1 = std::max(y0 + 1, (int)((y + 1) * f)), x0 = (int)(x * f), x1 = std::max(x0 + 1, (int)((x + 1) * f));
            for (int yy = y0; yy < y1; yy++)
                for (int xx = x0; xx < x1; xx++) {
                    const float* p = &master[((size_t)yy * kMaster + xx) * 4];
                    acc[0] += p[0] * p[3]; acc[1] += p[1] * p[3]; acc[2] += p[2] * p[3]; acc[3] += p[3];
                }
            float n = (float)((y1 - y0) * (x1 - x0));
            uint8_t* q = &img[((size_t)y * s + x) * 4];
            for (int c = 0; c < 3; c++)
                q[c] = (uint8_t)(Clamp01(acc[3] > 0 ? acc[c] / acc[3] : 0) * 255 + 0.5f);
            q[3] = (uint8_t)(Clamp01(acc[3] / n) * 255 + 0.5f);
        }
    return img;
}

bool Write(const std::string& path, const std::vector<uint8_t>& data)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    return std::fclose(f) == 0 && ok;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::fprintf(stderr, "usage: pmr_make_icon <out-dir>\n");
        return 2;
    }
    std::string out = argv[1];
    const int sizes[] = { 16, 32, 48, 64, 128, 256, 512, 1024 };
    std::vector<std::vector<uint8_t>> pngs;
    const std::vector<float> master = DrawMaster();
    for (int s : sizes) {
        pngs.push_back(Png(Draw(master, s), s, s));
        if (!Write(out + "/icon_" + std::to_string(s) + ".png", pngs.back()))
            return 1;
    }
    // macOS iconset: icon_NxN.png and icon_NxN@2x.png.
    const struct { const char* name; int idx; } set[] = {
        { "icon_16x16.png", 0 }, { "icon_16x16@2x.png", 1 }, { "icon_32x32.png", 1 }, { "icon_32x32@2x.png", 3 },
        { "icon_128x128.png", 4 }, { "icon_128x128@2x.png", 5 }, { "icon_256x256.png", 5 }, { "icon_256x256@2x.png", 6 },
        { "icon_512x512.png", 6 }, { "icon_512x512@2x.png", 7 },
    };
    for (const auto& e : set)
        if (!Write(out + "/PMR.iconset/" + e.name, pngs[(size_t)e.idx]))
            return 1;
    // Windows .ico with PNG images (16, 32, 48, 256).
    const int icoIdx[] = { 0, 1, 2, 5 };
    std::vector<uint8_t> ico = { 0, 0, 1, 0, 4, 0 };
    uint32_t offset = 6 + 16 * 4;
    for (int i : icoIdx) {
        int s = sizes[i];
        const std::vector<uint8_t>& p = pngs[(size_t)i];
        uint8_t e[16] = { (uint8_t)(s >= 256 ? 0 : s), (uint8_t)(s >= 256 ? 0 : s), 0, 0, 1, 0, 32, 0 };
        e[8] = (uint8_t)p.size(); e[9] = (uint8_t)(p.size() >> 8); e[10] = (uint8_t)(p.size() >> 16); e[11] = (uint8_t)(p.size() >> 24);
        e[12] = (uint8_t)offset; e[13] = (uint8_t)(offset >> 8); e[14] = (uint8_t)(offset >> 16); e[15] = (uint8_t)(offset >> 24);
        ico.insert(ico.end(), e, e + 16);
        offset += (uint32_t)p.size();
    }
    for (int i : icoIdx)
        ico.insert(ico.end(), pngs[(size_t)i].begin(), pngs[(size_t)i].end());
    return Write(out + "/PMR.ico", ico) ? 0 : 1;
}
