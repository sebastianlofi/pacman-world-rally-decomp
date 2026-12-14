#include "input/GlyphGen.h"
#include "common/Ini.h"
#include "content/Pack.h"
#include "input/EngineInput.h"
#include "input/Glyphs.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <set>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace glyphgen {

using content::Bytes;
using content::PackFile;
using content::TexDesc;

const char* const kTexCross = "Menu_control_button_X_PS2-nm-nc.btf";
const char* const kTexSquare = "Menu_control_button_Sq_PS2-nm-nc.btf";
const char* const kTexR1 = "Menu_control_button_R1_PS2-nm.btf";
const char* const kTexFont = "font_32x32_Paccb_PC-nm-nc.btf";
const char* const kTexPspCross = "Menu_control_button_X_PSP-nm.btf";
const char* const kTexPspCircle = "Menu_control_button_Cir_PSP-nm.btf";
const char* const kTexPspTriangle = "Menu_control_button_tri_PSP-nm.btf";

const char* const kFontCharset = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?;:+-*/=%\"'()@#$^{}";

bool Sources::HasPc() const
{
    return cross.w && square.w && r1.w && font.w;
}

bool Sources::HasPsp() const
{
    return pspCross.w && pspCircle.w && pspTriangle.w;
}

namespace {

// ---- pixels -----------------------------------------------------------------------------------

Image Blank(uint32_t w, uint32_t h)
{
    Image im;
    im.w = w;
    im.h = h;
    im.rgba.assign((size_t)w * h * 4, 0);
    return im;
}

inline uint8_t* Px(Image& im, int x, int y)
{
    return &im.rgba[((size_t)y * im.w + (size_t)x) * 4];
}

inline const uint8_t* Px(const Image& im, int x, int y)
{
    return &im.rgba[((size_t)y * im.w + (size_t)x) * 4];
}

inline float Lum(const uint8_t* p)
{
    return 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
}

inline float Sat(const uint8_t* p)
{
    return (float)(std::max(p[0], std::max(p[1], p[2])) - std::min(p[0], std::min(p[1], p[2])));
}

inline float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

inline uint8_t ToByte(float v)
{
    return (uint8_t)(v < 0.0f ? 0 : (v > 255.0f ? 255 : (int)(v + 0.5f)));
}

// Straight-alpha "over" of a colour with coverage `cov`.
void Blend(Image& dst, int x, int y, Rgb c, float cov)
{
    if (cov <= 0.0f || x < 0 || y < 0 || x >= (int)dst.w || y >= (int)dst.h)
        return;
    cov = Clamp01(cov);
    uint8_t* p = Px(dst, x, y);
    float da = p[3] / 255.0f;
    float oa = cov + da * (1.0f - cov);
    if (oa <= 0.0f)
        return;
    const float src[3] = { (float)c.r, (float)c.g, (float)c.b };
    for (int k = 0; k < 3; k++)
        p[k] = ToByte((src[k] * cov + p[k] * da * (1.0f - cov)) / oa);
    p[3] = ToByte(oa * 255.0f);
}

Rgb Scale(Rgb c, float f)
{
    return Rgb(ToByte(c.r * f), ToByte(c.g * f), ToByte(c.b * f));
}

Rgb Mix(Rgb a, Rgb b, float t)
{
    return Rgb(ToByte(a.r + (b.r - a.r) * t), ToByte(a.g + (b.g - a.g) * t), ToByte(a.b + (b.b - a.b) * t));
}

// ---- coverage masks -----------------------------------------------------------------------------

struct Mask
{
    int w = 0, h = 0;
    std::vector<float> v;
    Mask() {}
    Mask(int w_, int h_) : w(w_), h(h_), v((size_t)w_ * h_, 0.0f) {}
    float At(int x, int y) const { return (x < 0 || y < 0 || x >= w || y >= h) ? 0.0f : v[(size_t)y * w + x]; }
    float& operator()(int x, int y) { return v[(size_t)y * w + x]; }
};

template <class F>
Mask Raster(int w, int h, F inside, int ss = 4)
{
    Mask m(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int n = 0;
            for (int j = 0; j < ss; j++)
                for (int i = 0; i < ss; i++)
                    if (inside(x + (i + 0.5f) / ss, y + (j + 0.5f) / ss))
                        n++;
            m(x, y) = (float)n / (float)(ss * ss);
        }
    return m;
}

Mask Dilate(const Mask& m, float r)
{
    Mask o(m.w, m.h);
    int R = (int)std::ceil(r);
    for (int y = 0; y < m.h; y++)
        for (int x = 0; x < m.w; x++) {
            float best = 0.0f;
            for (int dy = -R; dy <= R; dy++)
                for (int dx = -R; dx <= R; dx++) {
                    float d = std::sqrt((float)(dx * dx + dy * dy));
                    float wgt = Clamp01(r + 0.5f - d);
                    if (wgt > 0.0f)
                        best = std::max(best, m.At(x + dx, y + dy) * wgt);
                }
            o(x, y) = best;
        }
    return o;
}

// Fill in `fillC`, outlined by `edge` pixels of `edgeC`.
void Paint(Image& dst, const Mask& fill, Rgb fillC, Rgb edgeC, float edge)
{
    if (edge > 0.0f) {
        Mask out = Dilate(fill, edge);
        for (int y = 0; y < out.h; y++)
            for (int x = 0; x < out.w; x++)
                Blend(dst, x, y, edgeC, out(x, y));
    }
    for (int y = 0; y < fill.h; y++)
        for (int x = 0; x < fill.w; x++)
            Blend(dst, x, y, fillC, fill.At(x, y));
}

// ---- geometry -------------------------------------------------------------------------------------

float SegDist(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float l = vx * vx + vy * vy;
    float t = l > 0.0f ? Clamp01((wx * vx + wy * vy) / l) : 0.0f;
    float dx = wx - t * vx, dy = wy - t * vy;
    return std::sqrt(dx * dx + dy * dy);
}

// An arrow pointing in `dir` (0 up, 1 right, 2 down, 3 left), centred at (cx, cy), length `len`.
Mask ArrowMask(int w, int h, float cx, float cy, float len, int dir, bool shaft)
{
    return Raster(w, h, [=](float x, float y) {
        // Rotate into "pointing up" space.
        float dx = x - cx, dy = y - cy, ux, uy;
        switch (dir) {
        case 1: ux = -dy; uy = -dx; break;
        case 2: ux = -dx; uy = -dy; break;
        case 3: ux = dy; uy = dx; break;
        default: ux = dx; uy = dy; break;
        }
        float head = shaft ? len * 0.55f : len;
        float top = -len * 0.5f, headBase = top + head;
        float half = len * 0.42f;
        if (uy >= top && uy <= headBase) {
            float t = (uy - top) / head;
            if (std::fabs(ux) <= half * t)
                return true;
        }
        return shaft && uy >= headBase - 0.5f && uy <= len * 0.5f && std::fabs(ux) <= len * 0.14f;
    });
}

// ---- shape extraction -------------------------------------------------------------------------

std::vector<int> DistanceInside(const Image& im, std::vector<uint8_t>* insideOut)
{
    int W = (int)im.w, H = (int)im.h;
    std::vector<uint8_t> inside((size_t)W * H, 0);
    for (int i = 0; i < W * H; i++)
        inside[(size_t)i] = im.rgba[(size_t)i * 4 + 3] >= 128;
    std::vector<int> dist((size_t)W * H, 0);
    std::vector<int> q;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            if (!inside[(size_t)y * W + x])
                continue;
            bool edge = x == 0 || y == 0 || x == W - 1 || y == H - 1 || !inside[(size_t)y * W + x - 1] ||
                        !inside[(size_t)y * W + x + 1] || !inside[(size_t)(y - 1) * W + x] || !inside[(size_t)(y + 1) * W + x];
            if (edge) {
                dist[(size_t)y * W + x] = 1;
                q.push_back(y * W + x);
            }
        }
    for (size_t h = 0; h < q.size(); h++) {
        int i = q[h], x = i % W, y = i / W;
        const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
        for (int k = 0; k < 4; k++) {
            if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H)
                continue;
            int j = ny[k] * W + nx[k];
            if (inside[(size_t)j] && !dist[(size_t)j]) {
                dist[(size_t)j] = dist[(size_t)i] + 1;
                q.push_back(j);
            }
        }
    }
    if (insideOut)
        *insideOut = inside;
    return dist;
}

