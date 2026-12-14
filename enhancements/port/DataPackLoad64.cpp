// The 64-bit definitions of the pack loader functions the decomp compiles only for x86-32
// (DataGamePackLoad_Base.cpp's RefreshQuadPackPtrs, ReleaseQuadPack (0x004A3180), ReloadSoundFromDataPack,
// RefreshTextures, UnInitialize (0x004A36D0), Initialize, LoadQuadPack (0x004A3900), LoadDataPack and the static
// helpers; DataChunk.cpp's UpdatePointers). For the game link of a 64-bit build (clang / gcc, LP64 or LLP64); the
// bodies are PackLoader.h's, which the host test (pmr_pack_load) checks on every PC pack. Same behaviour as the
// originals, with the records translated instead of relocated in place.
//
// Not compiled for x86-32 (the decomp's own definitions are used there) nor by cl.
#if (defined(__LP64__) || defined(_WIN64)) && !(defined(_MSC_VER) && !defined(__clang__))

#include "port/PackLoader.h"
#include "game/OptionsOverlay.h"

#include <cstring>

#include "pmr/types.h"
#include "pmr/GFX_Base.h"
#include "pmr/Singleton.h"
#include "pmr/DataPack.h"

// ---- The unit's declarations (DataGamePackLoad_Base.cpp; DataPack_Base itself is pmr/DataPack_Base.h) ------------
struct ShaderDef;
void ShaderHolder_Release(ShaderDef* def);                  // 0x004A0260
void ShaderHolder_Unlink(__w64 int key);                    // 0x004A0340 (the key is a Gfx::DrawCmd*)
void ShaderHolder_AddShape(__w64 int key, u32 index);       // 0x004A02D0
u32 ShaderHolder_Add(ShaderDef* def);                       // 0x004A03B0
struct SampleDesc;                                          // AudioLib.cpp's view of DataPackSound
int Sound_LoadSample(const SampleDesc* desc);               // 0x004AD4B2
extern "C" void Log_45B1F0(const char* fmt, ...);           // 0x0045B1F0
int File_Read(int file, u32 size, void* dst);               // 0x00475BA0
void PackSeek(int file, u32 offset, int mode);              // 0x00475C10
void* DataPack_CreateSoundMemory_(void* pack, unsigned int size, unsigned int a, unsigned int b, char* status,
                                  unsigned int c);          // 0x004A4900
void DataPack_AlignToCDSectorSize_(int file, unsigned int size);   // 0x004A4930
void DataPack_SoundCommitPointer_();                        // 0x004A4940
void DataPack_FinalizeSoundLoad_(DataPack* pack);           // 0x004A4920
void* operator new(size_t size, const char* file, int line);

// The quadrant record itself (pmr/PackRecords_Course.h): the game's quadrants are the pack translator's
// native WGX_TileQuadrant (0xA8 bytes, FileStreaming_Process.cpp asserts its view against the same offsets). The
// unit's 32-bit view kept here before (pad[0x28], then the members) put every member at a wrong native offset: m_28
// read the record's +0x20, m_skip the high half of m_def, m_60 was m_tiles, so no quadrant pack was ever loaded and
// ReleaseQuadPack deleted the quadrant's tile list as a LoadedQuad (the heap fault at the end of a race).
#include "pmr/PackRecords_Course.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(WGX_TileQuadrant, m_28) == 0x30 && offsetof(WGX_TileQuadrant, m_2c) == 0x38
                  && offsetof(WGX_TileQuadrant, m_30) == 0x40 && offsetof(WGX_TileQuadrant, m_def) == 0x68
                  && offsetof(WGX_TileQuadrant, m_base) == 0x70 && offsetof(WGX_TileQuadrant, m_50) == 0x80
                  && offsetof(WGX_TileQuadrant, m_skip) == 0x88 && offsetof(WGX_TileQuadrant, m_size) == 0x8C
                  && offsetof(WGX_TileQuadrant, m_60) == 0x90 && sizeof(WGX_TileQuadrant) == 0xA8,
              "the translator's native WGX_TileQuadrant (FileStreaming_Process.cpp's view)");
