// Full-screen overlay drawing for our own screens (the Controls screen, game/ControlsScreen.h, and the controller
// toasts, game/PadJoin.h): a display list of rounded rectangles, triangles, text in our bubble font
// (gfx/OverlayText.h) and generated button images (input/GlyphAtlas.h), drawn over the finished frame before it is
// presented, like the "Keep these settings?" popup.
//
// The canvas is pure logic: the screens build their list in drawable pixels (origin top-left) and tests check the
// rectangles; OverlayCanvasRenderer draws it through the GL 1.x table of gfx/PromptGlyphDraw.h with every state it
// touches restored (glPushAttrib / glPopAttrib and the matrix stacks).
//
// Drawing order: by layer (SetLayer; a modal card is layer 1 and covers what is below it), inside a layer the shapes,
// then the text, then the images. Text is UTF-8, drawn upper case (the faces have no lower case), in three styles:
// Outlined (the heavy bubble face: the game's dark outline under a gradient fill, with a soft shadow: titles), Plain
// (the heavy face's outer shape in one colour) and Light (gfx/LightFont.h: the thin face for small text, rasterised at
// the pixel size drawn, its letters on whole pixels). `size` is the height of a capital letter in pixels.
// SetLightBelow(px): Plain text smaller than that is drawn Light; the screens set it to 10 design units, so their
// tables, cards, hints and prompt bars are light and titles and player names heavy. TextWidth / Fit measure with the
// same rule. Characters neither face has are left out of the text (SanitizeOverlayText), so a controller's name never
// shows '?' boxes; the heavy face draws an accented capital as its plain letter.
#pragma once

#include "gfx/PromptGlyphDraw.h"
#include "input/GlyphAtlas.h"

#include <string>
#include <utility>
#include <vector>

namespace pmr { namespace enh {

struct OverlayColor
{
    unsigned char r = 255, g = 255, b = 255, a = 255;
    OverlayColor() = default;
    OverlayColor(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_ = 255) : r(r_), g(g_), b(b_), a(a_) {}
    OverlayColor WithAlpha(unsigned char alpha) const { return OverlayColor(r, g, b, alpha); }
};

enum class OverlayFontStyle { Outlined, Plain, Light };
enum class OverlayAlign { Left, Center, Right };

struct OverlayRect
{
    float x = 0, y = 0, w = 0, h = 0;
    OverlayRect() = default;
    OverlayRect(float x_, float y_, float w_, float h_) : x(x_), y(y_), w(w_), h(h_) {}
    float Right() const { return x + w; }
    float Bottom() const { return y + h; }
    bool Contains(const OverlayRect& o, float eps = 0.01f) const
    {
        return o.x >= x - eps && o.y >= y - eps && o.Right() <= Right() + eps && o.Bottom() <= Bottom() + eps;
    }
};

struct OverlayCmd
{
    enum Kind { Shape, Triangle, Text, Image };
    Kind kind = Shape;
    int layer = 0;
    OverlayRect rect;              // Shape / Image: the rectangle; Text: the text's box (ink top to baseline)
    float radius = 0;              // Shape: corner radius
    float tri[6] = {};             // Triangle: three points
    OverlayColor top, bottom;      // Shape: vertical gradient; Triangle / Image: `top` (an image's tint); Text: fill
    std::string text;              // Text: the (sanitised, upper case) text; Image: the glyph name ("xbox_A")
    float size = 0;                // Text: capital height in pixels
    OverlayFontStyle style = OverlayFontStyle::Plain;
};

// Text as the overlay draws it (UTF-8): upper case, only characters one of the faces has (and spaces; runs of spaces
// kept), '_' as a space.
std::string SanitizeOverlayText(const std::string& text);
// Width of `text` (sanitised) at capital height `size` in a style (Outlined and Plain measure alike).
float OverlayTextWidth(const std::string& text, float size, OverlayFontStyle style = OverlayFontStyle::Plain);
// `text` cut to `maxWidth` with "..." at the end when it does not fit.
std::string FitOverlayText(const std::string& text, float size, float maxWidth, OverlayFontStyle style = OverlayFontStyle::Plain);

class OverlayCanvas
{
public:
    void Clear() { m_cmds.clear(); m_layer = 0; }
    void SetLayer(int layer) { m_layer = layer; }
    // Plain text with a capital height below `px` is drawn Light (0 = never).
    void SetLightBelow(float px) { m_lightBelow = px; }
    OverlayFontStyle StyleFor(float size, OverlayFontStyle style) const
    {
        return style == OverlayFontStyle::Plain && size < m_lightBelow ? OverlayFontStyle::Light : style;
    }
    // Measuring and fitting Plain text as Text() will draw it.
    float TextWidth(const std::string& text, float size) const { return OverlayTextWidth(text, size, StyleFor(size, OverlayFontStyle::Plain)); }
    std::string Fit(const std::string& text, float size, float maxWidth) const
    {
        return FitOverlayText(text, size, maxWidth, StyleFor(size, OverlayFontStyle::Plain));
    }
    void Rect(const OverlayRect& r, float radius, OverlayColor top, OverlayColor bottom);
    void Rect(const OverlayRect& r, float radius, OverlayColor c) { Rect(r, radius, c, c); }
    void Triangle(float x0, float y0, float x1, float y1, float x2, float y2, OverlayColor c);
    // Text with its capital letters' top at `y`; `x` is the left edge, the centre or the right edge (align). Returns the
    // width drawn.
    float Text(float x, float y, float size, const std::string& text, OverlayColor top, OverlayColor bottom,
               OverlayFontStyle style, OverlayAlign align = OverlayAlign::Left);
    float Text(float x, float y, float size, const std::string& text, OverlayColor c, OverlayAlign align = OverlayAlign::Left)
    {
        return Text(x, y, size, text, c, c, OverlayFontStyle::Plain, align);
    }
    void Image(const OverlayRect& r, const std::string& glyph, OverlayColor tint = OverlayColor());
    const std::vector<OverlayCmd>& Commands() const { return m_cmds; }

private:
    std::vector<OverlayCmd> m_cmds;
    int m_layer = 0;
    float m_lightBelow = 0;
};

class OverlayCanvasRenderer
{
public:
    // Draws the list over the frame. Images need `atlas` with its image (else they are skipped: the screens draw a
    // text key cap instead when the atlas has no such glyph, see Has()).
    void Draw(const PromptGlyphGl& gl, const std::vector<OverlayCmd>& cmds, const GlyphAtlas* atlas, int width, int height);
    void Reset()   // the GL context went away: upload again next time
    {
        m_font = m_atlas = 0;
        m_light.clear();
    }
    unsigned FontTexture() const { return m_font; }
    unsigned AtlasTexture() const { return m_atlas; }
    unsigned long long Draws() const { return m_draws; }   // Begin / End pairs issued (developer log)

private:
    unsigned m_font = 0, m_atlas = 0;
    std::vector<std::pair<int, unsigned>> m_light;   // the light face's texture per capital height in pixels
    unsigned long long m_draws = 0;
};

} }
