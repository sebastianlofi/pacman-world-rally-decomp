#ifndef PMR_DATAPACK_H
#define PMR_DATAPACK_H

#include "pmr/types.h"

class DataPack;
struct ShaderDef;

namespace Gfx {
struct TexHeader
{
    u8 m_format;
    u8 m_mipCount;
    u8 m_log2W;
    u8 m_log2H;
    u32 m_4;
    const void* m_data;
    char m_name[0x34];
};
}

struct DataPackSlot
{
    char m_name[0xC];
    u32 m_id;
    DataPack* m_pack;
};
struct DataPackSlots { DataPackSlot m_s[2]; };   // copied as one from the header into the DataPack

struct DataPackFixup
{
    u32 m_offset;
    u32 m_ref;
};

struct DataPackLink
{
    int m_key;
    u32 m_index;
};

// One entry of the shader table (header word 15, header word 12 of them).
struct DataPackShaderRef
{
    ShaderDef* m_def;
    u32 m_4;
    u32 m_8;
};

struct DataPackHeader
{
    u32 m_dataSize;
    u32 m_sndSize;
    u32 m_sndCount;
    u32 m_relocCount;
    u32 m_texFixCount;
    u32 m_texCount;
    u32 m_texDescs;
    u32 m_sndFixCount;
    u32 m_sndDescCount;
    u32 m_sndDescs;
    u32 m_28;
    u32 m_2c;
    u32 m_resCount;
    u32 m_linkCount;
    u32 m_ptrFixCount;
    u32 m_res;
    u32 m_40;
    u32 m_44;
    u32 m_bankA;
    u32 m_bankB;
    DataPackSlots m_slots;
};

class DataPack
{
public:
    __w64 unsigned int m_base;
    u32 m_texFixCount;
    DataPackFixup* m_texFixups;
    u32 m_sndFixCount;
    DataPackFixup* m_sndFixups;
    u32 m_14;
    u32 m_resCount;
    u32 m_linkCount;
    u16* m_resIds;
    DataPackLink* m_links;
    u32 m_dataSize;
    u32 m_texCount;
    u16* m_tex;
    u32 m_sndCount;
    u16* m_sounds;
    void* m_sndBlock;
    __w64 unsigned int m_sndData;
    Gfx::TexHeader* m_texDescs;
    __w64 unsigned int m_sndDescs;
    __w64 unsigned int m_4c;
    DataPackShaderRef* m_res;
    u32 m_54;
    __w64 unsigned int m_58;
    __w64 unsigned int m_bankA;
    __w64 unsigned int m_bankB;
    u8 m_bankLoaded;
    u8 pad65[3];
    DataPackSlots m_slots;
    u32 m_sndSize;
};

struct QuadPackHeader
{
    u32 m_hasData;
    u32 m_relocCount;
    u32 m_texFixCount;
    DataPackFixup* m_texFixups;
    u32 m_10;
    u32 m_14;
    u32 m_18;
    u32 m_linkCount;
    DataPackLink* m_links;
    u32 m_gap;
    u32 m_ptrFixCount;
    DataPackSlot m_slots[2];
};

struct DataPackDirEntry { u32 m_type; u32 m_index; u32 m_id; u32 m_c; u32 m_key; u32 m_offset; };
struct DataPackFileHeader { u32 m_magic0; u32 m_magic1; u32 m_version; u32 m_count; DataPackDirEntry m_dir[1]; };
struct DataPackDir { DataPackDirEntry m_dir[150]; u32 m_count; char m_name[0x4C]; };

class DataPack_SharedResourceExtractor
{
public:
    DataPack_SharedResourceExtractor() {}
    virtual int LoadSharedResources(char* name, u32 type, char async) = 0;      // pack index or -1
    virtual DataPack* InitializeSharedResources(u32 index, char queue) = 0;
};

#if !defined(_MSC_VER) || defined(__clang__)
PMR_SIZE(Gfx::TexHeader, 0x40);
PMR_SIZE(DataPackSlot, 0x14);
PMR_SIZE(DataPackHeader, 0x78);
PMR_OFFSET(DataPackHeader, m_slots, 0x50);
PMR_SIZE(DataPack, 0x94);
PMR_OFFSET(DataPack, m_texDescs, 0x44);
PMR_OFFSET(DataPack, m_res, 0x50);
PMR_OFFSET(DataPack, m_bankLoaded, 0x64);
PMR_OFFSET(DataPack, m_slots, 0x68);
PMR_OFFSET(DataPack, m_sndSize, 0x90);
PMR_SIZE(QuadPackHeader, 0x54);
PMR_OFFSET(QuadPackHeader, m_slots, 0x2C);
PMR_FILE_SIZE(DataPackFixup, 8);
PMR_FILE_SIZE(DataPackLink, 8);
PMR_FILE_SIZE(DataPackDirEntry, 0x18);
PMR_FILE_SIZE(DataPackDir, 0xE60);

struct DataPackFileSlot
{
    char m_name[0xC];
    u32 m_id;
    u32 m_pack;
};
struct DataPackFileEntryHeader
{
    u32 m_dataSize, m_sndSize, m_sndCount, m_relocCount;
    u32 m_texFixCount, m_texCount, m_texDescs, m_sndFixCount;
    u32 m_sndDescCount, m_sndDescs, m_28, m_2c;
    u32 m_resCount, m_linkCount, m_ptrFixCount, m_res;
    u32 m_40, m_44, m_bankA, m_bankB;
    DataPackFileSlot m_slots[2];
};
struct QuadPackFileHeader
{
    u32 m_hasData, m_relocCount, m_texFixCount, m_texFixups;
    u32 m_10, m_14, m_18, m_linkCount;
    u32 m_links, m_gap, m_ptrFixCount;
    DataPackFileSlot m_slots[2];
};
struct TexHeaderFile
{
    u8 m_format, m_mipCount, m_log2W, m_log2H;
    u32 m_4;
    u32 m_data;
    char m_name[0x34];
};
struct DataPackFileShaderRef { u32 m_def, m_4, m_8; };
PMR_FILE_SIZE(DataPackFileSlot, 0x14);
PMR_FILE_SIZE(DataPackFileEntryHeader, 0x78);
PMR_FILE_OFFSET(DataPackFileEntryHeader, m_res, 0x3C);
PMR_FILE_OFFSET(DataPackFileEntryHeader, m_bankB, 0x4C);
PMR_FILE_OFFSET(DataPackFileEntryHeader, m_slots, 0x50);
PMR_FILE_SIZE(QuadPackFileHeader, 0x54);
PMR_FILE_OFFSET(QuadPackFileHeader, m_gap, 0x24);
PMR_FILE_OFFSET(QuadPackFileHeader, m_slots, 0x2C);
PMR_FILE_SIZE(TexHeaderFile, 0x40);
PMR_FILE_SIZE(DataPackFileShaderRef, 0xC);
#endif

#endif