uint8_t Median(std::vector<uint8_t>& v)
{
    if (v.empty())
        return 0;
    std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
    return v[v.size() / 2];
}

} // namespace

ButtonShape ExtractShape(const Image& in, int protect)
{
    ButtonShape s;
    s.body = in;
    int W = (int)in.w, H = (int)in.h;
    s.symbol.assign((size_t)W * H, 0.0f);
    if (!W || !H)
        return s;
    std::vector<uint8_t> inside;
    std::vector<int> dist = DistanceInside(in, &inside);
    s.rim = protect > 0 ? protect : std::max(1, (int)std::lround(std::min(W, H) / 16.0));
    auto interior = [&](int x, int y) { return dist[(size_t)y * W + x] > s.rim; };

    // The body's shading as a smooth surface (a low-order polynomial in x and y per channel, fitted
    // with iteratively reweighted least squares so the symbol's pixels drop out as outliers), and
    // the symbol: pixels much brighter / darker / more colourful than the surface.
    std::vector<int> px;
    for (int i = 0; i < W * H; i++)
        if (dist[(size_t)i] > s.rim)
            px.push_back(i);
    const int kTerms = 9;
    auto basis = [&](int i, float* f) {
        float x = 2.0f * (i % W) / std::max(1, W - 1) - 1.0f, y = 2.0f * (i / W) / std::max(1, H - 1) - 1.0f;
        f[0] = 1; f[1] = x; f[2] = y; f[3] = x * x; f[4] = x * y; f[5] = y * y; f[6] = y * y * y; f[7] = x * x * y; f[8] = x * y * y;
    };
    std::vector<float> fit((size_t)W * H * 3, 0.0f);
    std::vector<float> wgt(px.size(), 1.0f);
    std::vector<float> strength((size_t)W * H, 0.0f);
    {
        // Start from a constant: the median colour of the inside (the body is the larger part).
        std::vector<uint8_t> c[3];
        for (int i : px)
            for (int k = 0; k < 3; k++)
                c[k].push_back(in.rgba[(size_t)i * 4 + (size_t)k]);
        float med[3] = { (float)Median(c[0]), (float)Median(c[1]), (float)Median(c[2]) };
        for (int i = 0; i < W * H; i++)
            for (int k = 0; k < 3; k++)
                fit[(size_t)i * 3 + (size_t)k] = med[k];
    }
    auto residual = [&](int i) {
        const uint8_t* p = &in.rgba[(size_t)i * 4];
        const float* f = &fit[(size_t)i * 3];
        uint8_t m[3] = { ToByte(f[0]), ToByte(f[1]), ToByte(f[2]) };
        return std::max(std::fabs(Lum(p) - Lum(m)), Sat(p) - Sat(m));
    };
    for (int it = 0; it < 12 && px.size() > (size_t)kTerms * 2; it++) {
        std::vector<float> r(px.size());
        for (size_t j = 0; j < px.size(); j++)
            r[j] = residual(px[j]);
        std::vector<float> sorted = r;
        std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
        float scale = std::max(6.0f, 1.4826f * sorted[sorted.size() / 2]);
        for (size_t j = 0; j < px.size(); j++) {
            float u = r[j] / (3.0f * scale);
            wgt[j] = u < 1.0f ? (1.0f - u * u) * (1.0f - u * u) : 0.0f;
        }
        double A[kTerms][kTerms + 3] = {};
        for (size_t j = 0; j < px.size(); j++) {
            if (wgt[j] <= 0.0f)
                continue;
            float f[kTerms];
            basis(px[j], f);
            const uint8_t* p = &in.rgba[(size_t)px[j] * 4];
            for (int a = 0; a < kTerms; a++) {
                for (int b2 = 0; b2 < kTerms; b2++)
                    A[a][b2] += (double)wgt[j] * f[a] * f[b2];
                for (int k = 0; k < 3; k++)
                    A[a][kTerms + k] += (double)wgt[j] * f[a] * p[k];
            }
        }
        for (int a = 0; a < kTerms; a++)
            A[a][a] += 1e-3;   // keeps it solvable for tiny or degenerate shapes
        for (int col = 0; col < kTerms; col++) {   // Gauss-Jordan with partial pivoting
            int piv = col;
            for (int r2 = col + 1; r2 < kTerms; r2++)
                if (std::fabs(A[r2][col]) > std::fabs(A[piv][col]))
                    piv = r2;
            for (int k = 0; k < kTerms + 3; k++)
                std::swap(A[col][k], A[piv][k]);
            double d = A[col][col];
            if (std::fabs(d) < 1e-12)
                continue;
            for (int k = 0; k < kTerms + 3; k++)
                A[col][k] /= d;
            for (int r2 = 0; r2 < kTerms; r2++)
                if (r2 != col && A[r2][col] != 0.0) {
                    double m = A[r2][col];
                    for (int k = 0; k < kTerms + 3; k++)
                        A[r2][k] -= m * A[col][k];
                }
        }
        for (int i = 0; i < W * H; i++) {
            float f[kTerms];
            basis(i, f);
            for (int k = 0; k < 3; k++) {
                double v = 0.0;
                for (int a = 0; a < kTerms; a++)
                    v += A[a][kTerms + k] * f[a];
                fit[(size_t)i * 3 + (size_t)k] = (float)std::min(255.0, std::max(0.0, v));
            }
        }
    }
    for (int i : px)
        strength[(size_t)i] = Clamp01((residual(i) - 30.0f) / 40.0f);
    auto model = [&](int i) {
        const float* f = &fit[(size_t)i * 3];
        return Rgb(ToByte(f[0]), ToByte(f[1]), ToByte(f[2]));
    };

    // Grow the symbol by a pixel (its anti-aliasing and dark outline), not into the outline band.
    std::vector<uint8_t> grown((size_t)W * H, 0);
    const int R = 1;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            if (dist[(size_t)y * W + x] < s.rim)
                continue;
            for (int dy = -R; dy <= R && !grown[(size_t)y * W + x]; dy++)
                for (int dx = -R; dx <= R; dx++) {
                    int xx = x + dx, yy = y + dy;
                    if (xx >= 0 && yy >= 0 && xx < W && yy < H && strength[(size_t)yy * W + xx] > 0.0f) {
                        grown[(size_t)y * W + x] = 1;
                        break;
                    }
                }
        }

    // Symbol colours: the symbol's light or colourful pixels (the game's symbols are light or
    // coloured lines with a dark outline), and its darkest pixels for the outline.
    std::vector<std::pair<float, int>> sym, all;
    std::vector<uint8_t> e[3];
    for (int i = 0; i < W * H; i++) {
        if (strength[(size_t)i] > 0.0f) {
            const uint8_t* p = &in.rgba[(size_t)i * 4];
            Rgb m = model(i);
            const uint8_t mm[3] = { m.r, m.g, m.b };
            all.push_back(std::make_pair(strength[(size_t)i], i));
            if (Lum(p) >= Lum(mm) - 10.0f || Sat(p) > 40.0f)
                sym.push_back(std::make_pair(strength[(size_t)i], i));
        }
        if (grown[(size_t)i]) {
            const uint8_t* p = &in.rgba[(size_t)i * 4];
            Rgb m = model(i);
            const uint8_t mm[3] = { m.r, m.g, m.b };
            if (Lum(p) < Lum(mm) - 8.0f)
                for (int k = 0; k < 3; k++)
                    e[k].push_back(p[k]);
        }
    }
    s.symbolPixels = (int)all.size();
    if (sym.size() * 4 < all.size())
        sym = all;
    std::sort(sym.begin(), sym.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
    if (!sym.empty()) {
        std::vector<uint8_t> c[3];
        for (size_t i = 0; i < (sym.size() + 1) / 2; i++)
            for (int k = 0; k < 3; k++)
                c[k].push_back(in.rgba[(size_t)sym[i].second * 4 + (size_t)k]);
        s.symbolColour = Rgb(Median(c[0]), Median(c[1]), Median(c[2]));
    } else {
        s.symbolColour = Rgb(240, 240, 240);
    }
    if (!e[0].empty())
        s.symbolEdge = Rgb(Median(e[0]), Median(e[1]), Median(e[2]));
    else
        s.symbolEdge = Scale(model((H / 2) * W + W / 2), 0.3f);
    {
        std::vector<uint8_t> c[3];
        for (int i = 0; i < W * H; i++)
            if (dist[(size_t)i] == 1)
                for (int k = 0; k < 3; k++)
                    c[k].push_back(in.rgba[(size_t)i * 4 + (size_t)k]);
        s.rimColour = Rgb(Median(c[0]), Median(c[1]), Median(c[2]));
    }
    // Stroke width of the symbol's main colour (its outline not counted): twice the area over the
    // perimeter.
    std::vector<uint8_t> main((size_t)W * H, 0);
    for (int i = 0; i < W * H; i++) {
        const uint8_t* p = &in.rgba[(size_t)i * 4];
        int d = std::abs(p[0] - s.symbolColour.r) + std::abs(p[1] - s.symbolColour.g) + std::abs(p[2] - s.symbolColour.b);
        main[(size_t)i] = grown[(size_t)i] && strength[(size_t)i] > 0.0f && d < 90;
    }
    int area = 0, perim = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            if (!main[(size_t)y * W + x])
                continue;
            area++;
            bool border = false;
            const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
            for (int k = 0; k < 4; k++)
                if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H || !main[(size_t)ny[k] * W + nx[k]])
                    border = true;
            perim += border;
        }
    s.stroke = perim ? std::min(std::max(2.0f * area / perim, 1.2f), std::min(W, H) / 6.0f) : std::min(W, H) / 14.0f;

    // Fill the symbol back in from the body around it: harmonic interpolation pulled towards the
    // fitted shading (so a bright bevel next to the symbol does not bleed across it).
    std::vector<float> col((size_t)W * H * 3);
    for (int i = 0; i < W * H; i++)
        for (int k = 0; k < 3; k++)
            col[(size_t)i * 3 + (size_t)k] = grown[(size_t)i] ? fit[(size_t)i * 3 + (size_t)k] : in.rgba[(size_t)i * 4 + (size_t)k];
    for (int it = 0; it < 300; it++)
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                if (!grown[(size_t)y * W + x])
                    continue;
                const float prior = 1.5f;
                const float* m = &fit[((size_t)y * W + x) * 3];
                float sum[3] = { m[0] * prior, m[1] * prior, m[2] * prior };
                float n = prior;
                const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                for (int k = 0; k < 4; k++) {
                    if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H || !inside[(size_t)ny[k] * W + nx[k]])
                        continue;
                    for (int c = 0; c < 3; c++)
                        sum[c] += col[((size_t)ny[k] * W + nx[k]) * 3 + (size_t)c];
                    n += 1.0f;
                }
                for (int c = 0; c < 3; c++)
                    col[((size_t)y * W + x) * 3 + (size_t)c] = sum[c] / n;
            }
    for (int i = 0; i < W * H; i++) {
        if (grown[(size_t)i])
            for (int k = 0; k < 3; k++)
                s.body.rgba[(size_t)i * 4 + (size_t)k] = ToByte(col[(size_t)i * 3 + (size_t)k]);
        s.symbol[(size_t)i] = grown[(size_t)i] ? std::max(strength[(size_t)i], 0.0f) : 0.0f;
    }

    // The inside of the outline band and its mean brightness.
    int x0 = W, y0 = H, x1 = -1, y1 = -1;
    double lum = 0.0;
    int n = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (interior(x, y)) {
                x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y);
                lum += Lum(Px(s.body, x, y));
                n++;
            }
    if (x1 >= x0) {
        s.inner.x = x0; s.inner.y = y0; s.inner.w = x1 - x0 + 1; s.inner.h = y1 - y0 + 1;
    } else {
        s.inner.w = W; s.inner.h = H;
    }
    s.bodyLum = n ? (float)(lum / n) : 128.0f;
    return s;
}

