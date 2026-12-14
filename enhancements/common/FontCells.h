// The bitmap fonts' character sets and glyph-cell layout, shared by the runtime (game/Language.h,
// hook FontManager::Add) and the importer's font-sheet converter (content/convert/Language.h).
//
// PC Gfx::FontManager::Add (0x004BE030; PSP the same function) builds a font from a texture of
// fixed-size cells: glyph 0 is empty, glyph n (n >= 1) is character `chars[n - 1]` of the style's
// character set, laid out left to right in reading order, a row ending where the next cell would
// pass the texture's right edge. The PC sets (English, the only one the interface uses) have no
// accented letters; the PSP sets are the same strings with the accented letters appended (styles
// 0 and 1), and the PSP's font sheets are 512 wide so that they fit. Character codes are the
// game's 8-bit text (Windows-1252 / Latin-1 for the PSP languages).
#pragma once

#include <cstdint>
#include <cstring>

namespace pmr { namespace enh { namespace fontcells {

// Styles (FontManager::Style): 0 mixed case, 1 capitals + digits + prompt cells, 2 mixed case
// without digits, 3 capitals without digits, 4 digits.
const int kStyleCount = 5;

inline const char* EnglishCharset(int style)
{
    static const char* const kSets[kStyleCount] = {
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'^_{}<>[]@\\",
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?;:+-*/=%\"'()@#$^{}",
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?abcdefghijklmnopqrstuvwxyz;:+-*/=%\"()&#'",
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ.,!?:-'/%\";+=()&#",
        "0123456789.:/+x-",
    };
    return style >= 0 && style < kStyleCount ? kSets[style] : kSets[0];
}

// The letters the PSP sets append (after two blank cells in style 0), in cell order.
inline const char* PspAccents(int style)
{
    if (style == 0)
        return "  \xC0\xC4\xC1\xC8\xC9\xCA\xCC\xCD\xCE\xD2\xD6\xD3\xD4\xDC\xDA\xDB\xD1"
               "\xE0\xE4\xE1\xE8\xE9\xEA\xEC\xED\xEE\xF2\xF6\xF3\xF4\xFC\xFA\xFB\xF1\xBF\xA1\xBA\xDF\xC7\xE7\xC2\xE2";
    if (style == 1)
        return "\xC0\xC4\xC1\xC8\xC9\xCA\xCC\xCD\xCE\xD2\xD6\xD3\xD4\xDC\xDA\xDB\xD1\xBF\xA1\xBA\xDF\xC7\xC2";
    return "";
}

// A character the fonts cannot draw -> its plain-letter stand-in (0 = none), e.g. 0xE9 'e' -> 'e'.
inline char PlainLetter(uint8_t c)
{
    static const char kLatin1[0x40 + 1] =   // 0xC0 .. 0xFF
        "AAAAAAACEEEEIIII" "DNOOOOOxOUUUUYPs" "aaaaaaaceeeeiiii" "dnooooo/ouuuuypy";
    if (c >= 0xC0)
        return kLatin1[c - 0xC0];
    switch (c) {
    case 0xBF: return '?';   // inverted question mark
    case 0xA1: return '!';
    case 0xBA: case 0xB0: return 'o';
    case 0xA0: return ' ';
    case 0x92: case 0x91: return '\'';
    case 0x93: case 0x94: return '"';
    default: return 0;
    }
}

// Upper-case partner of a Latin-1 lower-case letter (0xE0..0xFE but 0xF7), else the character itself.
inline uint8_t UpperLatin1(uint8_t c)
{
    if (c >= 'a' && c <= 'z')
        return (uint8_t)(c - 0x20);
    if (c >= 0xE0 && c != 0xF7 && c != 0xFF)
        return (uint8_t)(c - 0x20);
    return c;
}

struct GlyphCell
{
    float u0, v0, u1, v1;   // texture coordinates, as Gfx::FontGlyph m_uv0 / m_uv1
};

// The texture rectangle of glyph `n` (1-based) of a font of `charW` x `charH` cells (glyph width
// `glyphW`) on a `texW` x `texH` texture, computed exactly as FontManager::Add does (float steps).
inline GlyphCell GlyphAt(int n, int texW, int texH, float charW, float charH, float glyphW)
{
    float invW = 1.0f / (float)texW;
    float stepX = charW * invW, stepY = charH / (float)texH;
    float sizeX = invW * glyphW, sizeY = (charH - 1.0f) / (float)texH;
    float cx = 0.0f, cy = 0.0f;
    GlyphCell g = { 0, 0, 0, 0 };
    for (int i = 1; i <= n; i++) {
        g.u0 = cx;
        g.v0 = cy;
        cx += stepX;
        if (cx > 1.0f) {
            cx = 0.0f;
            cy += stepY;
            g.u0 = cx;
            g.v0 = cy;
            cx = stepX;
        }
    }
    g.u1 = g.u0 + sizeX;
    g.v1 = g.v0 + sizeY;
    return g;
}

// True when `count` glyphs fit on the texture (the last one ends inside it).
inline bool GlyphsFit(int count, int texW, int texH, float charW, float charH, float glyphW)
{
    if (count <= 0 || texW <= 0 || texH <= 0 || charW <= 0.0f || charH <= 0.0f)
        return false;
    return GlyphAt(count, texW, texH, charW, charH, glyphW).v1 <= 1.0f;
}

// Pixel origin of glyph n's cell (the top-left of its charW x charH cell).
inline void CellOrigin(int n, int texW, int texH, float charW, float charH, int* x, int* y)
{
    GlyphCell g = GlyphAt(n, texW, texH, charW, charH, charW);
    *x = (int)(g.u0 * (float)texW + 0.5f);
    *y = (int)(g.v0 * (float)texH + 0.5f);
}

} } }
