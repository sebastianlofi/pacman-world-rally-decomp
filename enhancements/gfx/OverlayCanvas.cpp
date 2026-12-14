#include "gfx/OverlayCanvas.h"

#include "gfx/LightFont.h"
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
    kTexMinFilter = 0x2801, kTexMagFilter = 0x2800, kLinear = 0x2601, kNearest = 0x2600, kTexWrapS = 0x2802, kTexWrapT = 0x2803,
    kClampToEdge = 0x812F, kTextureEnv = 0x2300, kTextureEnvMode = 0x2200, kModulate = 0x2100,
    kUnpackAlignment = 0x0CF5, kRgba = 0x1908, kUnsignedByte = 0x1401, kTriangles = 0x0004, kQuads = 0x0007,
};

// The bubble font's metrics (gfx/OverlayText.cpp): a capital is 26 units tall, its top 4 units below the cell top.
const float kInkTop = 4.0f, kInk = 26.0f;
const OverlayColor kTextEdge(56, 26, 4);
const OverlayColor kTextShadow(0, 0, 0, 115);

bool Drawable(uint32_t cp)
{
    return cp == ' ' || light::Canonical(cp) != 0 || (cp < 128 && bubble::Find((char)cp) != nullptr);
}

// The heavy face's letter for a code point (an accented capital as its plain letter).
char HeavyChar(uint32_t cp)
{
    const uint32_t b = light::BaseLetter(cp);
    return b < 128 ? (char)b : '?';
}

float HeavyWidth(const std::string& text)
{
    float w = 0;
    for (uint32_t cp : light::DecodeUtf8(text))
        w += bubble::Advance(HeavyChar(cp));
    return w;
}

OverlayColor Mix(OverlayColor a, OverlayColor b, float t)
{
    t = std::min(1.0f, std::max(0.0f, t));
    auto m = [t](unsigned char x, unsigned char y) { return (unsigned char)std::lround(x + (y - x) * t); };
    return OverlayColor(m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a));
}

void Color(const PromptGlyphGl& gl, OverlayColor c)
{
    gl.Color4ub(c.r, c.g, c.b, c.a);
}

void Shape(const PromptGlyphGl& gl, const OverlayCmd& c)
{
    const OverlayRect& R = c.rect;
    if (R.w <= 0 || R.h <= 0)
        return;
    auto vtx = [&](float x, float y) {
        Color(gl, Mix(c.top, c.bottom, (y - R.y) / R.h));
        gl.Vertex2f(x, y);
    };
    const float r = std::max(0.0f, std::min(c.radius, std::min(R.w, R.h) * 0.5f));
    if (r < 0.5f) {   // a plain rectangle: two triangles
        vtx(R.x, R.y), vtx(R.Right(), R.y), vtx(R.Right(), R.Bottom());
        vtx(R.x, R.y), vtx(R.Right(), R.Bottom()), vtx(R.x, R.Bottom());
        return;
    }
    // A fan around the centre: the four corner arcs (8 segments each), top-right first, clockwise.
    const int seg = 8;
    float px[4 * (seg + 1)], py[4 * (seg + 1)];
    const float cx[4] = { R.Right() - r, R.Right() - r, R.x + r, R.x + r }, cy[4] = { R.y + r, R.Bottom() - r, R.Bottom() - r, R.y + r };
    int n = 0;
    for (int k = 0; k < 4; k++)
        for (int i = 0; i <= seg; i++, n++) {
            const float t = (float)(-0.5 + 0.5 * k + 0.5 * i / seg) * 3.14159265f;
            px[n] = cx[k] + r * std::cos(t);
            py[n] = cy[k] + r * std::sin(t);
        }
    const float mx = R.x + R.w * 0.5f, my = R.y + R.h * 0.5f;
    for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        vtx(mx, my), vtx(px[i], py[i]), vtx(px[j], py[j]);
    }
}

struct Quad
{
    float x0, y0, x1, y1, u0, v0, u1, v1;
    OverlayColor top, bottom;
};