Image TintBody(const ButtonShape& s, Rgb target)
{
    Image o = s.body;
    float base = std::max(s.bodyLum, 1.0f);
    for (size_t i = 0; i < (size_t)o.w * o.h; i++) {
        uint8_t* p = &o.rgba[i * 4];
        if (!p[3])
            continue;
        float t = Lum(p) / base;
        Rgb c = t <= 1.0f ? Scale(target, t) : Mix(target, Rgb(255, 255, 255), Clamp01((t - 1.0f) / 1.5f) * 0.9f);
        p[0] = c.r; p[1] = c.g; p[2] = c.b;
    }
    return o;
}

Image StretchWidth(const Image& img, uint32_t w)
{
    if (w <= img.w || !img.w)
        return img;
    Image o = Blank(w, img.h);
    uint32_t cut = img.w / 2, extra = w - img.w;
    for (uint32_t y = 0; y < img.h; y++)
        for (uint32_t x = 0; x < w; x++) {
            uint32_t sx = x < cut ? x : (x < cut + extra ? cut : x - extra);
            std::memcpy(Px(o, (int)x, (int)y), Px(img, (int)sx, (int)y), 4);
        }
    return o;
}

// ---- font ---------------------------------------------------------------------------------------

namespace {

// Outline shapes for characters the prompt font lacks (5 x 7, our own).
struct Fallback
{
    char c;
    const char* rows[7];
};
const Fallback kFallback[] = {
    { '[', { "###..", "#....", "#....", "#....", "#....", "#....", "###.." } },
    { ']', { "..###", "....#", "....#", "....#", "....#", "....#", "..###" } },
    { '\\', { "#....", "#....", ".#...", "..#..", "...#.", "....#", "....#" } },
    { '`', { "#....", ".#...", "..#..", ".....", ".....", ".....", "....." } },
    { '<', { "...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#." } },
    { '>', { ".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..." } },
    { '_', { ".....", ".....", ".....", ".....", ".....", ".....", "#####" } },
    { '&', { ".##..", "#..#.", "#.#..", ".#...", "#.#.#", "#..#.", ".##.#" } },
    { '~', { ".....", ".....", ".#..#", "#.##.", ".....", ".....", "....." } },
};

} // namespace

