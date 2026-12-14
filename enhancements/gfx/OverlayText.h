// A popup over the finished frame (the "Keep these settings?" prompt of game/DisplayConfirm.h), drawn before
// the frame is presented through the GL 1.x entry-point table of gfx/PromptGlyphDraw.h, every state it touches
// restored (glPushAttrib / glPopAttrib and the matrix stacks).
//
// Styled like the game's own dialogs ("Exit to Windows?"): the frame dimmed, a centred rounded box (royal-blue
// gradient, gold rim, dark edge) and the text in our bubble font (setup/BubbleFont.h: the menu letters as our
// own outlines, no game assets), each letter its dark outer shape under a gradient fill, with a soft shadow.
// Line 0 is the title (gold, large); with three or more lines the last one is the hint line (small, white);
// the lines between are body text (cream). The font has upper-case letters only (lower case is drawn upper).
//
// The two letter layers are rasterised once into one RGBA atlas (white, coverage as alpha: the outer shapes in
// the top half, the fills in the bottom half), uploaded once per GL context with glTexImage2D and drawn as
// tinted textured quads (GL_MODULATE). Everything scales with the drawable size. Layout is pure logic, so tests
// check it and record the GL calls.
#pragma once

#include "gfx/PromptGlyphDraw.h"

#include <string>
#include <vector>

namespace pmr { namespace enh {

// The bubble font atlas (built on first use; the same for every context).
struct OverlayFontAtlas
{
    struct Cell
    {
        int x = 0, y = 0, w = 0, h = 0;   // the outer-layer cell in atlas pixels (the fill cell is fillOffsetY lower)
        bool valid = false;
    };
    int width = 0, height = 0;            // powers of two
    float scale = 0;                      // atlas pixels per font unit
    int pad = 0;                          // empty pixels around each letter
    int fillOffsetY = 0;
    Cell cells[128];
    std::vector<unsigned char> rgba;      // width x height, rows top first
    // The cell drawn for `ch` (lower case as upper case, unknown characters as '?'); nullptr for a space.
    const Cell* Find(char ch) const;
};
const OverlayFontAtlas& OverlayFont();

// One textured quad: screen rectangle (drawable pixels, origin top-left), atlas UVs, the colour of its top and
// bottom edge (RGBA; the fill gradient is made of three bands of quads).
struct OverlayQuad
{
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    unsigned char top[4] = {}, bottom[4] = {};
};

struct OverlayLayout
{
    float boxX = 0, boxY = 0, boxW = 0, boxH = 0, radius = 0;
    float unit = 0;                        // title pixels per font unit
    float lineY[8] = {};                   // top of each line's letters (first 8 lines)
    float lineW[8] = {};                   // width of each line's text
    std::vector<OverlayQuad> shadow, edge, fill;   // drawn in this order (outer, outer, fill layer)
};
OverlayLayout LayoutOverlayText(const std::vector<std::string>& lines, int width, int height);

class OverlayTextRenderer
{
public:
    // Draws the dimmed frame, the box and `lines` (nothing for no lines or an empty drawable).
    void Draw(const PromptGlyphGl& gl, const std::vector<std::string>& lines, int width, int height);
    // The GL context went away (window re-created): upload again next time.
    void Reset() { m_texture = 0; }
    unsigned Texture() const { return m_texture; }

private:
    unsigned m_texture = 0;
};

} }
