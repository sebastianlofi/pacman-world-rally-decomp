// The game's pack files (.xpc PC, .xpp PSP, .xgc GameCube, .xps PS2, .xdx Xbox): reader and
// writer. Structure only; FORMATS.md has the layout with the code addresses it comes from
// (PSP DataPack_Base::LoadFile / LoadDataPack = PC 0x004A3FB0 / 0x004A3AC0).
//
// A pack file is a container of "data packs" (entries). Each entry has a header, an optional
// sound block, three tables of 8-byte records (texture fixups, shader links, sound-handle
// fixups), the data section (all engine structures, pointers stored as data-relative offsets),
// pointer fixups and a relocation list. Parse() keeps every byte (padding included), so Write()
// of an unchanged pack gives the identical file. Changing tables or data and writing recomputes
// all counts, sizes and offsets.
#pragma once

#include "content/Bytes.h"

#include <string>
#include <vector>

namespace pmr { namespace enh { namespace content {

enum class PackPlatform { Unknown, PC, PSP, GameCube, PS2, Xbox };
const char* PackPlatformName(PackPlatform p);
// From the file extension (.xpc / .xpp / .xgc / .xps / .xdx), else from the bytes.
PackPlatform DetectPackPlatform(const std::string& fileName, const Bytes& data);

// Word indices of the entry header (u32 words). The PSP header has two more words
// (localisation table) before the pack slots, so it is 0x80 bytes instead of 0x78.
enum PackHeaderWord
{
    kH_DataSize = 0,        // data section bytes
    kH_SoundSize = 1,       // sound data bytes (after the sound relocation table)
    kH_SoundRelocs = 2,     // sound relocation count (u32 each)
    kH_Relocs = 3,          // relocation count (u32 data offsets)
    kH_TexFixups = 4,       // texture fixups {u32 data offset, u32 texture ref}
    kH_TexCount = 5,        // texture descriptors (0x40 bytes each)
    kH_TexTable = 6,        // texture descriptor table, data offset
    kH_HandleFixups = 7,    // sound-handle fixups {u32 data offset, u32 handle ref}
    kH_SoundCount = 8,      // sound descriptors (0x20 bytes each)
    kH_SoundDescs = 9,      // sound descriptors, offset in the sound data
    kH_0A = 10,             // copied to GamePack +0x14
    kH_0B = 11,             // data offset, GamePack +0x4C
    kH_ResCount = 12,       // shader resources (m_res entries, 12 bytes)
    kH_Links = 13,          // shader links {u32 key, u32 res index}
    kH_PtrFixups = 14,      // pointer fixups {u32 data offset, u32 ref}
    kH_Res = 15,            // m_res table, data offset
    kH_10 = 16,             // copied to GamePack +0x54
    kH_11 = 17,             // data offset, GamePack +0x58
    kH_SoundBankA = 18,     // sound bank offsets in the sound data (0 = none)
    kH_SoundBankB = 19,
    kH_PspLocCount = 20,    // PSP only: localised-string table {u32 key*, u32 value*} count
    kH_PspLocTable = 21,    // PSP only: its data offset
};

struct PackFixup
{
    uint32_t offset;   // data offset of the u32 slot to patch
    uint32_t ref;      // low 16 bits: index; high 16 bits: other pack's id (0 = this pack)
};

struct TexDesc
{
    uint8_t format = 0;     // pixel format byte (FORMATS.md, "Textures")
    uint8_t mips = 0;       // extra mip levels stored after the base image (PC)
    uint8_t log2W = 0, log2H = 0;
    uint32_t a = 0;         // PSP: data offset of the {CLUT*, pixels*} record; GC: alpha plane
    uint32_t b = 0;         // PC / Xbox / PS2: data offset of the pixels; GC: colour plane
    std::string name;       // "CG_tree.btf"
    uint32_t Width() const { return 1u << log2W; }
    uint32_t Height() const { return 1u << log2H; }
};

class PackFile
{
public:
    struct Entry
    {
        // Directory record {type, group, id, unk, size, offset} (PSP DataPack_Base::LoadFile:
        // m_type, m_index, m_id, m_c, m_10, m_offset). The loader asks for (group, id); e.g. a
        // course pack has group 3 (small shared part) and group 4 (the level), the kart pack group 0
        // ids 1-16 (player karts) and 101-116 (their AI versions). GetDataPackIDs sorts by `size`.
        uint32_t type = 0x10B;    // 0x10B (PC, PS2, GC, Xbox), 0x112 (PSP)
        uint32_t group = 0, id = 0, unk = 0;
        uint32_t dirSize = 0;     // entry size, as read (recomputed on write)
        Bytes lead;               // bytes between the previous entry and this header (PS2 sector alignment)

        std::vector<uint32_t> header;      // 0x1E words (0x20 on the PSP)
        std::vector<uint32_t> soundRelocs; // relocations inside the sound data
        Bytes soundPad;                    // pad of the sound relocation table to 32 bytes
        Bytes soundData;
        std::vector<PackFixup> texFixups;
        std::vector<PackFixup> links;
        std::vector<PackFixup> handleFixups;
        Bytes tablePad;                    // pad of the three tables to 32 bytes
        Bytes data;                        // data section
        std::vector<PackFixup> ptrFixups;
        std::vector<uint32_t> relocs;
        Bytes tail;                        // bytes after the relocations inside the entry (none seen)
        bool opaque = false;               // layout not understood (PS2): `raw` holds the entry
        Bytes raw;

        uint32_t H(int i) const { return i < (int)header.size() ? header[(size_t)i] : 0; }
    };

    PackPlatform platform = PackPlatform::Unknown;
    bool bigEndian = false;
    uint32_t magic0 = 0x020100A0, magic1 = 0x040100AF, version = 0x10B;
    std::vector<Entry> entries;
    Bytes trailer;            // after the last entry (0x80 spaces in every retail pack)

    bool Parse(const Bytes& file, PackPlatform hint, std::string* error = nullptr);
    bool Write(Bytes& out, std::string* error = nullptr) const;

    size_t HeaderWords() const { return version == 0x112 ? 0x20 : 0x1E; }
    Entry* Find(uint32_t group, uint32_t id = 0);

    // Texture descriptors of an entry (from its data section).
    std::vector<TexDesc> Textures(const Entry& e) const;
    bool SetTexture(Entry& e, size_t index, const TexDesc& d) const;
    uint32_t Word(const Entry& e, uint32_t dataOffset) const;
    void SetWord(Entry& e, uint32_t dataOffset, uint32_t value) const;
};

} } }