GameFont::GameFont(const Image& sheet) : m_sheet(sheet)
{
    if (sheet.w < 32 || sheet.h < 32)
        return;
    int cols = (int)sheet.w / 32;
    int n = (int)std::strlen(kFontCharset);
    // Cap band from the letters.
    int top = 32, bottom = -1;
    for (int i = 0; i < n; i++) {
        char c = kFontCharset[i];
        int cx = (i % cols) * 32, cy = (i / cols) * 32;
        if (cy + 32 > (int)sheet.h)
            break;
        Glyph& g = m_glyphs[(unsigned char)c];
        g.alpha.assign(32 * 32, 0.0f);
        g.x0 = 32;
        g.x1 = -1;
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++) {
                float a = Px(sheet, cx + x, cy + y)[3] / 255.0f;
                g.alpha[(size_t)y * 32 + x] = a;
                if (a > 0.25f) {
                    g.x0 = std::min(g.x0, x);
                    g.x1 = std::max(g.x1, x);
                    if (c >= 'A' && c <= 'Z') {
                        top = std::min(top, y);
                        bottom = std::max(bottom, y);
                    }
                }
            }
        // The letter body: the prompt font draws each character as a colour-gradient body inside a
        // light (yellow) line and a black outline; the light line also marks the counters (the hole
        // of an A), so the body is "neither black nor the light line".
        g.fill.assign(32 * 32, 0.0f);
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++) {
                const uint8_t* p = Px(sheet, cx + x, cy + y);
                float mx = (float)std::max(p[0], std::max(p[1], p[2]));
                float mn = (float)std::min(p[0], p[1]);
                float black = 1.0f - Clamp01(mx / 60.0f);
                float light = Clamp01((mn - p[2] - 40.0f) / 60.0f) * Clamp01(1.0f - (std::fabs((float)p[0] - p[1]) - 10.0f) / 40.0f) *
                              Clamp01((mn - 100.0f) / 60.0f);
                g.fill[(size_t)y * 32 + x] = g.alpha[(size_t)y * 32 + x] * (1.0f - black) * (1.0f - light);
            }
        g.valid = g.x1 >= g.x0;
    }
    if (bottom > top) {
        m_capTop = top;
        m_capBottom = bottom;
    }
    // Built-in outlines for the rest, in the same cap band.
    float rowH = (m_capBottom - m_capTop + 1) / 7.0f, colW = rowH * 0.8f;
    for (const Fallback& f : kFallback) {
        Glyph& g = m_glyphs[(unsigned char)f.c];
        Mask fill = Raster(32, 32, [&](float x, float y) {
            int r = (int)std::floor((y - m_capTop) / rowH), c = (int)std::floor((x - 4.0f) / colW);
            return r >= 0 && r < 7 && c >= 0 && c < 5 && f.rows[r][c] == '#';
        });
        Mask alpha = Dilate(fill, 2.0f);
        g.alpha = alpha.v;
        g.fill = fill.v;
        g.x0 = 2;
        g.x1 = std::min(31, (int)std::ceil(4.0f + 5 * colW + 2.0f));
        g.valid = true;
    }
    m_valid = m_glyphs[(unsigned char)'A'].valid;
}

const GameFont::Glyph* GameFont::Find(char c) const
{
    c = (char)std::toupper((unsigned char)c);
    if (c == '@' || c == '#' || c == '$' || c == '^' || c == '{' || c == '}' || (unsigned char)c >= 128)
        return nullptr;
    const Glyph& g = m_glyphs[(unsigned char)c];
    return g.valid ? &g : nullptr;
}

bool GameFont::Has(char c) const
{
    return c == ' ' || Find(c) != nullptr;
}

float GameFont::Measure(const std::string& text, float height) const
{
    float scale = height / (float)(m_capBottom - m_capTop + 1), w = 0.0f;
    int n = 0;
    for (char c : text) {
        const Glyph* g = Find(c);
        float adv = g ? (float)(g->x1 - g->x0 + 1) : (c == ' ' ? 9.0f : 0.0f);
        if (adv <= 0.0f)
            continue;
        if (n++)
            w += 1.0f * scale;   // the outlines touch, as in the game's own text
        w += adv * scale;
    }
    return w;
}