void PutQuad(const PromptGlyphGl& gl, const Quad& q)
{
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

// The letters of one text command as font-atlas quads, in drawing order (shadow, edge, fill for Outlined).
void TextQuads(const OverlayCmd& c, std::vector<Quad>* out)
{
    const OverlayFontAtlas& A = OverlayFont();
    const float tw = (float)A.width, th = (float)A.height;
    const float lu = c.size / kInk;            // pixels per font unit
    const float p = (float)A.pad / A.scale;    // cell padding in font units
    const float cellTop = c.rect.y - kInkTop * lu;
    std::vector<Quad> shadow, edge, fill;
    float pen = c.rect.x;
    for (uint32_t cp : light::DecodeUtf8(c.text)) {
        const char ch = HeavyChar(cp);
        if (const OverlayFontAtlas::Cell* cell = A.Find(ch)) {
            Quad q;
            q.x0 = pen - p * lu;
            q.x1 = q.x0 + (float)cell->w / A.scale * lu;
            q.y0 = cellTop - p * lu;
            q.y1 = q.y0 + (float)cell->h / A.scale * lu;
            q.u0 = (float)cell->x / tw;
            q.u1 = (float)(cell->x + cell->w) / tw;
            q.v0 = (float)cell->y / th;
            q.v1 = (float)(cell->y + cell->h) / th;
            if (c.style == OverlayFontStyle::Plain) {
                q.top = c.top;
                q.bottom = c.bottom;
                edge.push_back(q);
            } else {
                Quad s = q;
                const float dx = 1.2f * lu, dy = 1.8f * lu;
                s.x0 += dx, s.x1 += dx, s.y0 += dy, s.y1 += dy;
                s.top = s.bottom = kTextShadow;
                shadow.push_back(s);
                q.top = q.bottom = kTextEdge;
                edge.push_back(q);
                const float cellH = (float)cell->h / A.scale;
                const float bands[4] = { -p, 6.0f, 28.0f, cellH - p };   // the gradient over the letters (y 6..28)
                for (int b = 0; b < 3; b++) {
                    Quad f = q;
                    f.y0 = cellTop + bands[b] * lu;
                    f.y1 = cellTop + bands[b + 1] * lu;
                    f.v0 = (float)(cell->y + A.fillOffsetY + (bands[b] + p) * A.scale) / th;
                    f.v1 = (float)(cell->y + A.fillOffsetY + (bands[b + 1] + p) * A.scale) / th;
                    f.top = Mix(c.top, c.bottom, (bands[b] - 6.0f) / 22.0f);
                    f.bottom = Mix(c.top, c.bottom, (bands[b + 1] - 6.0f) / 22.0f);
                    fill.push_back(f);
                }
            }
        }
        pen += bubble::Advance(ch) * lu;
    }
    out->insert(out->end(), shadow.begin(), shadow.end());
    out->insert(out->end(), edge.begin(), edge.end());
    out->insert(out->end(), fill.begin(), fill.end());
}

// The light face's atlas for a capital height (built once per size, kept for the process).
const light::Atlas& LightAtlas(int cap)
{
    static std::vector<std::pair<int, light::Atlas>> cache;
    for (const auto& e : cache)
        if (e.first == cap)
            return e.second;
    cache.emplace_back(cap, light::BuildAtlas(cap));
    return cache.back().second;
}

// The letters of one Light text command: one quad per letter, texel for pixel, on whole pixels.
void LightQuads(const OverlayCmd& c, const light::Atlas& A, std::vector<Quad>* out)
{
    const float tw = (float)A.width, th = (float)A.height;
    float pen = std::round(c.rect.x);
    const float top = std::round(c.rect.y);
    for (uint32_t cp : light::DecodeUtf8(c.text)) {
        if (const light::Atlas::Cell* cell = cp == ' ' ? nullptr : A.Find(cp)) {
            Quad q;
            q.x0 = pen - (float)cell->originX;
            q.y0 = top - (float)cell->originY;
            q.x1 = q.x0 + (float)cell->w;
            q.y1 = q.y0 + (float)cell->h;
            q.u0 = (float)cell->x / tw;
            q.u1 = (float)(cell->x + cell->w) / tw;
            q.v0 = (float)cell->y / th;
            q.v1 = (float)(cell->y + cell->h) / th;
            q.top = c.top;
            q.bottom = c.top;
            out->push_back(q);
        }
        pen += light::AdvancePx(cp, A.cap);
    }
}

unsigned Upload(const PromptGlyphGl& gl, int w, int h, const unsigned char* rgba)
{
    unsigned t = 0;
    gl.GenTextures(1, &t);
    gl.BindTexture(kTexture2D, t);
    gl.TexParameteri(kTexture2D, kTexMinFilter, (int)kLinear);
    gl.TexParameteri(kTexture2D, kTexMagFilter, (int)kLinear);
    gl.TexParameteri(kTexture2D, kTexWrapS, (int)kClampToEdge);
    gl.TexParameteri(kTexture2D, kTexWrapT, (int)kClampToEdge);
    gl.PixelStorei(kUnpackAlignment, 4);   // rows of RGBA8 are always 4-aligned
    gl.TexImage2D(kTexture2D, 0, (int)kRgba, w, h, 0, kRgba, kUnsignedByte, rgba);
    gl.PixelStorei(kUnpackAlignment, 1);   // the game's setting (Display4BF480::Init)
    return t;
}
}

