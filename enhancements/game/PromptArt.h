// glyph-resolve (hooks/15-glyph-resolve.patch): the button prompts in the game's text, '{' (confirm)
// and '}' (back), shown for the player's own device and bindings.
//
// All text goes through Gfx::Text::Print (0x004B76A0 / 0x004B7710 / 0x004B7780), which ends in
// Print_ (0x004B6C30, glyph quads) or PrintBlt_ (0x004B6760, bitmap fonts); GetPrintSize_
// (0x004B6A20) measures. The hooks:
//   1. Resolve() at the start of all three: a placeholder whose prompt keeps the original art (RETURN /
//      ESCAPE on the keyboard) stays; one with a generated glyph in the loaded atlas stays when the
//      caller can draw images (Print_ with an unrotated box: `keepArt`); every other one becomes the
//      label text (input/PromptText.h ExpandPrompts: "Press { to" -> "Press SPACE to"). Measuring and
//      printing resolve the same way, so layouts stay consistent.
//   2. Print_ notes the quad of every placeholder it keeps for an image (HasArt) and, after the line /
//      block alignment, hands its final cell to Queue() and collapses the font's quad.
//   3. The platform draws the queued images over the frame before presenting it (Take(),
//      gfx/PromptGlyphDraw.h), from the atlas texture (input/GlyphAtlas.h).
// The prompts shown are player 1's (the player who drives the menus in the original).
#pragma once

#include "input/GlyphAtlas.h"
#include "input/PromptText.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh {

// One image to draw: a rectangle in drawable pixels (origin top-left) and its atlas UVs.
struct PromptArtQuad
{
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
};

class PromptArt
{
public:
    // The loaded atlas (null = none) and whether the platform can draw it this session.
    void SetAtlas(const GlyphAtlas* atlas) { m_atlas = atlas; }
    void SetDrawerReady(bool ready) { m_drawer = ready; }
    bool CanDraw() const { return m_drawer && m_atlas && m_atlas->HasImage(); }

    // The atlas entry a placeholder shows as an image for these prompts; null = text or original art.
    const GlyphAtlasRect* ArtFor(unsigned c, const PromptGlyphs& g) const;
    bool HasArt(unsigned c, const PromptGlyphs& g) const { return CanDraw() && ArtFor(c, g) != nullptr; }

    // `text` (8-bit, or UTF-16 when `wide`) with the placeholders resolved as described above;
    // `text` itself when nothing changes, else an internal buffer valid until the next call.
    const void* Resolve(const void* text, bool wide, bool keepArt, const PromptGlyphs& g);

    // A placeholder's final cell {x0, y0, x1, y1} in the view's logical units and the view's
    // logical -> pixel transform (pixel = logical * scale + origin). The image keeps its aspect: as
    // tall as the cell, at most twice as wide, centred on the cell.
    void Queue(unsigned c, const PromptGlyphs& g, const float cell[4], float scaleX, float scaleY, float originX,
               float originY);
    // This frame's images (the queue is emptied).
    std::vector<PromptArtQuad> Take();
    size_t Pending() const { return m_queue.size(); }

private:
    template <typename Ch> const void* ResolveT(const Ch* text, bool keepArt, const PromptGlyphs& g, std::basic_string<Ch>& buf);

    const GlyphAtlas* m_atlas = nullptr;
    bool m_drawer = false;
    std::string m_narrow;
    std::u16string m_wide;
    std::vector<PromptArtQuad> m_queue;
};

} }