void GameFont::Draw(Image& dst, const std::string& text, float cx, float cy, float height, float maxW, Rgb fill, Rgb edge) const
{
    if (!m_valid || text.empty())
        return;
    float w = Measure(text, height);
    if (maxW > 0.0f && w > maxW) {
        height *= maxW / w;
        w = maxW;
    }
    float scale = height / (float)(m_capBottom - m_capTop + 1);
    float x = cx - w * 0.5f;
    float cellTop = cy - height * 0.5f - m_capTop * scale;   // cell row 0 in dst
    int n = 0;
    for (char c : text) {
        const Glyph* g = Find(c);
        if (!g) {
            if (c == ' ')
                x += 9.0f * scale + (n++ ? scale : 0.0f);
            continue;
        }
        if (n++)
            x += scale;
        float gw = (float)(g->x1 - g->x0 + 1) * scale;
        float left = x - g->x0 * scale;   // cell column 0 in dst
        int px0 = (int)std::floor(x) - 1, px1 = (int)std::ceil(x + gw) + 1;
        int py0 = (int)std::floor(cellTop), py1 = (int)std::ceil(cellTop + 32 * scale);
        const int ss = 4;
        for (int py = py0; py <= py1; py++)
            for (int px = px0; px <= px1; px++) {
                float a = 0.0f, f = 0.0f;
                for (int j = 0; j < ss; j++)
                    for (int i = 0; i < ss; i++) {
                        float sx = (px + (i + 0.5f) / ss - left) / scale - 0.5f;
                        float sy = (py + (j + 0.5f) / ss - cellTop) / scale - 0.5f;
                        int ix = (int)std::floor(sx), iy = (int)std::floor(sy);
                        float fx = sx - ix, fy = sy - iy;
                        auto at = [&](const std::vector<float>& v, int xx, int yy) {
                            return (xx < 0 || yy < 0 || xx >= 32 || yy >= 32) ? 0.0f : v[(size_t)yy * 32 + xx];
                        };
                        auto bil = [&](const std::vector<float>& v) {
                            return (at(v, ix, iy) * (1 - fx) + at(v, ix + 1, iy) * fx) * (1 - fy) +
                                   (at(v, ix, iy + 1) * (1 - fx) + at(v, ix + 1, iy + 1) * fx) * fy;
                        };
                        a += bil(g->alpha);
                        f += bil(g->fill);
                    }
                a /= ss * ss;
                f /= ss * ss;
                Blend(dst, px, py, edge, a);
                Blend(dst, px, py, fill, f);
            }
        x += gw;
    }
}

Image GameFont::Cell(char c) const
{
    const char* p = std::strchr(kFontCharset, c);
    if (!p || m_sheet.w < 32)
        return Image();
    int i = (int)(p - kFontCharset), cols = (int)m_sheet.w / 32;
    int cx = (i % cols) * 32, cy = (i / cols) * 32;
    if (cy + 32 > (int)m_sheet.h)
        return Image();
    Image o = Blank(32, 32);
    for (int y = 0; y < 32; y++)
        std::memcpy(Px(o, 0, y), Px(m_sheet, cx, cy + y), 32 * 4);
    return o;
}

// ---- the glyph set ------------------------------------------------------------------------------

