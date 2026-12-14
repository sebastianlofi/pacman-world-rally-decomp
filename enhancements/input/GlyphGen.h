// Generated button glyphs: built once at import time from the player's own data and
// written to UserDataPath()/glyphs/. Nothing of the game is shipped; this file only holds the rules.
//
// Sources (input/GLYPHS.md):
//   PC Intrface.xpc   Menu_control_button_X_PS2-nm-nc / _Sq_PS2-nm-nc (32x32), _R1_PS2-nm (64x32):
//                     dark glossy buttons with a coloured symbol, a dark pill with "R1"
//   PC gShared.xpc    font_32x32_Paccb_PC-nm-nc: the prompt font, 8 x 8 cells of 32x32; its
//                     letters and digits label the glyphs, cells '{' / '}' are the Enter / Esc caps
//   PSP Kart.xpp      Menu_control_button_X_PSP-nm / _Cir_PSP-nm / _tri_PSP-nm (optional: only when
//                     the player imported a PSP image)
//
// Method: each source button is split into its shape (outline, fill, shading) and its symbol
// (ExtractShape: pixels that differ from the shading of their row, grown by a pixel for the
// symbol's own outline, are filled back by harmonic interpolation from the body around them).
// A new symbol is drawn into the clean shape in the style of the old one (its colour, outline and
// stroke width): letters and digits in the game's font, shapes (circle, triangle, arrows, the
// View / Menu icons) as anti-aliased outlines. Per family (Glyphs.h GlyphFamilyKey):
//   xbox    the game's dark button, A / B / X / Y letters green / red / blue / yellow
//   switch, steam  grey buttons (the game's shading), white letters
//   gc      grey buttons, A green, B red, X / Y white
//   ps      the game's own shapes: Cross / Square (PC), Circle / Triangle (PSP when imported, all
//           four then in the PSP style; otherwise drawn in the PS2 colours on the PC button)
//   shoulders and triggers on the R1 pill (LB RB LT RT, L1 R1 L2 R2, L R ZL ZR ...), system
//   buttons as icons (View, Menu, + / -) or pills with their name, sticks and stick clicks,
//   D-pad directions (pad_), and one key cap per bindable key (kb_; the original Enter / Esc caps
//   for RETURN / ESCAPE, arrows as symbols, numpad keys and left / right modifiers tagged).
// Output: <name>.png per glyph (RGBA, straight alpha), atlas.png + atlas.ini (name = x, y, w, h),
// glyphs.ini (generator version, sources). Glyph names = Glyphs.h PadGlyphName / KeyGlyphName
// without the "glyphs/" prefix.
#pragma once

#include "content/Texture.h"
#include "input/ControllerFamily.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace glyphgen {

using content::Image;

const int kGeneratorVersion = 1;

struct Rgb
{
    uint8_t r = 0, g = 0, b = 0;
    Rgb() {}
    Rgb(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}
};

// Texture names of the sources.
extern const char* const kTexCross;
extern const char* const kTexSquare;
extern const char* const kTexR1;
extern const char* const kTexFont;
extern const char* const kTexPspCross;
extern const char* const kTexPspCircle;
extern const char* const kTexPspTriangle;

struct Sources
{
    Image cross, square, r1;                  // PC Intrface.xpc
    Image font;                               // PC gShared.xpc prompt font sheet
    Image pspCross, pspCircle, pspTriangle;   // PSP Kart.xpp (optional)
    bool HasPc() const;
    bool HasPsp() const;
};

// Reads the PC packs from `pcGameDir` (Intrface.xpc, gShared.xpc, any case) and, if not empty,
// the PSP's Kart.xpp. False with a reason when a PC image is missing; a missing or unreadable PSP
// pack only leaves the PSP images empty.
bool LoadSources(const std::string& pcGameDir, const std::string& pspKartPack, Sources* out, std::string* error);

// ---- image operations (exposed for the tests) ---------------------------------------------------

struct RectI
{
    int x = 0, y = 0, w = 0, h = 0;
};