std::string SanitizeOverlayText(const std::string& text)
{
    std::vector<uint32_t> out;
    for (uint32_t cp : light::DecodeUtf8(text)) {
        if (cp == '_')
            cp = ' ';
        if (cp == ' ') {
            out.push_back(cp);
            continue;
        }
        const uint32_t u = light::Canonical(cp);
        if (u)
            out.push_back(u);
        else if (cp < 128 && Drawable(cp))
            out.push_back(cp);
    }
    return light::EncodeUtf8(out);
}

float OverlayTextWidth(const std::string& text, float size, OverlayFontStyle style)
{
    const std::string t = SanitizeOverlayText(text);
    if (style == OverlayFontStyle::Light)
        return light::WidthPx(t, light::CapPx(size));
    return HeavyWidth(t) * size / kInk;
}

std::string FitOverlayText(const std::string& text, float size, float maxWidth, OverlayFontStyle style)
{
    std::vector<uint32_t> t = light::DecodeUtf8(SanitizeOverlayText(text));
    if (OverlayTextWidth(light::EncodeUtf8(t), size, style) <= maxWidth)
        return light::EncodeUtf8(t);
    while (!t.empty() && OverlayTextWidth(light::EncodeUtf8(t) + "...", size, style) > maxWidth)
        t.pop_back();
    while (!t.empty() && t.back() == ' ')
        t.pop_back();
    return t.empty() ? std::string() : light::EncodeUtf8(t) + "...";
}

void OverlayCanvas::Rect(const OverlayRect& r, float radius, OverlayColor top, OverlayColor bottom)
{
    OverlayCmd c;
    c.kind = OverlayCmd::Shape;
    c.layer = m_layer;
    c.rect = r;
    c.radius = radius;
    c.top = top;
    c.bottom = bottom;
    m_cmds.push_back(c);
}

void OverlayCanvas::Triangle(float x0, float y0, float x1, float y1, float x2, float y2, OverlayColor col)
{
    OverlayCmd c;
    c.kind = OverlayCmd::Triangle;
    c.layer = m_layer;
    const float t[6] = { x0, y0, x1, y1, x2, y2 };
    std::copy(t, t + 6, c.tri);
    c.rect = OverlayRect(std::min({ x0, x1, x2 }), std::min({ y0, y1, y2 }), 0, 0);
    c.rect.w = std::max({ x0, x1, x2 }) - c.rect.x;
    c.rect.h = std::max({ y0, y1, y2 }) - c.rect.y;
    c.top = c.bottom = col;
    m_cmds.push_back(c);
}

float OverlayCanvas::Text(float x, float y, float size, const std::string& text, OverlayColor top, OverlayColor bottom,
                          OverlayFontStyle style, OverlayAlign align)
{
    OverlayCmd c;
    c.kind = OverlayCmd::Text;
    c.layer = m_layer;
    c.text = SanitizeOverlayText(text);
    c.size = size;
    c.style = StyleFor(size, style);
    c.top = top;
    c.bottom = bottom;
    const float w = OverlayTextWidth(c.text, size, c.style);
    if (align == OverlayAlign::Center)
        x -= w * 0.5f;
    else if (align == OverlayAlign::Right)
        x -= w;
    c.rect = OverlayRect(x, y, w, size);
    if (!c.text.empty() && size > 0)
        m_cmds.push_back(c);
    return w;
}

void OverlayCanvas::Image(const OverlayRect& r, const std::string& glyph, OverlayColor tint)
{
    OverlayCmd c;
    c.kind = OverlayCmd::Image;
    c.layer = m_layer;
    c.rect = r;
    c.text = glyph;
    c.top = c.bottom = tint;
    m_cmds.push_back(c);
}

