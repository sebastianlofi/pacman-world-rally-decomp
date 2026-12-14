#include "input/GlyphAtlasLoad.h"
#include "common/Ini.h"
#include "content/Bytes.h"
#include "content/Texture.h"

namespace pmr { namespace enh {

bool LoadGlyphAtlas(const std::string& dir, GlyphAtlas* atlas, std::string* error)
{
    auto fail = [&](const char* what) {
        atlas->Clear();
        if (error)
            *error = std::string(what) + " (" + dir + ")";
        return false;
    };
    Ini ini;
    if (!ini.Load(dir + "/atlas.ini"))
        return fail("no atlas.ini");
    if (!atlas->Parse(ini))
        return fail("atlas.ini is not a glyph atlas");
    content::Bytes png;
    if (!content::ReadFileBytes(dir + "/atlas.png", png))
        return fail("no atlas.png");
    content::Image img;
    if (!content::DecodePng(png.data(), png.size(), &img))
        return fail("atlas.png could not be read");
    if ((int)img.w != atlas->Width() || (int)img.h != atlas->Height())
        return fail("atlas.png and atlas.ini disagree on the size");
    atlas->rgba.assign(img.rgba.begin(), img.rgba.end());
    return true;
}

} }