namespace {

// The key cap's own frame (light lines up to 5 px in from its edge) is part of the shape.
const int kKeyCapFrame = 5;

enum class Kind { Face, Shoulder, System, StickClick, Stick, Dpad, Key };

struct Recipe
{
    std::string name;     // without "glyphs/"
    Kind kind = Kind::Face;
    std::string fam;      // "xbox", "ps", ...
    std::string label;    // printed label / key cap text
    std::string tag;      // key caps: "NUM", "L", "R"
    std::string dik;      // key caps: the DirectInput name
    int dir = -1;         // sticks / D-pad: 0 up, 1 right, 2 down, 3 left; -1 all; -2 none
    bool right = false;   // sticks: the right one
};

struct FamilyVariant
{
    ControllerFamily f;
    ControllerVariant v;
};
const FamilyVariant kFamilies[] = {
    { ControllerFamily::Xbox, ControllerVariant::XboxOne }, { ControllerFamily::Xbox, ControllerVariant::Xbox360 },
    { ControllerFamily::PlayStation, ControllerVariant::PS5 }, { ControllerFamily::PlayStation, ControllerVariant::PS4 },
    { ControllerFamily::PlayStation, ControllerVariant::PS3 },
    { ControllerFamily::Nintendo, ControllerVariant::SwitchPro },
    { ControllerFamily::GameCube, ControllerVariant::None },
    { ControllerFamily::SteamController, ControllerVariant::None }, { ControllerFamily::SteamDeck, ControllerVariant::None },
};

std::vector<Recipe> Recipes()
{
    std::vector<Recipe> out;
    std::set<std::string> seen;
    auto add = [&](const Recipe& r) {
        if (seen.insert(r.name).second)
            out.push_back(r);
    };
    for (const FamilyVariant& fv : kFamilies)
        for (int b = 0; b < kPadButtonCount; b++) {
            PadButton pb = (PadButton)b;
            if (pb == PadButton::DpadUp || pb == PadButton::DpadDown || pb == PadButton::DpadLeft || pb == PadButton::DpadRight)
                continue;
            std::string name = PadButtonGlyphName(fv.f, fv.v, pb, nullptr);
            if (name.empty())
                continue;
            Recipe r;
            r.name = name.substr(7);   // drop "glyphs/"
            r.fam = r.name.substr(0, r.name.find('_'));
            r.label = PadButtonLabel(fv.f, fv.v, pb, nullptr);
            switch (pb) {
            case PadButton::South: case PadButton::East: case PadButton::West: case PadButton::North:
                r.kind = Kind::Face;
                break;
            case PadButton::LeftStick: case PadButton::RightStick:
                r.kind = Kind::StickClick;
                r.right = pb == PadButton::RightStick;
                break;
            case PadButton::LeftShoulder: case PadButton::RightShoulder: case PadButton::LeftTrigger: case PadButton::RightTrigger:
            case PadButton::RightPaddle1: case PadButton::LeftPaddle1: case PadButton::RightPaddle2: case PadButton::LeftPaddle2:
                r.kind = Kind::Shoulder;
                break;
            default:
                r.kind = Kind::System;
                break;
            }
            add(r);
        }
    const char* const dirs[4] = { "Up", "Right", "Down", "Left" };
    for (int d = -1; d < 4; d++) {
        Recipe r;
        r.kind = Kind::Dpad;
        r.fam = "pad";
        r.dir = d;
        r.name = std::string("pad_Dpad") + (d < 0 ? "" : dirs[d]);
        add(r);
    }
    for (int side = 0; side < 2; side++)
        for (int d = -1; d < 4; d++) {
            Recipe r;
            r.kind = Kind::Stick;
            r.fam = "pad";
            r.dir = d;
            r.right = side == 1;
            r.name = std::string(side ? "pad_RStick" : "pad_LStick") + (d < 0 ? "" : std::string("_") + dirs[d]);
            add(r);
        }
    for (int dik = 1; dik < 256; dik++) {
        const char* name = DikName(dik);
        if (!name || !ScancodeFromDik(dik))
            continue;   // not reachable from a keyboard through SDL3
        Recipe r;
        r.kind = Kind::Key;
        r.fam = "kb";
        r.dik = name;
        r.label = KeyCapLabel(name);
        r.tag = KeyCapTag(name);
        r.name = std::string("kb_") + name;
        add(r);
    }
    return out;
}

std::string Upper(const std::string& s)
{
    std::string o = s;
    for (char& c : o)
        c = (char)std::toupper((unsigned char)c);
    return o;
}

// Colours (our own choice, close to each family's printed colours, readable on the game's art).
const Rgb kWhite(245, 245, 245);
const Rgb kGrey(128, 128, 134);
Rgb FaceColour(const std::string& fam, const std::string& label)
{
    if (fam == "xbox") {
        if (label == "A") return Rgb(96, 204, 72);
        if (label == "B") return Rgb(236, 64, 56);
        if (label == "X") return Rgb(64, 144, 255);
        if (label == "Y") return Rgb(250, 204, 40);
    }
    if (fam == "gc") {
        if (label == "A") return Rgb(48, 196, 128);
        if (label == "B") return Rgb(232, 64, 64);
    }
    return kWhite;
}

struct Context
{
    const Sources& src;
    GameFont font;
    ButtonShape cross, square, r1, keycap;
    bool psp = false;
    ButtonShape pspCross;
    explicit Context(const Sources& s) : src(s), font(s.font)
    {
        cross = ExtractShape(s.cross);
        square = ExtractShape(s.square);
        r1 = ExtractShape(s.r1);
        keycap = ExtractShape(font.Cell('}'), kKeyCapFrame);
        psp = s.HasPsp();
        if (psp)
            pspCross = ExtractShape(s.pspCross);
    }
    Image RoundBase(const std::string& fam) const
    {
        return fam == "switch" || fam == "steam" || fam == "gc" ? TintBody(cross, kGrey) : cross.body;
    }
};

float CentreX(const ButtonShape& s, int w)
{
    return s.inner.w ? s.inner.x + (s.inner.w + (w - (int)s.body.w)) * 0.5f : w * 0.5f;
}

float CentreY(const ButtonShape& s)
{
    return s.inner.h ? s.inner.y + s.inner.h * 0.5f : s.body.h * 0.5f;
}

// A ring / triangle symbol in the PlayStation style (colour, black outline, the source's stroke).
Image PsShape(const Context& c, const std::string& shape, Rgb colour)
{
    Image o = c.cross.body;
    int W = (int)o.w, H = (int)o.h;
    float cx = CentreX(c.cross, W), cy = CentreY(c.cross);
    float r = std::min(c.cross.inner.w, c.cross.inner.h) * 0.30f;
    float st = std::max(c.square.stroke, 1.6f);
    Mask m;
    if (shape == "Circle") {
        m = Raster(W, H, [=](float x, float y) {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            return std::fabs(d - r) <= st * 0.5f;
        });
    } else {
        float t[6] = { cx, cy - r * 1.05f, cx + r * 1.1f, cy + r * 0.75f, cx - r * 1.1f, cy + r * 0.75f };
        m = Raster(W, H, [=](float x, float y) {
            return SegDist(x, y, t[0], t[1], t[2], t[3]) <= st * 0.5f || SegDist(x, y, t[2], t[3], t[4], t[5]) <= st * 0.5f ||
                   SegDist(x, y, t[4], t[5], t[0], t[1]) <= st * 0.5f;
        });
    }
    Paint(o, m, colour, c.square.symbolEdge, 1.0f);
    return o;
}

// The Square in another symbol colour (PSP style: one style for all four shapes).
Image Recolour(const ButtonShape& s, Rgb colour)
{
    Image o = s.body;
    Mask m((int)o.w, (int)o.h);
    m.v = s.symbol;
    Paint(o, m, colour, s.symbolEdge, 1.0f);
    return o;
}

Image Face(const Context& c, const Recipe& r)
{
    if (r.fam == "ps") {
        if (r.label == "Cross")
            return c.psp ? c.src.pspCross : c.src.cross;
        if (r.label == "Circle")
            return c.psp ? c.src.pspCircle : PsShape(c, "Circle", Rgb(238, 84, 84));
        if (r.label == "Triangle")
            return c.psp ? c.src.pspTriangle : PsShape(c, "Triangle", Rgb(72, 204, 136));
        if (r.label == "Square")
            return c.psp ? Recolour(c.square, c.pspCross.symbolColour) : c.src.square;
    }
    Image o = c.RoundBase(r.fam);
    float h = c.cross.inner.h * 0.62f;
    c.font.Draw(o, r.label, CentreX(c.cross, (int)o.w), CentreY(c.cross), h, c.cross.inner.w * 0.8f, FaceColour(r.fam, r.label),
                Rgb(16, 16, 16));
    return o;
}

Image Pill(const Context& c, const std::string& text, float heightFrac)
{
    float h = c.r1.inner.h * heightFrac;
    float need = c.font.Measure(text, h) + 10.0f + (float)(c.r1.body.w - c.r1.inner.w);
    uint32_t w = c.r1.body.w;
    while ((float)w < need && w < c.r1.body.w * 2)
        w += 16;
    Image o = StretchWidth(c.r1.body, w);
    c.font.Draw(o, text, CentreX(c.r1, (int)w), CentreY(c.r1), h, (float)(c.r1.inner.w + (int)(w - c.r1.body.w)) - 6.0f,
                c.r1.symbolColour, c.r1.symbolEdge);
    return o;
}

Image Shoulder(const Context& c, const Recipe& r)
{
    if (r.fam == "ps" && r.label == "R1")
        return c.src.r1;   // the game's own
    return Pill(c, Upper(r.label), 0.74f);
}

Image System(const Context& c, const Recipe& r)
{
    const std::string& l = r.label;
    if (l == "+" || l == "-") {
        Image o = c.RoundBase(r.fam);
        c.font.Draw(o, l, CentreX(c.cross, (int)o.w), CentreY(c.cross), c.cross.inner.h * 0.5f, 0.0f, kWhite, Rgb(16, 16, 16));
        return o;
    }
    if (l == "View" || l == "Menu") {
        Image o = c.RoundBase(r.fam);
        int W = (int)o.w, H = (int)o.h;
        float cx = CentreX(c.cross, W), cy = CentreY(c.cross), u = c.cross.inner.w / 10.0f;
        Mask m;
        if (l == "Menu") {
            m = Raster(W, H, [=](float x, float y) {
                for (int i = -1; i <= 1; i++)
                    if (std::fabs(y - (cy + i * 1.8f * u)) <= 0.55f * u && std::fabs(x - cx) <= 2.6f * u)
                        return true;
                return false;
            });
        } else {
            m = Raster(W, H, [=](float x, float y) {
                auto box = [&](float bx, float by) {
                    float dx = std::fabs(x - bx), dy = std::fabs(y - by);
                    return (dx <= 1.9f * u && dy <= 1.5f * u) && !(dx < 1.25f * u && dy < 0.85f * u);
                };
                return box(cx - 0.8f * u, cy - 0.7f * u) || box(cx + 0.8f * u, cy + 0.7f * u);
            });
        }
        Paint(o, m, kWhite, Rgb(16, 16, 16), 1.0f);
        return o;
    }
    return Pill(c, Upper(l == "..." ? std::string("...") : l), 0.6f);
}

Image Stick(const Context& c, const Recipe& r)
{
    Image o = c.cross.body;
    int W = (int)o.w, H = (int)o.h;
    float cx = CentreX(c.cross, W), cy = CentreY(c.cross);
    float R = std::min(c.cross.inner.w, c.cross.inner.h) * 0.5f;
    float capR = R * (r.kind == Kind::Stick ? 0.5f : 0.62f);
    Mask cap = Raster(W, H, [=](float x, float y) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= capR * capR; });
    const uint8_t* mid = Px(c.cross.body, (int)cx, (int)cy);
    Rgb capC = Mix(Rgb(mid[0], mid[1], mid[2]), Rgb(150, 150, 156), 0.6f);
    Paint(o, cap, capC, r.kind == Kind::StickClick ? kWhite : c.cross.rimColour, r.kind == Kind::StickClick ? 1.2f : 1.0f);
    std::string text = r.kind == Kind::Stick ? std::string(r.right ? "R" : "L") : Upper(r.label);
    if (r.kind == Kind::StickClick && text.size() > 3)
        text = r.right ? "R" : "L";   // "Stick", "Right Pad"
    c.font.Draw(o, text, cx, cy, capR * 0.95f, capR * 1.7f, kWhite, Rgb(16, 16, 16));
    if (r.kind == Kind::Stick) {
        float len = R * 0.42f, off = R * 0.78f;
        for (int d = 0; d < 4; d++) {
            if (r.dir >= 0 && r.dir != d)
                continue;
            const float ox[4] = { 0, 1, 0, -1 }, oy[4] = { -1, 0, 1, 0 };
            Mask a = ArrowMask(W, H, cx + ox[d] * off, cy + oy[d] * off, len, d, false);
            Paint(o, a, r.dir >= 0 ? Rgb(255, 214, 64) : kWhite, Rgb(16, 16, 16), 1.0f);
        }
    }
    return o;
}

