// Our bubble font: the letter shapes of the game's menu font redrawn as our own vector outlines
// (setup/BubbleFontData.inc), so the setup screen and the program icon match the game without using
// its font sheet. Two layers per letter, as in the game: the outer shape (the letter with its dark,
// hand-drawn outline) and the fill drawn on top of it. Upper case, digits and common punctuation;
// lower case maps to upper case.
//
// Every contour is a smooth curve: a closed uniform cubic B-spline given by its control points, so the
// letters stay smooth at any size. Units: a 32-unit cell (the letters sit between y = 4 and y = 30).
// Raster() flattens the curves for the size drawn and fills one layer with anti-aliased coverage
// (even-odd, exact horizontal coverage, 4 sub-rows).
// Used by setup/SetupScreen.cpp and packaging/make_icon.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace pmr { namespace enh { namespace bubble {

struct GlyphData
{
    char c;
    int x0, x1;            // edges of the outer shape, 1/64 unit
    int outer, fill;       // contour counts of the two layers
    std::vector<int> data; // the outer contours, then the fill contours: each a control-point count, then x, y pairs
                           // (1/64 unit)
};

namespace detail {
inline const std::vector<GlyphData>& Table()
{
    static const std::vector<GlyphData> t = {
#include "setup/BubbleFontData.inc"
    };
    return t;
}
}

const float kCell = 32.0f;        // units per cell
const float kSpace = 9.0f;        // advance of a space
const float kSpacing = 0.0f;      // between letters (their outlines touch, as in the game)

inline const GlyphData* Find(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if (ch == ';')
        ch = ':';
    for (const GlyphData& g : detail::Table())
        if (g.c == ch)
            return &g;
    return nullptr;
}

// Advance in units (space and unknown characters included).
inline float Advance(char ch)
{
    if (ch == ' ')
        return kSpace;
    const GlyphData* g = Find(ch);
    if (!g)
        g = Find('?');
    return (g->x1 - g->x0) / 64.0f + kSpacing;
}

inline float Width(const char* s)
{
    float w = 0;
    for (; *s; s++)
        w += Advance(*s);
    return w;
}

enum class Layer { Outer, Fill };

// Adds the coverage of one layer of glyph `ch` to `cov` (w x h, row-major, clamped to 1): its cell's top-left at
// (ox, oy) pixels, `scale` pixels per unit.
inline void Raster(char ch, Layer layer, float scale, float ox, float oy, int w, int h, std::vector<float>& cov)
{
    const GlyphData* g = Find(ch);
    if (!g && ch != ' ')
        g = Find('?');
    if (!g)
        return;
    struct Edge
    {
        float x0, y0, x1, y1;
    };
    std::vector<Edge> edges;
    float ymin = 1e9f, ymax = -1e9f;
    // Line segments per curve span: about one per 2 pixels of a span (spans are about 2 units long).
    const int segs = std::max(4, std::min(48, (int)std::ceil(scale)));
    std::vector<float> px, py;
    size_t i = 0;
    for (int c = 0; c < g->outer + g->fill; c++) {
        bool want = (c < g->outer) == (layer == Layer::Outer);
        int n = g->data[i++];
        size_t first = i;
        i = first + (size_t)n * 2;
        if (!want || n < 3)
            continue;
        px.clear();
        py.clear();
        for (int k = 0; k < n; k++) {
            const int* q[4];
            for (int j = 0; j < 4; j++)
                q[j] = &g->data[first + (size_t)((k - 1 + j + n) % n) * 2];
            for (int s = 0; s < segs; s++) {
                float t = (float)s / segs, t2 = t * t, t3 = t2 * t, u = 1 - t;
                float w0 = u * u * u / 6, w1 = (3 * t3 - 6 * t2 + 4) / 6, w2 = (-3 * t3 + 3 * t2 + 3 * t + 1) / 6, w3 = t3 / 6;
                px.push_back(ox + (w0 * q[0][0] + w1 * q[1][0] + w2 * q[2][0] + w3 * q[3][0]) / 64.0f * scale);
                py.push_back(oy + (w0 * q[0][1] + w1 * q[1][1] + w2 * q[2][1] + w3 * q[3][1]) / 64.0f * scale);
            }
        }
        for (size_t k = 0; k < px.size(); k++) {
            size_t m = (k + 1) % px.size();
            Edge e = { px[k], py[k], px[m], py[m] };
            edges.push_back(e);
            ymin = std::min(ymin, std::min(e.y0, e.y1));
            ymax = std::max(ymax, std::max(e.y0, e.y1));
        }
    }
    const int sub = 4;
    std::vector<float> xs;
    std::vector<float> row((size_t)w + 2);
    for (int ry = std::max(0, (int)std::floor(ymin)); ry < std::min(h, (int)std::ceil(ymax) + 1); ry++) {
        std::fill(row.begin(), row.end(), 0.0f);
        for (int s = 0; s < sub; s++) {
            float y = ry + (s + 0.5f) / sub;
            xs.clear();
            for (const Edge& e : edges)
                if ((e.y0 <= y) != (e.y1 <= y))
                    xs.push_back(e.x0 + (y - e.y0) / (e.y1 - e.y0) * (e.x1 - e.x0));
            std::sort(xs.begin(), xs.end());
            for (size_t k = 0; k + 1 < xs.size(); k += 2) {
                float a = std::max(0.0f, xs[k]), b = std::min((float)w, xs[k + 1]);
                for (int x = (int)std::floor(a); x < (int)std::ceil(b) && x < w; x++) {
                    float o = std::min(b, x + 1.0f) - std::max(a, (float)x);
                    if (o > 0)
                        row[(size_t)x] += o / sub;
                }
            }
        }
        for (int x = 0; x < w; x++) {
            float& c = cov[(size_t)ry * w + x];
            c = std::min(1.0f, c + row[(size_t)x]);
        }
    }
}

} } }
