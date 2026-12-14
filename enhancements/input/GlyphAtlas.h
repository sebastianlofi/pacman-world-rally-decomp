// The generated button glyphs as one texture: <user data>/glyphs/atlas.png + atlas.ini, written by
// the importer (input/GlyphGen.h WriteGlyphFolder). atlas.ini:
//   [Atlas]  Width = <px>, Height = <px>, Count = <n>
//   [Glyphs] <name> = x, y, w, h        (name as in input/Glyphs.h without "glyphs/": xbox_A, kb_SPACE)
// The image is RGBA8 with straight alpha, rows top-down. Parsing is here (pmr_enh_core); reading the
// PNG needs the content library's inflater: LoadGlyphAtlas (input/GlyphAtlasLoad.h, pmr_enh_glyphgen).
// The renderer side is game/PromptArt.h (which glyph goes where) and gfx/PromptGlyphDraw.h (drawing).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh {

class Ini;

struct GlyphAtlasRect
{
    int x = 0, y = 0, w = 0, h = 0;   // pixels in the atlas image
};

class GlyphAtlas
{
public:
    // From atlas.ini's contents. False (and empty) when the size is missing or an entry lies outside.
    bool Parse(const Ini& ini);
    // `name` with or without the "glyphs/" prefix; null when the atlas has no such glyph.
    const GlyphAtlasRect* Find(const char* name) const;
    // Texture coordinates of a glyph (0..1, v down like the image rows).
    void UV(const GlyphAtlasRect& r, float* u0, float* v0, float* u1, float* v1) const;

    int Width() const { return m_width; }
    int Height() const { return m_height; }
    size_t Count() const { return m_names.size(); }
    bool Empty() const { return m_names.empty(); }
    void Clear();

    // The image (Width() x Height() x 4 bytes) once loaded; empty when only the ini was parsed.
    std::vector<uint8_t> rgba;
    bool HasImage() const { return !rgba.empty() && rgba.size() == (size_t)m_width * (size_t)m_height * 4; }

private:
    int m_width = 0, m_height = 0;
    std::vector<std::string> m_names;   // sorted
    std::vector<GlyphAtlasRect> m_rects;
};

} }