Image Dpad(const Context& c, const Recipe& r)
{
    int W = (int)c.cross.body.w, H = (int)c.cross.body.h;
    Image o = Blank((uint32_t)W, (uint32_t)H);
    float cx = W * 0.5f, cy = H * 0.5f, arm = W * 0.19f, len = W * 0.46f;
    Mask plus = Raster(W, H, [=](float x, float y) {
        return (std::fabs(x - cx) <= arm && std::fabs(y - cy) <= len) || (std::fabs(y - cy) <= arm && std::fabs(x - cx) <= len);
    });
    // The body's shading down the middle of the round button, on the cross shape.
    Image shade = c.cross.body;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float cov = plus(x, y);
            if (cov <= 0.0f)
                continue;
            int sy = std::min(H - 1, std::max(0, y));
            const uint8_t* p = Px(shade, W / 2, sy);
            Blend(o, x, y, Rgb(p[0], p[1], p[2]), cov);
        }
    Image framed = Blank((uint32_t)W, (uint32_t)H);
    Mask rim = Dilate(plus, 1.2f);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            Blend(framed, x, y, c.cross.rimColour, rim(x, y));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const uint8_t* p = Px(o, x, y);
            Blend(framed, x, y, Rgb(p[0], p[1], p[2]), p[3] / 255.0f);
        }
    const float ox[4] = { 0, 1, 0, -1 }, oy[4] = { -1, 0, 1, 0 };
    for (int d = 0; d < 4; d++) {
        bool on = r.dir < 0 || r.dir == d;
        Mask a = ArrowMask(W, H, cx + ox[d] * len * 0.62f, cy + oy[d] * len * 0.62f, arm * 1.15f, d, false);
        Paint(framed, a, on ? kWhite : Rgb(92, 92, 96), Rgb(16, 16, 16), on ? 1.0f : 0.0f);
    }
    return framed;
}

Image Key(const Context& c, const Recipe& r)
{
    if (r.dik == "RETURN")
        return c.font.Cell('{');   // the game's own Enter and Esc caps
    if (r.dik == "ESCAPE")
        return c.font.Cell('}');
    const ButtonShape& k = c.keycap;
    bool arrow = r.dik == "UP" || r.dik == "DOWN" || r.dik == "LEFT" || r.dik == "RIGHT";
    float h = k.inner.h * 0.74f, th = k.inner.h * 0.5f;
    float labelW = arrow ? k.inner.h * 0.6f : c.font.Measure(r.label, h);
    float tagW = r.tag.empty() ? 0.0f : c.font.Measure(r.tag, th) + 3.0f;
    float need = labelW + tagW + 8.0f + (float)(k.body.w - k.inner.w);
    uint32_t w = k.body.w;
    while ((float)w < need && w < k.body.w * 4)
        w += 8;
    Image o = StretchWidth(k.body, w);
    float innerW = (float)(k.inner.w + (int)(w - k.body.w));
    float left = (float)k.inner.x + 3.0f, cy = CentreY(k);
    float labelCx = r.tag.empty() ? left - 3.0f + innerW * 0.5f : left + tagW + (innerW - 6.0f - tagW) * 0.5f;
    if (!r.tag.empty())
        c.font.Draw(o, r.tag, left + (tagW - 3.0f) * 0.5f, cy, th, tagW, Rgb(176, 176, 182), k.symbolEdge);
    if (arrow) {
        int d = r.dik == "UP" ? 0 : r.dik == "RIGHT" ? 1 : r.dik == "DOWN" ? 2 : 3;
        Mask a = ArrowMask((int)o.w, (int)o.h, labelCx, cy, k.inner.h * 0.58f, d, true);
        Paint(o, a, k.symbolColour, k.symbolEdge, 1.0f);
    } else {
        c.font.Draw(o, r.label, labelCx, cy, h, innerW - 6.0f - tagW, k.symbolColour, k.symbolEdge);
    }
    return o;
}

Image Make(const Context& c, const Recipe& r)
{
    switch (r.kind) {
    case Kind::Face: return Face(c, r);
    case Kind::Shoulder: return Shoulder(c, r);
    case Kind::System: return System(c, r);
    case Kind::StickClick:
    case Kind::Stick: return Stick(c, r);
    case Kind::Dpad: return Dpad(c, r);
    case Kind::Key: return Key(c, r);
    }
    return Image();
}

std::string Lower(std::string s)
{
    for (char& c : s)
        c = (char)std::tolower((unsigned char)c);
    return s;
}

// A file in `dir` by name, any case.
std::string FindFileNoCase(const std::string& dir, const std::string& name)
{
    std::error_code ec;
    fs::path p = fs::path(dir) / name;
    if (fs::exists(p, ec))
        return p.string();
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (Lower(it->path().filename().string()) == Lower(name))
            return it->path().string();
    return std::string();
}

bool LoadPackFile(const std::string& path, PackFile* pack, std::string* error)
{
    Bytes raw;
    if (path.empty() || !content::ReadFileBytes(path, raw)) {
        if (error)
            *error = "cannot read " + (path.empty() ? std::string("the pack") : path);
        return false;
    }
    std::string err;
    if (!pack->Parse(raw, content::DetectPackPlatform(path, raw), &err)) {
        if (error)
            *error = path + ": " + err;
        return false;
    }
    return true;
}

// Decodes the textures named in `want` (case-insensitive) from a pack.
void FindTextures(const PackFile& pack, const std::vector<std::pair<const char*, Image*>>& want)
{
    for (const PackFile::Entry& e : pack.entries)
        for (const TexDesc& t : pack.Textures(e))
            for (const auto& w : want)
                if (!w.second->w && Lower(t.name) == Lower(w.first)) {
                    Image img;
                    if (content::DecodeTexture(pack, e, t, img, nullptr))
                        *w.second = img;
                }
}

} // namespace