#pragma GCC diagnostic pop
class ProcessManager { public: void RefreshingQuadrantPack(WGX_TileQuadrant* o); void ReleasingQuadrantPack(WGX_TileQuadrant* o); };
struct SoundBank3AC0 { void Load(__w64 unsigned int a, __w64 unsigned int b); };   // 0x0049E3D0 (the FMOD bank: addresses)
#include "pmr/DataPack_Base.h"     // DataPack_Base (the unit's class)
#include "pmr/PackOwnership.h"     // DataPack_RangeHas64
extern DataPackHeader g_dataBlockHeader0, g_dataBlockHeader1, g_dataBlockHeader2, g_dataBlockHeader3;
extern int g_iDataBlockHeaderIndex;
extern bool bVolatileNotified;

namespace {

using namespace pmr::enh::port;

struct FileStream : PackStream
{
    int file;
    explicit FileStream(int f) : file(f) {}
    // DataPack_AlignToCDSectorSize_ (after the header and the sound block in the original) is empty on the PC.
    bool Read(void* dst, uint32_t n) override { return File_Read(file, n, dst) >= 0; }
};

struct GameServices : PackServices
{
    DataPack_SharedResourceExtractor* src;
    SoundBank3AC0* bank;
    unsigned int ctx;
    GameServices(DataPack_SharedResourceExtractor* s, SoundBank3AC0* b = nullptr, unsigned int c = 0)
        : src(s), bank(b), ctx(c) {}
    void* Alloc(size_t n) override { return operator new(n, __FILE__, __LINE__); }
    void* AllocSound(size_t n, char* status) override
    {
        return DataPack_CreateSoundMemory_(nullptr, (unsigned int)n, 0, 0, status, ctx);
    }
    void FreeBlock(void* p) override { operator delete[](p); }
    uint16_t LoadTexture(const Gfx::TexHeader& d) override { return Singleton<Gfx::GFX_Base>::pSingleton->LoadTexture(d); }
    void UnloadTexture(uint16_t h) override { Singleton<Gfx::GFX_Base>::pSingleton->UnloadTexture(h); }
    uint16_t LoadSound(DataPackSound* d) override { return (uint16_t)Sound_LoadSample((const SampleDesc*)d); }
    void LoadBank(uintptr_t a, uintptr_t b) override
    {
        // SoundBank3AC0::Load's declaration takes pointer-sized addresses; its definition (FMOD's bank
        // set-up, unit_00490000's C49E3D0::Set) still has u32 parameters, so the bank is set up only when both
        // addresses fit until the own mixer's bank loader replaces it.
        if (bank && (uint64_t)a <= 0xFFFFFFFFu && (uint64_t)b <= 0xFFFFFFFFu)
            bank->Load(a, b);
    }
    void Log(const char* msg) override { Log_45B1F0(msg); }
    uint16_t AddShader(ShaderDef* def) override { return (uint16_t)ShaderHolder_Add(def); }
    void ReleaseShader(ShaderDef* def) override { ShaderHolder_Release(def); }
    void AddShape(void* key, uint32_t res) override { ShaderHolder_AddShape((__w64 int)(uintptr_t)key, res); }
    void Unlink(void* key) override { ShaderHolder_Unlink((__w64 int)(uintptr_t)key); }
    DataPack* OpenShared(DataPackSlot* slot, uint32_t id) override
    {
        if (!src)
            return nullptr;
        // The PSP slots of the extractor (pmr/DataPack.h), as LoadDataPack calls them.
        int h = src->LoadSharedResources(slot->m_name, id, 0);
        return src->InitializeSharedResources((u32)h, 1);
    }
};

DataPackHeader* LevelHeader(int i)
{
    switch (i) {
    case 0: return &g_dataBlockHeader0;
    case 1: return &g_dataBlockHeader1;
    case 2: return &g_dataBlockHeader2;
    case 3: return &g_dataBlockHeader3;
    default: return nullptr;
    }
}

struct AbortCtx { DataPack_Base* self; };
bool ReloadAborted(void* c)
{
    AbortCtx* a = (AbortCtx*)c;
    return bVolatileNotified || a->self->m_1014;
}

} // namespace

