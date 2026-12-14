#include "gfx/OverlayText.h"

#include "setup/BubbleFont.h"

#include <algorithm>
#include <cmath>

namespace pmr { namespace enh {

namespace {
enum : unsigned
{
    kAllAttribBits = 0x000FFFFF, kProjection = 0x1701, kModelview = 0x1700, kTexture2D = 0x0DE1,
    kBlend = 0x0BE2, kDepthTest = 0x0B71, kCullFace = 0x0B44, kAlphaTest = 0x0BC0, kLighting = 0x0B50,
    kFog = 0x0B60, kStencilTest = 0x0B90, kScissorTest = 0x0C11, kSrcAlpha = 0x0302, kOneMinusSrcAlpha = 0x0303,
    kTexMinFilter = 0x2801, kTexMagFilter = 0x2800, kLinear = 0x2601, kTexWrapS = 0x2802, kTexWrapT = 0x2803,
    kClampToEdge = 0x812F, kTextureEnv = 0x2300, kTextureEnvMode = 0x2200, kModulate = 0x2100,
    kUnpackAlignment = 0x0CF5, kRgba = 0x1908, kUnsignedByte = 0x1401, kTriangles = 0x0004, kQuads = 0x0007,
};

// Colours after the game's front end (the same as the setup screen's, setup/SetupScreen.cpp).
struct Style
{
    unsigned char top[4], bottom[4], edge[4];
    float size;   // relative to the title
};
const Style kTitle = { { 255, 226, 84, 255 }, { 240, 132, 16, 255 }, { 56, 26, 4, 255 }, 1.0f };     // gold
const Style kBody = { { 255, 252, 220, 255 }, { 255, 210, 80, 255 }, { 56, 26, 4, 255 }, 0.72f };    // cream
const Style kHint = { { 255, 255, 255, 255 }, { 200, 220, 255, 255 }, { 6, 10, 50, 255 }, 0.56f };   // white
const unsigned char kShadow[4] = { 0, 0, 0, 115 };
const unsigned char kDim[4] = { 0, 0, 0, 110 };
const unsigned char kBoxShadow[4] = { 0, 0, 30, 110 };
const unsigned char kBoxEdge[4] = { 56, 26, 4, 255 };
const unsigned char kRimTop[4] = { 255, 226, 84, 255 }, kRimBottom[4] = { 240, 132, 16, 255 };
const unsigned char kFillTop[4] = { 40, 78, 255, 240 }, kFillBottom[4] = { 10, 22, 150, 240 };

// Layout in title font units (a letter cell is 32 units; the letters sit between y = 4 and y = 30).
const float kInkTop = 4.0f, kInk = 26.0f;
const float kMarginX = 22.0f, kTop = 14.0f, kBottom = 16.0f, kTitleGap = 14.0f, kBodyGap = 8.0f, kHintGap = 14.0f;
const float kRadius = 14.0f;

int PowerOfTwo(int n)
{
    int p = 1;
    while (p < n)
        p <<= 1;
    return p;
}

OverlayFontAtlas BuildAtlas()
{
    OverlayFontAtlas a;
    // 3.5 pixels per unit (a letter 112 pixels tall): the 51 letters of both layers fit 1024 x 1024 (4 MB), well
    // inside every GL's texture size (the shim reports 2048). The title is about height / 440 units, so the
    // letters are drawn smaller than in the atlas up to a drawable about 1540 pixels high.
    a.scale = 3.5f;
    a.pad = 2;
    a.width = 1024;
    const int cellH = (int)(bubble::kCell * a.scale) + 2 * a.pad;
    int x = 0, y = 0;
    std::vector<char> list;
    for (int c = 33; c < 127; c++) {
        if (c >= 'a' && c <= 'z')
            continue;
        const bubble::GlyphData* g = bubble::Find((char)c);
        if (!g || g->c != (char)c)
            continue;
        int w = (int)std::ceil((g->x1 - g->x0) / 64.0f * a.scale) + 2 * a.pad;
        if (x + w > a.width) {
            x = 0;
            y += cellH;
        }
        OverlayFontAtlas::Cell& cell = a.cells[c];
        cell.x = x;
        cell.y = y;
        cell.w = w;
        cell.h = cellH;
        cell.valid = true;
        list.push_back((char)c);
        x += w;
    }
    const int layerH = y + cellH;
    a.height = PowerOfTwo(2 * layerH);
    a.fillOffsetY = a.height / 2;
    std::vector<float> cov((size_t)a.width * a.height, 0.0f);
    for (char c : list) {
        const OverlayFontAtlas::Cell& cell = a.cells[(int)c];
        bubble::Raster(c, bubble::Layer::Outer, a.scale, (float)(cell.x + a.pad), (float)(cell.y + a.pad), a.width, a.height, cov);
        bubble::Raster(c, bubble::Layer::Fill, a.scale, (float)(cell.x + a.pad), (float)(cell.y + a.fillOffsetY + a.pad), a.width,
                       a.height, cov);
    }
    a.rgba.resize(cov.size() * 4);
    for (size_t i = 0; i < cov.size(); i++) {
        a.rgba[i * 4 + 0] = a.rgba[i * 4 + 1] = a.rgba[i * 4 + 2] = 255;
        a.rgba[i * 4 + 3] = (unsigned char)std::lround(std::min(1.0f, cov[i]) * 255.0f);
    }
    return a;
}

void Copy4(unsigned char* d, const unsigned char* s)
{
    std::copy(s, s + 4, d);
}

void Mix(unsigned char* d, const unsigned char* a, const unsigned char* b, float t)
{
    t = std::min(1.0f, std::max(0.0f, t));
    for (int i = 0; i < 4; i++)
        d[i] = (unsigned char)std::lround(a[i] + (b[i] - a[i]) * t);
}

void Color(const PromptGlyphGl& gl, const unsigned char* c)
{
    gl.Color4ub(c[0], c[1], c[2], c[3]);
}

// A rounded rectangle as a triangle fan around its centre (emitted as triangles), with a vertical gradient.
void RoundRect(const PromptGlyphGl& gl, float x, float y, float w, float h, float r, const unsigned char* top,
               const unsigned char* bottom)
{
    if (w <= 0 || h <= 0)
        return;
    r = std::max(0.0f, std::min(r, std::min(w, h) * 0.5f));
    const int seg = 8;
    std::vector<float> px, py;
    const float cx[4] = { x + w - r, x + w - r, x + r, x + r }, cy[4] = { y + r, y + h - r, y + h - r, y + r };
    for (int k = 0; k < 4; k++)
        for (int i = 0; i <= seg; i++) {
            float t = (float)(-0.5 + 0.5 * k + 0.5 * i / seg) * 3.14159265f;   // top-right corner first, clockwise
            px.push_back(cx[k] + r * std::cos(t));
            py.push_back(cy[k] + r * std::sin(t));
        }
    auto vtx = [&](float vx, float vy) {
        unsigned char c[4];
        Mix(c, top, bottom, (vy - y) / h);
        Color(gl, c);
        gl.Vertex2f(vx, vy);
    };
    const float mx = x + w * 0.5f, my = y + h * 0.5f;
    for (size_t i = 0; i < px.size(); i++) {
        size_t j = (i + 1) % px.size();
        vtx(mx, my);
        vtx(px[i], py[i]);
        vtx(px[j], py[j]);
    }
}
}

const OverlayFontAtlas::Cell* OverlayFontAtlas::Find(char ch) const
{
    if (ch == ' ')
        return nullptr;
    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if (ch == ';')
        ch = ':';
    unsigned char c = (unsigned char)ch;
    if (c < 128 && cells[c].valid)
        return &cells[c];
    return cells[(int)'?'].valid ? &cells[(int)'?'] : nullptr;
}

const OverlayFontAtlas& OverlayFont()
{
    static const OverlayFontAtlas atlas = BuildAtlas();
    return atlas;
}

OverlayLayout LayoutOverlayText(const std::vector<std::string>& lines, int width, int height)
{
    OverlayLayout L;
    if (lines.empty() || width <= 0 || height <= 0)
        return L;
    const size_t n = lines.size();
    auto style = [&](size_t i) -> const Style& { return i == 0 ? kTitle : (n >= 3 && i == n - 1) ? kHint : kBody; };
    auto gapBefore = [&](size_t i) { return i == 1 ? kTitleGap : (n >= 3 && i == n - 1) ? kHintGap : kBodyGap; };
    // Size in title units.
    float maxW = 0, boxHu = kTop + kBottom;
    for (size_t i = 0; i < n; i++) {
        maxW = std::max(maxW, bubble::Width(lines[i].c_str()) * style(i).size);
        boxHu += kInk * style(i).size + (i ? gapBefore(i) : 0.0f);
    }
    const float boxWu = maxW + 2 * kMarginX;
    // The title's letters about 1/17 of the height, the box at most 90 % of the width and 80 % of the height.
    float u = std::min((float)height / 440.0f, std::min(0.9f * (float)width / boxWu, 0.8f * (float)height / boxHu));
    u = std::max(u, 0.05f);
    L.unit = u;
    L.boxW = boxWu * u;
    L.boxH = boxHu * u;
    L.boxX = ((float)width - L.boxW) * 0.5f;
    L.boxY = ((float)height - L.boxH) * 0.5f;
    L.radius = kRadius * u;

    const OverlayFontAtlas& A = OverlayFont();
    const float tw = (float)A.width, th = (float)A.height;
    const float p = (float)A.pad / A.scale;   // the cell padding in font units
    float y = L.boxY + kTop * u;
    for (size_t i = 0; i < n; i++) {
        const Style& st = style(i);
        const float lu = u * st.size;
        if (i)
            y += gapBefore(i) * u;
        const float lineW = bubble::Width(lines[i].c_str()) * lu;
        if (i < 8) {
            L.lineY[i] = y;
            L.lineW[i] = lineW;
        }
        float pen = L.boxX + (L.boxW - lineW) * 0.5f;
        for (char ch : lines[i]) {
            const OverlayFontAtlas::Cell* c = A.Find(ch);
            if (c) {
                OverlayQuad q;
                q.x0 = pen - p * lu;
                q.x1 = q.x0 + (float)c->w / A.scale * lu;
                q.u0 = (float)c->x / tw;
                q.u1 = (float)(c->x + c->w) / tw;
                const float cellTop = y - kInkTop * lu, cellH = (float)c->h / A.scale;
                // Outer layer: shadow (offset down-right) and the dark edge, one quad each.
                q.y0 = cellTop - p * lu;
                q.y1 = q.y0 + cellH * lu;
                q.v0 = (float)c->y / th;
                q.v1 = (float)(c->y + c->h) / th;
                OverlayQuad s = q;
                const float dx = 1.2f * lu, dy = 1.8f * lu;
                s.x0 += dx;
                s.x1 += dx;
                s.y0 += dy;
                s.y1 += dy;
                Copy4(s.top, kShadow);
                Copy4(s.bottom, kShadow);
                L.shadow.push_back(s);
                Copy4(q.top, st.edge);
                Copy4(q.bottom, st.edge);
                L.edge.push_back(q);
                // Fill layer: three bands so the gradient runs over the letters' height (y = 6 to 28 units).
                const float bands[4] = { -p, 6.0f, 28.0f, cellH - p };
                for (int b = 0; b < 3; b++) {
                    OverlayQuad f = q;
                    f.y0 = cellTop + bands[b] * lu;
                    f.y1 = cellTop + bands[b + 1] * lu;
                    f.v0 = (float)(c->y + A.fillOffsetY + (bands[b] + p) * A.scale) / th;
                    f.v1 = (float)(c->y + A.fillOffsetY + (bands[b + 1] + p) * A.scale) / th;
                    Mix(f.top, st.top, st.bottom, (bands[b] - 6.0f) / 22.0f);
                    Mix(f.bottom, st.top, st.bottom, (bands[b + 1] - 6.0f) / 22.0f);
                    L.fill.push_back(f);
                }
            }
            pen += bubble::Advance(ch) * lu;
        }
        y += kInk * lu;
    }
    return L;
}

void OverlayTextRenderer::Draw(const PromptGlyphGl& gl, const std::vector<std::string>& lines, int width, int height)
{
    if (!gl.PushAttrib || lines.empty() || width <= 0 || height <= 0)
        return;
    const OverlayLayout L = LayoutOverlayText(lines, width, height);
    const OverlayFontAtlas& A = OverlayFont();
    gl.PushAttrib(kAllAttribBits);
    gl.Viewport(0, 0, width, height);
    gl.MatrixMode(kProjection);
    gl.PushMatrix();
    gl.LoadIdentity();
    gl.Ortho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);
    gl.MatrixMode(kModelview);
    gl.PushMatrix();
    gl.LoadIdentity();
    for (unsigned cap : { kDepthTest, kCullFace, kAlphaTest, kLighting, kFog, kStencilTest, kScissorTest, kTexture2D })
        gl.Disable(cap);
    gl.Enable(kBlend);
    gl.BlendFunc(kSrcAlpha, kOneMinusSrcAlpha);
    // The frame dimmed, then the box: shadow, dark edge, gold rim, blue fill.
    const float w = (float)width, h = (float)height, u = L.unit;
    gl.Begin(kQuads);
    Color(gl, kDim);
    gl.Vertex2f(0.0f, 0.0f);
    gl.Vertex2f(w, 0.0f);
    gl.Vertex2f(w, h);
    gl.Vertex2f(0.0f, h);
    gl.End();
    gl.Begin(kTriangles);
    RoundRect(gl, L.boxX + 4 * u, L.boxY + 5 * u, L.boxW, L.boxH, L.radius, kBoxShadow, kBoxShadow);
    RoundRect(gl, L.boxX, L.boxY, L.boxW, L.boxH, L.radius, kBoxEdge, kBoxEdge);
    RoundRect(gl, L.boxX + 1.5f * u, L.boxY + 1.5f * u, L.boxW - 3 * u, L.boxH - 3 * u, L.radius - 1.5f * u, kRimTop, kRimBottom);
    RoundRect(gl, L.boxX + 4.5f * u, L.boxY + 4.5f * u, L.boxW - 9 * u, L.boxH - 9 * u, L.radius - 4.5f * u, kFillTop, kFillBottom);
    gl.End();
    // The letters.
    if (!m_texture) {
        gl.GenTextures(1, &m_texture);
        gl.BindTexture(kTexture2D, m_texture);
        gl.TexParameteri(kTexture2D, kTexMinFilter, (int)kLinear);
        gl.TexParameteri(kTexture2D, kTexMagFilter, (int)kLinear);
        gl.TexParameteri(kTexture2D, kTexWrapS, (int)kClampToEdge);
        gl.TexParameteri(kTexture2D, kTexWrapT, (int)kClampToEdge);
        gl.PixelStorei(kUnpackAlignment, 4);   // rows of RGBA8 are always 4-aligned
        gl.TexImage2D(kTexture2D, 0, (int)kRgba, A.width, A.height, 0, kRgba, kUnsignedByte, A.rgba.data());
        gl.PixelStorei(kUnpackAlignment, 1);   // the game's setting (Display4BF480::Init)
    }
    gl.Enable(kTexture2D);
    gl.BindTexture(kTexture2D, m_texture);
    gl.TexEnvf(kTextureEnv, kTextureEnvMode, (float)kModulate);
    gl.Begin(kQuads);
    for (const std::vector<OverlayQuad>* list : { &L.shadow, &L.edge, &L.fill })
        for (const OverlayQuad& q : *list) {
            Color(gl, q.top);
            gl.TexCoord2f(q.u0, q.v0);
            gl.Vertex2f(q.x0, q.y0);
            gl.TexCoord2f(q.u1, q.v0);
            gl.Vertex2f(q.x1, q.y0);
            Color(gl, q.bottom);
            gl.TexCoord2f(q.u1, q.v1);
            gl.Vertex2f(q.x1, q.y1);
            gl.TexCoord2f(q.u0, q.v1);
            gl.Vertex2f(q.x0, q.y1);
        }
    gl.End();
    gl.PopMatrix();   // modelview
    gl.MatrixMode(kProjection);
    gl.PopMatrix();
    gl.PopAttrib();   // also the matrix mode, the texture binding and the current colour
}

} }
