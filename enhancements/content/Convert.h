// PSP -> PC pack conversion, texture stage (the first converter stage).
//
// Converts every texture of a PSP pack to a PC texture: the PSP {CLUT*, pixels*} record pointer
// (descriptor word a, relocated) becomes a PC pixel pointer (word b, relocated), the pixels are
// decoded (CLUT, swizzle) and appended to the data section as PC format 0xA0 (RGBA8). Where the
// player's PC packs hold a texture of the same name, its PC data (DXT or RGBA, PC resolution) is
// used instead (principle 4 of content/README.md). The container becomes a PC container
// (version 0x10B, 0x78-byte headers).
//
// This stage alone does not give a pack the PC game can load: models, collision and sound still
// have the PSP layout (FORMATS.md, "PSP and PC course packs compared"). It is the stage the
// oracle checks: a converted PSP course compared with the same course's PC pack by texture name.
#pragma once

#include "content/Pack.h"

#include <map>
#include <set>
#include <string>

namespace pmr { namespace enh { namespace content {

struct ConvertReport
{
    unsigned converted = 0;     // decoded PSP textures written as RGBA
    unsigned fromPc = 0;        // taken from the player's PC packs by name
    unsigned failed = 0;
    unsigned relocsMoved = 0;
};

// Name -> PC texture data (format, mips, size and the raw bytes), from the player's PC packs.
class TextureLibrary
{
public:
    struct Item
    {
        TexDesc desc;
        Bytes data;
    };
    // Adds every texture of a PC pack whose name is in `wanted` (all if null; first one wins for
    // duplicate names).
    void AddPcPack(const PackFile& pc, const std::set<std::string>* wanted = nullptr);
    const Item* Find(const std::string& name) const;
    size_t Size() const { return m_items.size(); }
private:
    std::map<std::string, Item> m_items;
};

bool ConvertPackTexturesToPc(const PackFile& psp, PackFile& pc, ConvertReport* report = nullptr, std::string* error = nullptr,
    const TextureLibrary* preferPc = nullptr);

// PSP entry header (0x20 words) -> PC entry header (0x1E words): drops the localisation words.
std::vector<uint32_t> PspHeaderToPc(const std::vector<uint32_t>& h);

} } }