// A button split into its shape and its symbol.
struct ButtonShape
{
    Image body;                   // the button with the symbol removed (same size and alpha)
    std::vector<float> symbol;    // 0..1 per pixel: how much the pixel belonged to the symbol
    Rgb symbolColour;             // the symbol's main colour
    Rgb symbolEdge;               // the colour of the symbol's outline (dark), or the body's darkest
    Rgb rimColour;                // the shape's own outline
    float stroke = 2.0f;          // stroke width of the symbol in pixels
    int rim = 2;                  // outline band left untouched
    RectI inner;                  // the area inside the outline band
    float bodyLum = 0.0f;         // mean brightness (0..255) of the body inside the band
    int symbolPixels = 0;
};
// `protect`: width of the outline band that is never taken for the symbol (0 = a sixteenth of the
// size; the key caps' frame needs 5).
ButtonShape ExtractShape(const Image& button, int protect = 0);

// The button's body shading moved to another colour (dark stays dark, the gloss stays light).
Image TintBody(const ButtonShape& s, Rgb target);
// Stretches a shape horizontally to `w` by repeating its middle column (pills, key caps).
Image StretchWidth(const Image& img, uint32_t w);

// The game's prompt font: kFontCharset in cells of 32x32, 8 per row on the 256-wide PC sheet.
extern const char* const kFontCharset;
class GameFont
{
public:
    explicit GameFont(const Image& sheet);
    bool Valid() const { return m_valid; }
    // Characters the font draws (letters are upper-cased; '@#$^' are marks, not text). Others
    // ([ ] \ ` < > _ & ~) are drawn from a small built-in outline so every key has a label.
    bool Has(char c) const;
    float Measure(const std::string& text, float height) const;
    // Text centred at (cx, cy), cap height `height` (shrunk to fit `maxW`), letters in `fill`
    // with the font's own outline in `edge`.
    void Draw(Image& dst, const std::string& text, float cx, float cy, float height, float maxW, Rgb fill, Rgb edge) const;
    // The original cell of a character (the Enter / Esc caps are '{' / '}').
    Image Cell(char c) const;

private:
    struct Glyph
    {
        std::vector<float> alpha, fill;   // 32x32 coverage: whole glyph, inside its outline
        int x0 = 0, x1 = 0;               // used columns
        bool valid = false;
    };
    const Glyph* Find(char c) const;
    Glyph m_glyphs[128];
    Image m_sheet;
    int m_capTop = 3, m_capBottom = 28;
    bool m_valid = false;
};

// ---- the glyph set ----------------------------------------------------------------------------

struct GlyphImage
{
    std::string name;   // without "glyphs/": "xbox_A", "kb_ESCAPE", "pad_DpadUp"
    Image image;
};
// Every glyph the sources allow (the PSP faces only when the PSP images are there).
std::vector<GlyphImage> GenerateGlyphs(const Sources& src);
// The names GenerateGlyphs makes from complete PC sources (PSP or not: the same names).
std::vector<std::string> GlyphNames();

struct AtlasEntry
{
    std::string name;
    int x = 0, y = 0, w = 0, h = 0;
};
struct Atlas
{
    Image image;
    std::vector<AtlasEntry> entries;
};
// Shelf packing, `padding` transparent pixels between glyphs; width a power of two.
Atlas BuildAtlas(const std::vector<GlyphImage>& glyphs, int padding = 1);

struct GenerateReport
{
    int glyphs = 0;
    bool psp = false;
    std::string outDir;
};
// The importer's step: LoadSources, GenerateGlyphs, then <outDir>/<name>.png, atlas.png,
// atlas.ini and glyphs.ini, written to "<outDir>.partial" and renamed when complete.
bool GenerateGlyphFolder(const std::string& pcGameDir, const std::string& pspKartPack, const std::string& outDir,
                         GenerateReport* report, std::string* error);
// The same from already loaded sources (tests).
bool WriteGlyphFolder(const Sources& src, const std::string& outDir, GenerateReport* report, std::string* error);

} } }