bool LoadSources(const std::string& pcGameDir, const std::string& pspKartPack, Sources* out, std::string* error)
{
    *out = Sources();
    for (const char* name : { "Intrface.xpc", "gShared.xpc" }) {
        std::string path = FindFileNoCase(pcGameDir, name);
        if (path.empty()) {
            if (error)
                *error = std::string(name) + " is missing in " + pcGameDir;
            return false;
        }
        PackFile pack;
        if (!LoadPackFile(path, &pack, error))
            return false;
        if (name[0] == 'I')
            FindTextures(pack, { { kTexCross, &out->cross }, { kTexSquare, &out->square }, { kTexR1, &out->r1 } });
        else
            FindTextures(pack, { { kTexFont, &out->font } });
    }
    if (!pspKartPack.empty()) {
        PackFile pack;
        std::string ignored;
        if (LoadPackFile(pspKartPack, &pack, &ignored))
            FindTextures(pack, { { kTexPspCross, &out->pspCross }, { kTexPspCircle, &out->pspCircle },
                                 { kTexPspTriangle, &out->pspTriangle } });
        if (!out->HasPsp())
            out->pspCross = out->pspCircle = out->pspTriangle = Image();
    }
    if (!out->HasPc()) {
        if (error)
            *error = "the button art or the prompt font is missing from Intrface.xpc / gShared.xpc";
        return false;
    }
    return true;
}

std::vector<std::string> GlyphNames()
{
    std::vector<std::string> names;
    for (const Recipe& r : Recipes())
        names.push_back(r.name);
    return names;
}

std::vector<GlyphImage> GenerateGlyphs(const Sources& src)
{
    std::vector<GlyphImage> out;
    if (!src.HasPc())
        return out;
    Context c(src);
    for (const Recipe& r : Recipes()) {
        GlyphImage g;
        g.name = r.name;
        g.image = Make(c, r);
        if (g.image.w && g.image.h)
            out.push_back(std::move(g));
    }
    return out;
}

Atlas BuildAtlas(const std::vector<GlyphImage>& glyphs, int padding)
{
    Atlas a;
    std::vector<size_t> order(glyphs.size());
    for (size_t i = 0; i < order.size(); i++)
        order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](size_t x, size_t y) {
        if (glyphs[x].image.h != glyphs[y].image.h)
            return glyphs[x].image.h > glyphs[y].image.h;
        return glyphs[x].image.w > glyphs[y].image.w;
    });
    size_t area = 0;
    uint32_t widest = 1;
    for (const GlyphImage& g : glyphs) {
        area += (size_t)(g.image.w + padding) * (g.image.h + padding);
        widest = std::max(widest, g.image.w + (uint32_t)padding);
    }
    uint32_t W = 64;
    while ((size_t)W * W < area || W < widest)
        W *= 2;
    int x = 0, y = 0, rowH = 0;
    a.entries.resize(glyphs.size());
    for (size_t i : order) {
        const Image& im = glyphs[i].image;
        if (x + (int)im.w > (int)W) {
            x = 0;
            y += rowH + padding;
            rowH = 0;
        }
        a.entries[i].name = glyphs[i].name;
        a.entries[i].x = x;
        a.entries[i].y = y;
        a.entries[i].w = (int)im.w;
        a.entries[i].h = (int)im.h;
        x += (int)im.w + padding;
        rowH = std::max(rowH, (int)im.h);
    }
    uint32_t H = 1;
    while ((int)H < y + rowH)
        H *= 2;
    a.image = Blank(W, H);
    for (size_t i = 0; i < glyphs.size(); i++) {
        const Image& im = glyphs[i].image;
        for (uint32_t r = 0; r < im.h; r++)
            std::memcpy(Px(a.image, a.entries[i].x, a.entries[i].y + (int)r), Px(im, 0, (int)r), (size_t)im.w * 4);
    }
    return a;
}

bool WriteGlyphFolder(const Sources& src, const std::string& outDir, GenerateReport* report, std::string* error)
{
    std::vector<GlyphImage> glyphs = GenerateGlyphs(src);
    if (glyphs.empty()) {
        if (error)
            *error = "no glyphs: the PC button art is missing";
        return false;
    }
    std::error_code ec;
    std::string partial = outDir + ".partial";
    fs::remove_all(partial, ec);
    fs::create_directories(partial, ec);
    if (ec) {
        if (error)
            *error = "cannot create " + partial;
        return false;
    }
    auto fail = [&](const std::string& what) {
        fs::remove_all(partial, ec);
        if (error)
            *error = "cannot write " + what;
        return false;
    };
    for (const GlyphImage& g : glyphs)
        if (!content::WriteFileBytes((fs::path(partial) / (g.name + ".png")).string(), content::EncodePng(g.image)))
            return fail(g.name + ".png");
    Atlas atlas = BuildAtlas(glyphs);
    if (!content::WriteFileBytes((fs::path(partial) / "atlas.png").string(), content::EncodePng(atlas.image)))
        return fail("atlas.png");
    Ini ai;
    ai.SetInt("Atlas", "Width", (int)atlas.image.w);
    ai.SetInt("Atlas", "Height", (int)atlas.image.h);
    ai.SetInt("Atlas", "Count", (int)atlas.entries.size());
    for (const AtlasEntry& e : atlas.entries)
        ai.Set("Glyphs", e.name, std::to_string(e.x) + ", " + std::to_string(e.y) + ", " + std::to_string(e.w) + ", " + std::to_string(e.h));
    if (!ai.Save((fs::path(partial) / "atlas.ini").string()))
        return fail("atlas.ini");
    Ini gi;
    gi.SetInt("Glyphs", "GeneratorVersion", kGeneratorVersion);
    gi.Set("Glyphs", "PcSource", "Intrface.xpc, gShared.xpc");
    gi.Set("Glyphs", "PspSource", src.HasPsp() ? "Kart.xpp" : "none");
    gi.SetInt("Glyphs", "Count", (int)glyphs.size());
    if (!gi.Save((fs::path(partial) / "glyphs.ini").string()))
        return fail("glyphs.ini");
    fs::remove_all(outDir, ec);
    fs::rename(partial, outDir, ec);
    if (ec) {
        fs::remove_all(partial, ec);
        if (error)
            *error = "cannot rename " + partial;
        return false;
    }
    if (report) {
        report->glyphs = (int)glyphs.size();
        report->psp = src.HasPsp();
        report->outDir = outDir;
    }
    return true;
}

bool GenerateGlyphFolder(const std::string& pcGameDir, const std::string& pspKartPack, const std::string& outDir,
                         GenerateReport* report, std::string* error)
{
    Sources src;
    if (!LoadSources(pcGameDir, pspKartPack, &src, error))
        return false;
    return WriteGlyphFolder(src, outDir, report, error);
}

} } }
