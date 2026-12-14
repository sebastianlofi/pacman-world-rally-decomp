// The 64-bit pack loader: what DataPack_Base::LoadDataPack (0x004A3AC0),
// ReloadSoundFromDataPack (0x004A3400), RefreshTextures (0x004A35F0), Initialize (0x004A3750), UnInitialize
// (0x004A36D0), LoadQuadPack (0x004A3900), RefreshQuadPackPtrs (0x004A3070) and ReleaseQuadPack (0x004A3180) do, for
// a build whose pointers are 8 bytes. The originals read an entry into one block and relocate its 32-bit records in
// place; here the entry is read the same way (same reads, same order, same sizes), its records are translated into
// native structs (PackTranslator), and the fixups go through the translator's field map.
//
// What a DataPack holds afterwards (pmr/DataPack.h), compared with the original:
//  - m_base: the native record at data + 0 (consumers read `*(Root**)pack`). Untyped root: when its first words are
//    relocated pointers (gShared's / Kart 8/2's model lists) a native pointer table, else the data block.
//  - m_texDescs / m_res: the native Gfx::TexHeader / DataPackShaderRef arrays; m_sndDescs: native DataPackSound
//    descriptors whose m_samples point into the sound block; m_texFixups / m_links / m_sndFixups: the file tables.
//  - m_sounds / m_tex / m_resIds: one block from PackServices::Alloc (the original's `operator new` block; the
//    decomp's DataPack_Base::Destroy frees it with operator delete[]), m_sndBlock from PackServices::AllocSound.
//  - The translator and the data stay in a LoadedPack owned by the loader (LoadedPackOf), released by
//    ReleaseLoadedPack or the next LoadDataPack64 on the same DataPack.
//
// Cross-pack pointer fixups (ref high half = a pack slot id) resolve against the other pack's root table: word
// `index` of its data, read as the native pointer the other pack's translation made of it (OtherRootWord).
//
// Game functions are reached through PackServices (the game link: enhancements/port/DataPackLoad64.cpp; the host
// test: fakes), the file through PackStream.
#pragma once

#include "content/Pack.h"
#include "port/PackTranslate.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class DataPack;
struct DataPackFixup;
struct QuadPackHeader;
struct DataPackSlot;
struct DataPackHeader;
struct DataPackSound;
struct ShaderDef;
namespace Gfx { struct TexHeader; struct DrawCmd; }