// The 64-bit loader's state for a DataPack (pmr/DataPack_Base.h): DataPack_Base::ReleaseDataPack (0x004A3880) drops it.
// The interface overlays of the pack's pages go first (game/OptionsOverlay.h DropInterfaceOverlays): the records are
// freed here and a pack loaded later can put another page at the same address.
void DataPack_ReleaseLoadedPack64(DataPack* p)
{
    pmr::enh::DropInterfaceOverlays([](const void* page, void* pack) { return pmr::enh::port::PackOwns((const DataPack*)pack, page); }, p);
    pmr::enh::port::ReleaseLoadedPack(p);
}

// Pack ownership (pmr/PackOwnership.h, pmr/DataPack_Base.h): the original's range tests on a pack's data
// [m_base, m_base + m_dataSize) asked of the loader, whose records are separate allocations (PackLoader.h: PackOwns).
// The range is pointer-wide: the original's `long`s, long long on Win64 (LLP64: long is 32-bit there; pmr/PackOwnership.h).
bool DataPack_RangeHas64(intptr_t begin, intptr_t end, const void* addr)
{
    int r = pmr::enh::port::RangeOwns(begin, end, addr);
    if (r >= 0)
        return r != 0;
    return (intptr_t)addr >= begin && (intptr_t)addr < end;     // no loaded pack has this range: the range itself
}

bool DataPack_OffsetOf64(const DataPack* p, const void* addr, u32* off)
{
    uint32_t o = 0;
    if (!pmr::enh::port::PackFileOffsetOf(p, addr, &o))
        return false;
    *off = o;
    return true;
}

void* DataPack_AddressAt64(const DataPack* p, u32 off)
{
    return pmr::enh::port::PackAddressAt(p, off);
}

// FUNCTION (64-bit): PMR 0x004A3070 // PSP: DataPack_Base::RefreshQuadPackPtrs(DataPack*, WGX_TileQuadrant*, DataPack_SharedResourceExtractor*, ProcessManager*)
void DataPack_Base::RefreshQuadPackPtrs(DataPack* pack, WGX_TileQuadrant* o, DataPack_SharedResourceExtractor* src,
                                        ProcessManager* owner)
{
    if (!o->m_def || !o->m_60)
        return;
    GameServices sv(src);
    RefreshQuadPack64(*(LoadedQuad*)o->m_60, pack, sv);
    if (owner)
        owner->RefreshingQuadrantPack(o);
}

// FUNCTION (64-bit): PMR 0x004A3180 // PSP: DataPack_Base::ReleaseQuadPack
void DataPack_Base::ReleaseQuadPack(WGX_TileQuadrant* o, ProcessManager* owner)
{
    if (o->m_def) {
        GameServices sv(nullptr);
        LoadedQuad* q = (LoadedQuad*)o->m_60;
        if (q)
            ReleaseQuadPack64(*q, sv);
        if (owner)
            owner->ReleasingQuadrantPack(o);
        delete q;
        o->m_60 = 0;
        o->m_2c = nullptr;
        o->m_30 = nullptr;
        o->m_base = nullptr;
        o->m_def = 0;
        o->m_50 = 0;
    }
}

// FUNCTION (64-bit): PMR 0x004A3400 // PSP: DataPack_Base::ReloadSoundFromDataPack(int, DataPack*, unsigned int, unsigned int, DataPack_SharedResourceExtractor*, SoundManager*)
void DataPack_Base::ReloadSoundFromDataPack(int file, DataPack* p, int, int ctx, int, int)
{
    DataPackHeader* h = LevelHeader(g_iDataBlockHeaderIndex);
    if (!h)
        return;
    g_iDataBlockHeaderIndex++;
    bVolatileNotified = 0;
    FileStream in(file);
    GameServices sv(nullptr, nullptr, (unsigned int)ctx);
    AbortCtx a = {this};
    ReloadSound64(in, p, sv, h, ReloadAborted, &a);
    m_1014 = 0;
    g_iDataBlockHeaderIndex--;
}