void OverlayCanvasRenderer::Draw(const PromptGlyphGl& gl, const std::vector<OverlayCmd>& cmds, const GlyphAtlas* atlas,
                                 int width, int height)
{
    if (!gl.PushAttrib || cmds.empty() || width <= 0 || height <= 0)
        return;
    const bool images = atlas && atlas->HasImage();
    int maxLayer = 0;
    for (const OverlayCmd& c : cmds)
        maxLayer = std::max(maxLayer, c.layer);
    gl.PushAttrib(kAllAttribBits);
    if (!m_font) {
        const OverlayFontAtlas& A = OverlayFont();
        m_font = Upload(gl, A.width, A.height, A.rgba.data());
    }
    if (images && !m_atlas)
        m_atlas = Upload(gl, atlas->Width(), atlas->Height(), atlas->rgba.data());
    gl.Viewport(0, 0, width, height);
    gl.MatrixMode(kProjection);
    gl.PushMatrix();
    gl.LoadIdentity();
    gl.Ortho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);
    gl.MatrixMode(kModelview);
    gl.PushMatrix();
    gl.LoadIdentity();
    for (unsigned cap : { kDepthTest, kCullFace, kAlphaTest, kLighting, kFog, kStencilTest, kScissorTest })
        gl.Disable(cap);
    gl.Enable(kBlend);
    gl.BlendFunc(kSrcAlpha, kOneMinusSrcAlpha);
    gl.TexEnvf(kTextureEnv, kTextureEnvMode, (float)kModulate);
    std::vector<Quad> quads;
    for (int layer = 0; layer <= maxLayer; layer++) {
        // Shapes and triangles, untextured.
        gl.Disable(kTexture2D);
        bool begun = false;
        for (const OverlayCmd& c : cmds) {
            if (c.layer != layer || (c.kind != OverlayCmd::Shape && c.kind != OverlayCmd::Triangle))
                continue;
            if (!begun) {
                gl.Begin(kTriangles);
                begun = true;
            }
            if (c.kind == OverlayCmd::Shape)
                Shape(gl, c);
            else {
                Color(gl, c.top);
                gl.Vertex2f(c.tri[0], c.tri[1]);
                gl.Vertex2f(c.tri[2], c.tri[3]);
                gl.Vertex2f(c.tri[4], c.tri[5]);
            }
        }
        if (begun) {
            gl.End();
            m_draws++;
        }
        // Text from the font atlas.
        quads.clear();
        for (const OverlayCmd& c : cmds)
            if (c.layer == layer && c.kind == OverlayCmd::Text && c.style != OverlayFontStyle::Light)
                TextQuads(c, &quads);
        gl.Enable(kTexture2D);
        if (!quads.empty()) {
            gl.BindTexture(kTexture2D, m_font);
            gl.Begin(kQuads);
            for (const Quad& q : quads)
                PutQuad(gl, q);
            gl.End();
            m_draws++;
        }
        // Light text: one batch per capital height (each its own small texture).
        std::vector<int> caps;
        for (const OverlayCmd& c : cmds)
            if (c.layer == layer && c.kind == OverlayCmd::Text && c.style == OverlayFontStyle::Light &&
                std::find(caps.begin(), caps.end(), light::CapPx(c.size)) == caps.end())
                caps.push_back(light::CapPx(c.size));
        for (int cap : caps) {
            const light::Atlas& A = LightAtlas(cap);
            unsigned tex = 0;
            for (const auto& e : m_light)
                if (e.first == cap)
                    tex = e.second;
            if (!tex) {
                std::vector<unsigned char> rgba(A.alpha.size() * 4, 255);
                for (size_t i = 0; i < A.alpha.size(); i++)
                    rgba[i * 4 + 3] = A.alpha[i];
                tex = Upload(gl, A.width, A.height, rgba.data());
                gl.TexParameteri(kTexture2D, kTexMinFilter, (int)kNearest);   // texel for pixel
                gl.TexParameteri(kTexture2D, kTexMagFilter, (int)kNearest);
                m_light.emplace_back(cap, tex);
            }
            quads.clear();
            for (const OverlayCmd& c : cmds)
                if (c.layer == layer && c.kind == OverlayCmd::Text && c.style == OverlayFontStyle::Light && light::CapPx(c.size) == cap)
                    LightQuads(c, A, &quads);
            if (quads.empty())
                continue;
            gl.BindTexture(kTexture2D, tex);
            gl.Begin(kQuads);
            for (const Quad& q : quads)
                PutQuad(gl, q);
            gl.End();
            m_draws++;
        }
        // Button images from the glyph atlas.
        if (!images)
            continue;
        quads.clear();
        for (const OverlayCmd& c : cmds) {
            if (c.layer != layer || c.kind != OverlayCmd::Image)
                continue;
            const GlyphAtlasRect* g = atlas->Find(c.text.c_str());
            if (!g)
                continue;
            Quad q;
            atlas->UV(*g, &q.u0, &q.v0, &q.u1, &q.v1);
            q.x0 = c.rect.x, q.y0 = c.rect.y, q.x1 = c.rect.Right(), q.y1 = c.rect.Bottom();
            q.top = q.bottom = c.top;
            quads.push_back(q);
        }
        if (!quads.empty()) {
            gl.BindTexture(kTexture2D, m_atlas);
            gl.Begin(kQuads);
            for (const Quad& q : quads)
                PutQuad(gl, q);
            gl.End();
            m_draws++;
        }
    }
    gl.PopMatrix();   // modelview
    gl.MatrixMode(kProjection);
    gl.PopMatrix();
    gl.PopAttrib();   // also the matrix mode, the texture binding, the enables and the current colour
}

} }