namespace pmr { namespace enh { namespace port {

// The open pack file, positioned at the entry (File_Read 0x00475BA0).
struct PackStream
{
    virtual ~PackStream() = default;
    virtual bool Read(void* dst, uint32_t n) = 0;
};

// What DataPack_Base calls. Handles are what the game stores in the fixed-up slots (u16 in the tables).
struct PackServices
{
    virtual ~PackServices() = default;
    virtual void* Alloc(size_t n) = 0;                                  // operator new(n, __FILE__, line)
    virtual void* AllocSound(size_t n, char* status) = 0;               // DataPack_CreateSoundMemory_ 0x004A4900
    virtual void FreeBlock(void* p) = 0;                                // operator delete[]
    virtual uint16_t LoadTexture(const Gfx::TexHeader& d) = 0;          // Gfx::GFX_Base::LoadTexture
    virtual void UnloadTexture(uint16_t h) = 0;                         // Gfx::GFX_Base::UnloadTexture
    virtual uint16_t LoadSound(DataPackSound* d) = 0;                   // SoundLoad 0x004AD4B2
    virtual void LoadBank(uintptr_t a, uintptr_t b) { (void)a; (void)b; }   // SoundBank3AC0::Load 0x0049E3D0
    virtual void Log(const char* msg) { (void)msg; }                    // Log_45B1F0
    virtual uint16_t AddShader(ShaderDef* def) = 0;                     // ShaderHolder_Add 0x004A03B0
    virtual void ReleaseShader(ShaderDef* def) = 0;                     // ShaderHolder_Release 0x004A0260
    virtual void AddShape(void* key, uint32_t res) = 0;                 // ShaderHolder_AddShape 0x004A02D0 (Gfx::DrawCmd*)
    virtual void Unlink(void* key) = 0;                                 // ShaderHolder_Unlink 0x004A0340
    // The pack a slot names, loaded on first use (DataPack_SharedResourceExtractor::Open, then Get(h, 1)).
    virtual DataPack* OpenShared(DataPackSlot* slot, uint32_t id) = 0;
};

struct LoadedPack
{
    std::string fileName;                   // "Intrface" (DataPack_Base's entry name)
    uint32_t group = 0;
    content::PackFile::Entry entry;         // the entry as read: header words, tables, data, relocations
    std::unique_ptr<PackTranslator> tr;
    int rootType = -1;                      // record type of data + 0, -1 untyped
    std::vector<uint32_t> models;           // model records found by signature (sorted)
    std::vector<void*> rootTable;           // untyped root: native values of its leading relocated words
    std::unique_ptr<uint8_t[]> soundDescs;  // native DataPackSound array (m_sndDescs)
    std::vector<uint32_t> soundRelocs;      // sound relocation table (offsets in the sound data)
    uint64_t soundRelocsPlaced = 0;         // sound relocations on a descriptor's m_samples
    uint64_t unplacedFixups = 0;            // texture / sound fixups on no scalar member of a typed record
    uint64_t crossSlots = 0, crossResolved = 0;
};

// LoadDataPack (0x004A3AC0) without the flags & 8 branch: reads the entry header into `h` (the static header of
// this nesting level) and the entry, translates it. `fileName` / `group` choose the root type (PackRoots).
void LoadDataPack64(PackStream& in, DataPack* p, uint32_t flags, PackServices& sv, DataPackHeader* h,
                    const std::string& fileName, uint32_t group);
// ReloadSoundFromDataPack (0x004A3400): reads the header and the sound block again into a new sound block.
// `abort` is polled after each 64 KB read (bVolatileNotified / DataPack_Base +0x1014); true = stop as the original.
void ReloadSound64(PackStream& in, DataPack* p, PackServices& sv, DataPackHeader* h, bool (*abort)(void*) = nullptr,
                   void* ctx = nullptr);
void RefreshTextures64(DataPack* p, PackServices& sv);   // 0x004A35F0
void Initialize64(DataPack* p, PackServices& sv);        // 0x004A3750
void UnInitialize64(DataPack* p, PackServices& sv);      // 0x004A36D0

LoadedPack* LoadedPackOf(const DataPack* p);
void ReleaseLoadedPack(const DataPack* p);

// Pack ownership, for the game's tests "does this pointer belong to that pack" that the original writes as the range
// [m_base, m_base + m_dataSize) (FileStreaming_Process::ReleaseDataPack -> ThingManager_Process::InvalidateRange and
// the things' InvalidateRange; GetDataPackPTR / GetDataFromDataPackPTR). Here the records are separate allocations
// (PackTranslator) and m_base is the root record, so that range neither covers the pack's records nor only them.
// PackOwns: `addr` points into `p`'s translation (a record, a pointer list, the data block) or its root table.
bool PackOwns(const DataPack* p, const void* addr);
// The range form: 1 / 0 = `addr` is / is not `q`'s, for the loaded pack `q` whose range [m_base, m_base + m_dataSize)
// is [begin, end) (pointer-wide: the game's `long`s, long long on Win64, where long is 32-bit); -1 = no loaded pack
// has that range (the caller tests the range).
int RangeOwns(intptr_t begin, intptr_t end, const void* addr);
// The data offset of `addr` in `p` (PackTranslator::FileOffsetOf; the root table's word k at 4 k) / the native
// address of a data offset (PackTranslator::AddressAt).
bool PackFileOffsetOf(const DataPack* p, const void* addr, uint32_t* off);
void* PackAddressAt(const DataPack* p, uint32_t off);
// The native value of word `index` of `p`'s data (`((u32*)p->m_base)[index]` in the original), as a pointer of the
// record type `type` (-1 = whatever was translated there).
void* OtherRootWord(DataPack* p, uint32_t index, int type);

// A tile quadrant's pack (WGX_TileQuadrant +0x44..+0x60; LoadQuadPack 0x004A3900): `size` bytes read at its
// offset, header QuadPackFileHeader, then texture fixups, links, pointer fixups, relocations, m_gap bytes, data.
struct LoadedQuad
{
    content::PackFile::Entry entry;
    std::unique_ptr<PackTranslator> tr;
    QuadPackHeader* header = nullptr;       // native header (tables point into `entry`)
    std::unique_ptr<uint8_t[]> headerMem;
    uint64_t unplacedFixups = 0, crossSlots = 0;
    void* root0 = nullptr;                  // ((int*)base)[0] / [1]: WGX_TileQuadrant +0x2C / +0x30
    void* root1 = nullptr;
};
std::unique_ptr<LoadedQuad> LoadQuadPack64(PackStream& in, uint32_t size, PackServices& sv);
// RefreshQuadPackPtrs (0x004A3070): texture fixups (local ones from `pack`, the course) and shader links.
void RefreshQuadPack64(LoadedQuad& q, DataPack* pack, PackServices& sv);
void ReleaseQuadPack64(LoadedQuad& q, PackServices& sv);   // 0x004A3180 (links unlinked)

} } }
