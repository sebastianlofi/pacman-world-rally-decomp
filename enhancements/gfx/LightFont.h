// The light weight of our overlay face, for small text: the Controls screen's table, device
// card, status line and prompt bar, and the controller cards (game/ControlsScreen.h, game/PadJoin.h). The heavy bubble
// face (setup/BubbleFont.h) stays for titles; at table size its thick outlines close the counters up.
//
// The letters are our own single-line skeletons (no downloaded font, no game asset): straight strokes and elliptic
// arcs on a grid where a capital is 100 units tall (y down: 0 = cap top, 100 = baseline), drawn with one round pen
// (round ends and joins, the bubble face's soft character) and a little more letter spacing than the heavy face.
// Upper case like the game's menus (lower case input is drawn upper case), digits, the heavy face's punctuation and
// the accented capitals French, German, Italian and Spanish need (also lower case input: e -> E-acute etc.),
// plus the Spanish inverted marks. Text is UTF-8.
//
// Rasterised per pixel size (not scaled from one big atlas): for a capital height of `cap` whole pixels each glyph's
// coverage is the distance from the pixel centre to the skeleton against half the pen width; a capital's ink spans
// exactly `cap` rows. Hinted: the skeleton's points, arc extremes and dots are moved to the pen's pixel grid so stems,
// bars and gaps are whole pixels, and accents are placed in pixels with a clear row above the letter. The pen is
// StrokePx(cap) wide: 12 % of the capital height, never under 1.15 px, whole pixels from 1.5 up. Dots are discs at
// least 1.6 pens wide.
// Bit-identical everywhere: the rasteriser is integer arithmetic only (fixed point, a sine table, an integer square
// root; no float maths, no libm), and each glyph's geometry is computed once relative to its origin, so every CPU and
// compiler gives the same pixels. The tests pin a hash of every glyph at every size 6..48.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace light {

// One code point per element (invalid bytes become '?').
std::vector<uint32_t> DecodeUtf8(const std::string& s);
std::string EncodeUtf8(const std::vector<uint32_t>& cps);
// The code point the face draws for `cp` (lower case to upper case, ';' stays): 0 when it has no glyph.
uint32_t Canonical(uint32_t cp);
// The unaccented capital for an accented one ('E' for E-acute), else `cp` (the heavy face draws that).
uint32_t BaseLetter(uint32_t cp);
// Every code point the face has a glyph for (space excluded), in a fixed order.
const std::vector<uint32_t>& CodePoints();

float StrokePx(float capPx);
// Advance of `cp` at capital height `capPx` (whole pixels: the size the text is drawn at, rounded), letter spacing
// included; unknown characters as '?', a space 0.42 caps.
float AdvancePx(uint32_t cp, int capPx);
float WidthPx(const std::string& utf8, int capPx);
// The size text of capital height `sizePx` is drawn at (whole pixels, at least 6: below that the letters run
// together; at most 128, which keeps the fixed-point maths inside 64 bits).
int CapPx(float sizePx);

// All glyphs at one capital height, coverage (0..255) in one image.
struct Atlas
{
    struct Cell
    {
        int x = 0, y = 0, w = 0, h = 0;   // in the image
        int originX = 0, originY = 0;     // the pixel of the glyph's left edge / cap top inside the cell
        bool inked = false;
    };
    int cap = 0;
    int width = 0, height = 0;            // powers of two
    std::vector<uint32_t> cps;
    std::vector<Cell> cells;              // parallel to cps
    std::vector<unsigned char> alpha;     // width x height
    const Cell* Find(uint32_t cp) const;  // canonical code point, nullptr if none
};
Atlas BuildAtlas(int capPx);

// One glyph rasterised alone (tests, metrics): w x h coverage, the cap top at row `originY`, the left edge at column
// `originX`.
struct Bitmap
{
    int w = 0, h = 0, originX = 0, originY = 0;
    std::vector<float> cov;
};
Bitmap Rasterize(uint32_t cp, int capPx);

} } }
