// Loads the generated glyph atlas (input/GlyphAtlas.h) from a glyph folder: atlas.ini + atlas.png.
// In pmr_enh_glyphgen (it needs the content library's PNG reader).
#pragma once

#include "input/GlyphAtlas.h"

#include <string>

namespace pmr { namespace enh {

// `dir` = <user data>/glyphs. False (atlas cleared, `error` set) when either file is missing or
// damaged, or the image size differs from atlas.ini's.
bool LoadGlyphAtlas(const std::string& dir, GlyphAtlas* atlas, std::string* error);

} }