// FUNCTION (64-bit): PMR 0x004A35F0 // PSP: DataPack_Base::RefreshTextures(DataPack*, DataPack_SharedResourceExtractor*)
void DataPack_Base::RefreshTextures(DataPack* p, DataPack_SharedResourceExtractor* src)
{
    GameServices sv(src);
    RefreshTextures64(p, sv);
}

// FUNCTION (64-bit): PMR 0x004A36D0 // PSP: DataPack_Base::UnInitialize
void DataPack_Base::UnInitialize(DataPack* p)
{
    GameServices sv(nullptr);
    UnInitialize64(p, sv);
}

// FUNCTION (64-bit): PMR 0x004A3750 // PSP: DataPack_Base::Initialize(DataPack*, DataPack_SharedResourceExtractor*)
void DataPack_Base::Initialize(DataPack* p, DataPack_SharedResourceExtractor* src)
{
    GameServices sv(src);
    Initialize64(p, sv);
}

// FUNCTION (64-bit): PMR 0x004A3900 // PSP: DataPack_Base::LoadQuadPack
void DataPack_Base::LoadQuadPack(int file, WGX_TileQuadrant* o, u32, DataPack_SharedResourceExtractor* src)
{
    if (!o->m_28)
        return;
    if (!o->m_skip) {
        o->m_28 = 0;
        return;
    }
    PackSeek(file, o->m_skip, 0);
    FileStream in(file);
    GameServices sv(src);
    LoadedQuad* q = LoadQuadPack64(in, o->m_size, sv).release();
    o->m_60 = q;
    o->m_def = q->header;
    if (!q->header->m_hasData || !q->tr)
        o->m_2c = nullptr;
    else {
        o->m_base = (WGX_QuadrantData*)q->tr->Data();
        o->m_2c = q->root0;
        o->m_30 = q->root1;
    }
}

// FUNCTION (64-bit): PMR 0x004A3AC0 // PSP: DataPack_Base::LoadDataPack
void DataPack_Base::LoadDataPack(int file, DataPack* p, u32 flags, int ctx, DataPack_SharedResourceExtractor* src,
                                 SoundBank3AC0* bank)
{
    if (flags & 8) {
        ReloadSoundFromDataPack(file, p, (int)flags, ctx, 0, 0);
        return;
    }
    DataPackHeader* h = LevelHeader(g_iDataBlockHeaderIndex);
    if (!h)
        return;
    g_iDataBlockHeaderIndex++;
    FileStream in(file);
    GameServices sv(src, bank, (unsigned int)ctx);
    // ctx is the pack file slot (LoadFile's index): its name chooses the root type; the entry's group is the same.
    const char* name = (m_entries && (u32)ctx < m_count) ? m_entries[ctx].m_name : "";
    LoadDataPack64(in, p, flags, sv, h, name, (u32)ctx);
    if (p->m_sndBlock) {
        DataPack_SoundCommitPointer_();
        DataPack_FinalizeSoundLoad_(p);
    }
    g_iDataBlockHeaderIndex--;
}

// FUNCTION (64-bit): PMR 0x004F36F0 // PSP: UpdatePointers(unsigned int*, unsigned int, void*)
// In place: a u32 slot cannot hold a 64-bit address. No 64-bit caller is left (the loader translates); a chunk that
// lies below 4 GiB is still relocated as the original does, anything else is reported.
void UpdatePointers(unsigned int* offsets, unsigned int count, void* base)
{
    for (unsigned int i = 0; i < count; i++) {
        unsigned int* p = (unsigned int*)((char*)base + offsets[i]);
        uint64_t v = (uint64_t)(uintptr_t)base + *p;
        if (v > 0xFFFFFFFFu) {
            Log_45B1F0("UpdatePointers: 64-bit address in a 32-bit slot (use the pack translator)\n");
            return;
        }
        *p = (unsigned int)v;
    }
}

#endif
