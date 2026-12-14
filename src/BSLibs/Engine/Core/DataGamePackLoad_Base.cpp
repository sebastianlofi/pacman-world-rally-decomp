#include "pmr/types.h"
#include "pmr/GFX_Base.h"
#include "pmr/Memory.h"
#include "pmr/Log.h"
#include <string.h>
#include <stdio.h>
#include "pmr/Singleton.h"
#include "pmr/DataPack.h"
#line 10 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\DataGamePackLoad_Base.cpp"

struct ShaderDef;
void ShaderHolder_Release(ShaderDef* def);
void ShaderHolder_Unlink(int key);
void ShaderHolder_AddShape(int key, u32 index);
u32 ShaderHolder_Add(ShaderDef* def);
void FreeHandle4AD4C2(int h);

struct WGX_TileQuadrant
{
    u8 pad[0x28];
    u32 m_28;
    __w64 int m_2c;
    __w64 int m_30;
    u8 pad2[0x10];
    QuadPackHeader* m_def;
    __w64 int m_base;
    u8 pad3[4];
    u8 m_50;
    u8 pad4[7];
    u32 m_skip;
    u32 m_size;
    void* m_60;
};
class ProcessManager { public: void RefreshingQuadrantPack(WGX_TileQuadrant* o); void ReleasingQuadrantPack(WGX_TileQuadrant* o); };
class SoundManager;
struct Pair4A3030 { __w64 int value; int key; };
struct Table4A3030 { u32 count; Pair4A3030* entries; };
struct SoundBank3AC0;
#include "pmr/DataPack_Base.h"

// FUNCTION: PMR 0x004A2F10 // PSP: DataPack_Base::DataPack_Base()
DataPack_Base::DataPack_Base() : m_name(0), m_entries(0) { m_1014 = 0; }

// Debug toolkit (DTK) menu buttons that print one memory heap's details (heaps 0..4). Unreferenced on PC: the debug
// menu is not built.
namespace DTK { class Button; }

// FUNCTION: PMR 0x004A2F20 // PSP: DTK_Memory_System(DTK::Button&)
void DTK_Memory_System(DTK::Button& button)
{
    sbi::Memory::PrintDetails((sbi::Memory::Heap)0);
}

// FUNCTION: PMR 0x004A2F30 // PSP: DTK_Memory_Debug(DTK::Button&)
void DTK_Memory_Debug(DTK::Button& button)
{
    sbi::Memory::PrintDetails((sbi::Memory::Heap)1);
}

// FUNCTION: PMR 0x004A2F40 // PSP: DTK_Memory_User(DTK::Button&)
void DTK_Memory_User(DTK::Button& button)
{
    sbi::Memory::PrintDetails((sbi::Memory::Heap)2);
}

// FUNCTION: PMR 0x004A2F50 // PSP: DTK_Memory_NetEngine(DTK::Button&)
void DTK_Memory_NetEngine(DTK::Button& button)
{
    sbi::Memory::PrintDetails((sbi::Memory::Heap)3);
}

// FUNCTION: PMR 0x004A2F60 // PSP: DTK_Memory_NetSession(DTK::Button&)
void DTK_Memory_NetSession(DTK::Button& button)
{
    sbi::Memory::PrintDetails((sbi::Memory::Heap)4);
}

// FUNCTION: PMR 0x004A2F70 // PSP: DataPack_Base::Destroy()
void DataPack_Base::Destroy()
{
    if (m_name) {
        operator delete[](m_name);
        m_name = 0;
    }
    if (m_entries) {
        operator delete[](m_entries);
        m_entries = 0;
    }
}

void File_Close(int file);
// FUNCTION: PMR 0x004A2FB0 // PSP: DataPack_Base::CloseFile()
void DataPack_Base::CloseFile()
{
    if (m_handle > 0) {
        File_Close(m_handle);
        m_handle = -1;
        m_cur = m_count;
    }
}

// FUNCTION: PMR 0x004A2FE0 // PSP: DataPack_Base::ReleaseDataPackSounds(DataPack*)
void DataPack_Base::ReleaseDataPackSounds(DataPack* p)
{
    if (p && p->m_sounds) {
        u32 i = p->m_sndCount;
        while (i != 0) {
            u16 h = p->m_sounds[--i];
            if (h)
                FreeHandle4AD4C2(h);
        }
    }
}

// FUNCTION: PMR 0x004A3030 // PSP: DataPack_Base::GetScript(DataPack*, unsigned int)
void* DataPack_Base::GetScript(DataPack* p, u32 key)
{
    Table4A3030* t = *(Table4A3030**)p;     // the pack's m_base: its script table
    if (!t)
        return 0;
    for (u32 i = 0; i < t->count; i++) {
        if (t->entries[i].key == key)
            return (void*)t->entries[i].value;
    }
    return 0;
}

#if !defined(__LP64__) && !defined(_WIN64)
// FUNCTION: PMR 0x004A3070 // PSP: DataPack_Base::RefreshQuadPackPtrs(DataPack*, WGX_TileQuadrant*, DataPack_SharedResourceExtractor*, ProcessManager*)
void DataPack_Base::RefreshQuadPackPtrs(DataPack* pack, WGX_TileQuadrant* o, DataPack_SharedResourceExtractor* src, ProcessManager* owner)
{
    QuadPackHeader* def = o->m_def;
    int base = o->m_base;
    if (!def)
        return;
    DataPackLink* links = def->m_links;
    DataPackFixup* fixups = def->m_texFixups;
    u32 i;
    for (i = 0; i < def->m_texFixCount; i++) {
        u32* pref = &fixups[i].m_ref;
        u32 ref = *pref;
        u32 v;
        if (ref & 0xFFFF0000) {
            u32 id = ((u16*)pref)[1];
            int k = def->m_slots[0].m_id != id;
            if (!def->m_slots[k].m_pack) {
                int h = src->LoadSharedResources(def->m_slots[k].m_name, id, 0);
                def->m_slots[k].m_pack = src->InitializeSharedResources(h, 1);
            }
            v = def->m_slots[k].m_pack->m_tex[ref & 0xFFFF];
        } else
            v = pack->m_tex[ref];
        *(u32*)(base + fixups[i].m_offset) = v;
    }
    for (i = 0; i < def->m_linkCount; i++)
        ShaderHolder_AddShape(links[i].m_key + base, pack->m_resIds[links[i].m_index]);
    if (owner)
        owner->RefreshingQuadrantPack(o);
}
// FUNCTION: PMR 0x004A3180
void DataPack_Base::ReleaseQuadPack(WGX_TileQuadrant* o, ProcessManager* owner)
{
    if (o->m_def) {
        DataPackLink* links = o->m_def->m_links;
        int base = o->m_base;
        for (u32 i = 0; i < o->m_def->m_linkCount; i++)
            ShaderHolder_Unlink(links[i].m_key + base);
        if (owner)
            owner->ReleasingQuadrantPack(o);
        operator delete[](o->m_60);
        o->m_60 = 0;
        o->m_2c = 0;
        o->m_30 = 0;
        o->m_base = 0;
        o->m_def = 0;
        o->m_50 = 0;
    }
}
#endif

void DataPack_ConstructPlatformFileName_(const char* name, char* out, unsigned int size);
// FUNCTION: PMR 0x004A31F0 // PSP: DataPack_Base::ConstructPlatformFileName(const char*, char*, unsigned int)
void DataPack_Base::ConstructPlatformFileName(const char* name, char* out, unsigned int size)
{
    DataPack_ConstructPlatformFileName_(name, out, size);
}

struct SoundBank3AC0 { void Load(__w64 unsigned int a, __w64 unsigned int b); };

void DataPack_FinalizeSoundLoad_(DataPack* pack);
extern "C" void Log_45B1F0(const char* fmt, ...);
void DataPack_SoundCommitPointer_();
extern "C" u16 SoundLoad_4AD4B2(void* desc);
// GLOBAL: PMR 0x0081CF20
DataPackHeader g_dataBlockHeader0;
// GLOBAL: PMR 0x0081CEA8
DataPackHeader g_dataBlockHeader1;
// GLOBAL: PMR 0x0081CE30
DataPackHeader g_dataBlockHeader2;
// GLOBAL: PMR 0x0081CDB8
DataPackHeader g_dataBlockHeader3;
// GLOBAL: PMR 0x0081CF98
int g_iDataBlockHeaderIndex = 0;
// GLOBAL: PMR 0x0081CF9C
bool bVolatileNotified = false;
int File_Read(int file, u32 size, void* dst);
void DataPack_AlignToCDSectorSize_(int file, unsigned int size);
void* DataPack_CreateSoundMemory_(void* pack, unsigned int size, unsigned int a, unsigned int b, char* status,
                                  unsigned int c);
void UpdatePointers(unsigned int* offsets, unsigned int count, void* base);

#if !defined(__LP64__) && !defined(_WIN64)
// FUNCTION: PMR 0x004A3210 sym=?PtrAdd@@YAPAXPAXI@Z
static void* PtrAdd(void* p, u32 off)
{
    return (u8*)p + off;
}

// FUNCTION: PMR 0x004A3220
static u32 AlignUp(u32 v, u32 shift)
{
    u32 align = 1 << shift;
    return (v + align - 1) & ~(align - 1);
}

// FUNCTION: PMR 0x004A3240 sym=?Relocate@@YAXPAHH@Z
static void Relocate(int* p, int base)
{
    *p += base;
}

// FUNCTION: PMR 0x004A3250 sym=?PtrAdd@@YAPAEPAEI@Z
static u8* PtrAdd(u8* p, u32 off)
{
    return p + off;
}

// FUNCTION: PMR 0x004A3260
static u32 Min(u32 a, u32 b)
{
    return a < b ? a : b;
}

// FUNCTION: PMR 0x004A3270
static u32 Align(u32 v, u32 shift)
{
    u32 align = 1 << shift;
    return (v + align - 1) & ~(align - 1);
}

// FUNCTION: PMR 0x004A3290 sym=?PtrAdd@@YAIII@Z
static u32 PtrAdd(u32 p, u32 off)
{
    return p + off;
}

// FUNCTION: PMR 0x004A32A0 sym=?Relocate@@YAXPAII@Z
static void Relocate(u32* p, u32 base)
{
    *p += base;
}
#endif

// FUNCTION: PMR 0x004A32B0 // PSP: DataPack_Base::~DataPack_Base()
DataPack_Base::~DataPack_Base()
{
    Destroy();
}

void* operator new(size_t size, const char* file, int line);
// FUNCTION: PMR 0x004A32F0 // PSP: DataPack_Base::Init(unsigned int, const char*)
bool DataPack_Base::Init(u32 count, const char* name)
{
    if (m_name) {
        operator delete[](m_name);
        m_name = 0;
    }
    if (m_entries) {
        operator delete[](m_entries);
        m_entries = 0;
    }
    if (count > 0) {
        m_name = (char*)operator new(strlen(name) + 1, __FILE__, 0x54);
        if (m_name) {
            strcpy(m_name, name);
            m_handle = -1;
            m_count = count;
            m_cur = count;
            m_entries = (DataPackDir*)operator new(count * sizeof(DataPackDir), __FILE__, 0x5D);
            if (m_entries) {
                for (u32 i = 0; i < m_count; i++) {
                    m_entries[i].m_name[0] = 0;
                    m_entries[i].m_count = 0;
                }
                return true;
            }
        }
        return false;
    }
    return false;
}

#if !defined(__LP64__) && !defined(_WIN64)
// FUNCTION: PMR 0x004A3400 // PSP: DataPack_Base::ReloadSoundFromDataPack(int, DataPack*, unsigned int, unsigned int, DataPack_SharedResourceExtractor*, SoundManager*)
void DataPack_Base::ReloadSoundFromDataPack(int file, DataPack* p, int, int ctx, int, int)
{
    DataPackHeader* h;
    switch (g_iDataBlockHeaderIndex) {
    case 0: h = &g_dataBlockHeader0; break;
    case 1: h = &g_dataBlockHeader1; break;
    case 2: h = &g_dataBlockHeader2; break;
    case 3: h = &g_dataBlockHeader3; break;
    default: return;
    }
    g_iDataBlockHeaderIndex++;
    File_Read(file, sizeof(DataPackHeader), h);
    DataPack_AlignToCDSectorSize_(file, sizeof(DataPackHeader));
    if (h->m_sndSize > 0) {
        u32 size = h->m_sndCount * 4;
        u8 status = 0;
        u32 pad = (size & 0x1F) == 0 ? 0 : 0x20 - (size & 0x1F);
        size += h->m_sndSize + pad;
        bVolatileNotified = 0;
        p->m_sndBlock = DataPack_CreateSoundMemory_(0, size + 0x60, 0, 0, (char*)&status, ctx);
        if (!p->m_sndBlock) {
            g_iDataBlockHeaderIndex--;
            return;
        }
        u32 data = AlignUp((u32)p->m_sndBlock, 6);
        u8* buf = (u8*)operator new(0x10000, __FILE__, 0x38D);
        if (buf) {
            for (u32 off = 0; off < size; off += 0x10000) {
                u32 left = size - off;
                u32 n = Min(0x10000, left);
                int r = File_Read(file, n, buf);
                if (bVolatileNotified || m_1014 || r < 0) {
                    operator delete[](buf);
                    m_1014 = 0;
                    g_iDataBlockHeaderIndex--;
                    return;
                }
                memcpy(PtrAdd(p->m_sndBlock, off), buf, n);
            }
            operator delete[](buf);
        } else
            File_Read(file, size, (void*)data);
        DataPack_AlignToCDSectorSize_(file, size);
        u32 end = AlignUp(data + h->m_sndCount * 4, 5);
        p->m_sndData = end;
        if (!bVolatileNotified)
            UpdatePointers((u32*)data, h->m_sndCount, (void*)end);
    }
    m_1014 = 0;
    g_iDataBlockHeaderIndex--;
}

// FUNCTION: PMR 0x004A35F0 // PSP: DataPack_Base::RefreshTextures(DataPack*, DataPack_SharedResourceExtractor*)
void DataPack_Base::RefreshTextures(DataPack* p, DataPack_SharedResourceExtractor* src)
{
    int base = p->m_base;
    Gfx::TexHeader* d = p->m_texDescs;
    u32 i;
    for (i = 0; i < p->m_texCount; i++, d++)
        p->m_tex[i] = Singleton<Gfx::GFX_Base>::pSingleton->LoadTexture(*(const Gfx::TexHeader*)d);
    for (i = 0; i < p->m_texFixCount; i++) {
        u32* pref = &p->m_texFixups[i].m_ref;
        u32 ref = *pref;
        u32 v;
        if (ref & 0xFFFF0000) {
            u32 id = ((u16*)pref)[1];
            int k = p->m_slots.m_s[0].m_id != id;
            if (!p->m_slots.m_s[k].m_pack) {
                int h = src->LoadSharedResources(p->m_slots.m_s[k].m_name, id, 0);
                p->m_slots.m_s[k].m_pack = src->InitializeSharedResources(h, 1);
            }
            v = p->m_slots.m_s[k].m_pack->m_tex[ref & 0xFFFF];
        } else
            v = p->m_tex[ref];
        *(u32*)(base + p->m_texFixups[i].m_offset) = v;
    }
}

// FUNCTION: PMR 0x004A36D0
void DataPack_Base::UnInitialize(DataPack* p)
{
    if (p->m_sounds) {
        DataPackLink* links = p->m_links;
        u32 i;
        for (i = 0; i < p->m_linkCount; i++)
            ShaderHolder_Unlink(links[i].m_key + p->m_base);
        for (i = 0; i < p->m_resCount; i++)
            ShaderHolder_Release(p->m_res[i].m_def);
        for (i = 0; i < p->m_texCount; i++)
            Singleton<Gfx::GFX_Base>::pSingleton->UnloadTexture(p->m_tex[i]);
    }
}

// FUNCTION: PMR 0x004A3750 // PSP: DataPack_Base::Initialize(DataPack*, DataPack_SharedResourceExtractor*)
void DataPack_Base::Initialize(DataPack* p, DataPack_SharedResourceExtractor* src)
{
    if (!p)
        return;
    int base = p->m_base;
    if (!base)
        return;
    RefreshTextures(p, src);
    u32 i;
    for (i = 0; i < p->m_sndFixCount; i++) {
        u32* pref = &p->m_sndFixups[i].m_ref;
        u32 ref = *pref;
        u32 v;
        if (ref & 0xFFFF0000) {
            u32 id = ((u16*)pref)[1];
            int k = p->m_slots.m_s[0].m_id != id;
            if (!p->m_slots.m_s[k].m_pack) {
                int h = src->LoadSharedResources(p->m_slots.m_s[k].m_name, id, 0);
                p->m_slots.m_s[k].m_pack = src->InitializeSharedResources(h, 1);
            }
            v = p->m_slots.m_s[k].m_pack->m_sounds[ref & 0xFFFF];
        } else
            v = p->m_sounds[ref];
        *(u32*)(base + p->m_sndFixups[i].m_offset) = v;
    }
    for (i = 0; i < p->m_resCount; i++) {
        DataPackShaderRef* r = &p->m_res[i];
        p->m_resIds[i] = ShaderHolder_Add(r->m_def);
    }
    for (i = 0; i < p->m_linkCount; i++)
        ShaderHolder_AddShape(p->m_links[i].m_key + base, p->m_resIds[p->m_links[i].m_index]);
}

#endif

// FUNCTION: PMR 0x004A3880
void DataPack_Base::ReleaseDataPack(DataPack* p)
{
    if (!p)
        return;
    UnInitialize(p);
#if defined(__LP64__) || defined(_WIN64)
    DataPack_ReleaseLoadedPack64(p);
#endif
    if (p->m_sounds) {
        u32 i = p->m_sndCount;
        while (i != 0) {
            u16 h = p->m_sounds[--i];
            if (h)
                FreeHandle4AD4C2(h);
        }
    }
    if (p->m_sounds) {
        operator delete[](p->m_sounds);
        p->m_sounds = 0;
    }
    if (p->m_sndBlock) {
        operator delete[](p->m_sndBlock);
        p->m_sndBlock = 0;
    }
    memset(p, 0, sizeof(DataPack));
}

void PackSeek(int file, u32 offset, int mode);
#if !defined(__LP64__) && !defined(_WIN64)
// FUNCTION: PMR 0x004A3900
void DataPack_Base::LoadQuadPack(int file, WGX_TileQuadrant* o, u32, DataPack_SharedResourceExtractor* src)
{
    DataPackFixup* ext = 0;
    if (o->m_28) {
        if (!o->m_skip)
            o->m_28 = 0;
        else {
            PackSeek(file, o->m_skip, 0);
            o->m_60 = operator new(o->m_size + 0x40, __FILE__, 0x4D9);
            if (o->m_60) {
                u8* data = (u8*)AlignUp((u32)o->m_60, 6);
                File_Read(file, o->m_size, data);
                o->m_def = (QuadPackHeader*)data;
                u32 off = 0x54;
                if (!o->m_def->m_hasData)
                    o->m_2c = 0;
                else {
                    u32 n;
                    if ((n = o->m_def->m_texFixCount) != 0) {
                        o->m_def->m_texFixups = (DataPackFixup*)PtrAdd(data, off);
                        off += n * 8;
                    }
                    if ((n = o->m_def->m_linkCount) != 0) {
                        u32 sz = n * 8;
                        if (n)
                            o->m_def->m_links = (DataPackLink*)PtrAdd(data, off);
                        off += sz;
                    }
                    if ((n = o->m_def->m_ptrFixCount) != 0) {
                        ext = (DataPackFixup*)PtrAdd(data, off);
                        off += n * 8;
                    }
                    u8* relocs = data + off;
                    o->m_base = (int)(data + off + o->m_def->m_relocCount * 4 + o->m_def->m_gap);
                    for (u32 i = 0; i < o->m_def->m_ptrFixCount; i++) {
                        u32* pr = &ext[i].m_ref;
                        int base = o->m_base;
                        if (*pr & 0xFFFF0000) {
                            u32 id = ((u16*)pr)[1];
                            QuadPackHeader* def = o->m_def;
                            int k = def->m_slots[0].m_id != id;
                            if (!def->m_slots[k].m_pack) {
                                int h = src->LoadSharedResources(def->m_slots[k].m_name, id, 0);
                                def->m_slots[k].m_pack = src->InitializeSharedResources(h, 1);
                            }
                            *(u32*)(base + pr[-1]) = ((u32*)def->m_slots[k].m_pack->m_base)[*pr & 0xFFFF];
                        } else
                            Relocate((int*)(base + ext[i].m_offset), base);
                    }
                    UpdatePointers((u32*)relocs, o->m_def->m_relocCount, (void*)o->m_base);
                    o->m_2c = ((int*)o->m_base)[0];
                    o->m_30 = ((int*)o->m_base)[1];
                }
            }
        }
    }
}

// FUNCTION: PMR 0x004A3AC0 // STANDIN: sound pad in identical arms (h->m_4c)
void DataPack_Base::LoadDataPack(int file, DataPack* p, u32 flags, int ctx, DataPack_SharedResourceExtractor* src, SoundBank3AC0* bank)
{
    if (flags & 8) {
        ReloadSoundFromDataPack(file, (DataPack*)p, flags, ctx, (int)src, (int)bank);
        return;
    }
    u32 idBytes = 0;
    u32 off = 0;
    u32 o = 0;
    DataPackHeader* h;
    switch (g_iDataBlockHeaderIndex) {
    case 0: h = &g_dataBlockHeader0; break;
    case 1: h = &g_dataBlockHeader1; break;
    case 2: h = &g_dataBlockHeader2; break;
    case 3: h = &g_dataBlockHeader3; break;
    default: return;
    }
    g_iDataBlockHeaderIndex++;
    memset(p, 0, sizeof(DataPack));
    File_Read(file, sizeof(DataPackHeader), h);
    DataPack_AlignToCDSectorSize_(file, sizeof(DataPackHeader));
    p->m_texFixCount = h->m_texFixCount;
    p->m_sndFixCount = h->m_sndFixCount;
    p->m_texCount = h->m_texCount;
    p->m_sndCount = h->m_sndDescCount;
    p->m_14 = h->m_28;
    p->m_resCount = h->m_resCount;
    p->m_linkCount = h->m_linkCount;
    p->m_54 = h->m_40;
    p->m_bankLoaded = 0;
    p->m_dataSize = h->m_dataSize;
    p->m_slots = h->m_slots;
    u32 fixBytes = (h->m_relocCount + h->m_ptrFixCount * 2) * 4;
    u32 size = h->m_dataSize + (p->m_texCount + (h->m_linkCount + h->m_sndFixCount + h->m_texFixCount) * 4 + 0x30 + p->m_resCount + p->m_sndCount) * 2 + fixBytes;
    u8* mem = (u8*)operator new(size, "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\DataGamePackLoad_Base.cpp", 0x216);
    if (mem) {
        idBytes = p->m_sndCount * 2;
        p->m_sounds = (u16*)mem;
        if (h->m_sndSize > 0) {
            u32 total = h->m_sndCount * 4;
            u8 status = 0;
            u32 pad;
            if (h->m_bankB)
                pad = (total & 0x1F) == 0 ? 0 : 0x20 - (total & 0x1F);
            else
                pad = (total & 0x1F) == 0 ? 0 : 0x20 - (total & 0x1F);
            total += h->m_sndSize + pad;
            p->m_sndBlock = DataPack_CreateSoundMemory_(mem, total + 0x60, size, idBytes, (char*)&status, ctx);
            if (!p->m_sndBlock) {
                g_iDataBlockHeaderIndex--;
                p->m_sounds = 0;
                operator delete[](mem);
                return;
            }
            u32 data = Align((u32)p->m_sndBlock, 6);
            File_Read(file, total, (void*)data);
            DataPack_AlignToCDSectorSize_(file, total);
            UpdatePointers((u32*)data, h->m_sndCount, (void*)(p->m_sndData = Align(data + h->m_sndCount * 4, 5)));
            p->m_sndDescs = h->m_sndDescs + p->m_sndData;
            if (h->m_bankA || (h->m_sndSize > 0 && h->m_sndFixCount == 0))
                p->m_bankA = p->m_sndData + h->m_bankA;
            if (h->m_bankB)
                p->m_bankB = p->m_sndData + h->m_bankB;
            p->m_sndSize = h->m_sndSize;
            DataPack_SoundCommitPointer_();
            if (p->m_bankA && p->m_bankB && (flags & 1)) {
                if (bank)
                    bank->Load(p->m_bankA, p->m_bankB);
                p->m_bankLoaded = 1;
            }
            u8* desc = (u8*)p->m_sndDescs;
            for (u32 i = 0; i < p->m_sndCount; i++, desc += 0x20) {
                if (flags & 1)
                    p->m_sounds[i] = SoundLoad_4AD4B2(desc);
                else
                    p->m_sounds[i] = 0;
                if (p->m_sounds[i] == 0 && (flags & 1)) {
                    char msg[256];
                    sprintf(msg, "Could not load the SFX, out of sound space.  SFX size = %d\n", *(u32*)(desc + 4));
                    Log_45B1F0(msg);
                }
            }
            if (status) {
                operator delete[](p->m_sndBlock);
                p->m_sndBlock = 0;
                p->m_sndData = 0;
                p->m_sndDescs = 0;
                p->m_bankA = 0;
                p->m_bankB = 0;
            }
            DataPack_FinalizeSoundLoad_((DataPack*)p);
        }
        p->m_tex = (u16*)(mem + idBytes);
        off = idBytes + p->m_texCount * 2;
        p->m_resIds = (u16*)(mem + off);
        u32 blk = Align((u32)mem + p->m_resCount * 2 + off, 6);
        u32 tbl = (h->m_linkCount + h->m_sndFixCount + h->m_texFixCount) * 8;
        u32 pad = (tbl & 0x1F) == 0 ? 0 : 0x20 - (tbl & 0x1F);
        File_Read(file, h->m_dataSize + pad + tbl + fixBytes, (void*)blk);
        p->m_texFixups = (DataPackFixup*)blk;
        o = h->m_texFixCount * 8;
        p->m_links = (DataPackLink*)(blk + o);
        o += h->m_linkCount * 8;
        p->m_sndFixups = (DataPackFixup*)(blk + o);
        o += h->m_sndFixCount * 8;
        p->m_base = blk + o;
        o += h->m_dataSize + pad;
        p->m_base = Align(p->m_base, 5);
        DataPackFixup* fix = (DataPackFixup*)PtrAdd(blk, o);
        u32 relocs = (u32)(fix + h->m_ptrFixCount);
        for (u32 n = 0; n < h->m_ptrFixCount; n++) {
            u32* ref = &fix[n].m_ref;
            if (*ref & 0xFFFF0000) {
                u32 id = ((u16*)ref)[1];
                int k = p->m_slots.m_s[0].m_id != id;
                DataPack** pp = &p->m_slots.m_s[k].m_pack;
                if (!*pp && src) {
                    int hd = src->LoadSharedResources(p->m_slots.m_s[k].m_name, id, 0);
                    *pp = src->InitializeSharedResources(hd, 1);
                }
                *(u32*)(fix[n].m_offset + p->m_base) = ((u32*)(*pp)->m_base)[*ref & 0xFFFF];
            } else {
                u32* q = (u32*)(fix[n].m_offset + p->m_base);
                Relocate(q, p->m_base);
            }
        }
        UpdatePointers((u32*)relocs, h->m_relocCount, (void*)p->m_base);
        p->m_4c = h->m_2c + p->m_base;
        p->m_res = (DataPackShaderRef*)(h->m_res + p->m_base);
        p->m_texDescs = (Gfx::TexHeader*)(h->m_texDescs + p->m_base);
        p->m_58 = h->m_44 + p->m_base;
    }
    g_iDataBlockHeaderIndex--;
}
#endif

int File_Open(unsigned int device, const char* path, unsigned int mode, int* size);
bool KeepPacksOpen_4063C0();
// FUNCTION: PMR 0x004A3FB0 // PSP: DataPack_Base::LoadFile(const char*, DataPack*, unsigned int, unsigned int, unsigned int*, unsigned int, DataPack_SharedResourceExtractor*, SoundManager*)
bool DataPack_Base::LoadFile(const char* name, DataPack* pack, u32 index, u32 id, u32*, u32 flags, DataPack_SharedResourceExtractor* src, SoundManager* bank)
{
    char path[256];
    DataPack_ConstructPlatformFileName_(name, path, 0x80);
    DataPackDir* e;
    if (!((m_handle == -1 || (e = &m_entries[index])->m_name) && (e = &m_entries[index], !strcmp(e->m_name, name)))) {
        for (u32 i = 0; i < m_count; i++) {
            const char* n = m_entries[i].m_name;
            if (i != index && n && !strcmp(n, name)) {
                *e = m_entries[i];
                if (m_handle && m_cur == i)
                    m_cur = index;
                else if (m_cur == index) {
                    File_Close(m_handle);
                    m_handle = -1;
                    m_cur = m_count;
                }
                break;
            }
        }
    }
    int size = 0x1000;
    if (m_handle == -1 || !m_entries[index].m_name || strcmp(m_entries[index].m_name, name)
        || (m_cur != index && strcmp(m_entries[index].m_name, m_entries[m_cur].m_name))) {
        if (m_handle != -1) {
            File_Close(m_handle);
            m_cur = m_count;
        }
        sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Opening data pack: " << path << sbi::endl;
        m_handle = File_Open(0, path, 0, &size);
        if (m_handle == -1) {
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Could not open data pack: " << path << sbi::endl;
            return false;
        }
        m_cur = index;
    }
    if (!m_entries[index].m_name || strcmp(m_entries[index].m_name, name)) {
        int n = size < 0x1000 ? size : 0x1000;
        DataPackFileHeader* h = &m_hdr;
        File_Read(m_handle, n, h);
        if (h->m_magic0 != 0x20100A0 || h->m_magic1 != 0x40100AF) {
            File_Close(m_handle);
            m_cur = m_count;
            m_handle = -1;
            return false;
        }
        if (h->m_version != 0x10B) {
            if (h->m_version < 0x10B) {
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << name << " - Pack file is out of date.  Pack file: " << h->m_version << ", Code: " << 0x10B << sbi::endl;
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Repack the data using the latest Braincore" << sbi::endl;
            } else {
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << name << " - Executable is out of date. Pack file: " << h->m_version << ", Code: " << 0x10B << sbi::endl;
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Get the latest code and rebuild" << sbi::endl;
            }
            File_Close(m_handle);
            m_cur = m_count;
            m_handle = -1;
            return false;
        }
        m_entries[index].m_count = m_hdr.m_count;
        memcpy(&m_entries[index], m_hdr.m_dir, m_entries[index].m_count * sizeof(DataPackDirEntry));
        if (strlen(name) >= 0x4C) {
            strncpy(m_entries[index].m_name, name, 0x4C);
            m_entries[index].m_name[0x4B] = 0;
        } else
            strcpy(m_entries[index].m_name, name);
    }
    if (!(flags & 4)) {
        bool found = false;
        for (u32 i = 0; i < m_entries[index].m_count; i++) {
            DataPackDirEntry* d = &m_entries[index].m_dir[i];
            if (d->m_index == index && d->m_id == id) {
                if (m_entries[index].m_dir[i].m_type != 0x10B) {
                    File_Close(m_handle);
                    m_cur = m_count;
                    m_handle = -1;
                    return false;
                }
                found = true;
                PackSeek(m_handle, m_entries[index].m_dir[i].m_offset + m_entries[index].m_count * sizeof(DataPackDirEntry) + 0x10, 0);
                break;
            }
        }
        if (!found) {
            File_Close(m_handle);
            m_cur = m_count;
            m_handle = -1;
            return false;
        }
        LoadDataPack(m_handle, (DataPack*)pack, flags, index, (DataPack_SharedResourceExtractor*)src, (SoundBank3AC0*)bank);
    }
    if (!KeepPacksOpen_4063C0() && (flags & 2) && m_handle > 0) {
        File_Close(m_handle);
        m_handle = -1;
        m_cur = m_count;
    }
    return true;
}

extern "C" int RandomArraySelection(u32 n);
// FUNCTION: PMR 0x004A44D0 // PSP: DataPack_Base::GetDataPackIDs(char*, unsigned int, unsigned int*, unsigned int, DataPack_Base::EDataPackSortType)
u32 DataPack_Base::GetDataPackIDs(char* name, u32 entry, u32* out, u32 max, int order)
{
    u32 n = 0;
    u32 i, j;
    u32 keys[150];
    if (LoadFile(name, 0, entry, 0, 0, 4, 0, 0)) {
        for (i = 0; i < m_entries[entry].m_count; i++) {
            if (n >= max)
                break;
            if (m_entries[entry].m_dir[i].m_index == entry) {
                keys[n] = m_entries[entry].m_dir[i].m_key;
                out[n] = m_entries[entry].m_dir[i].m_id;
                n++;
            }
        }
        switch (order) {
        case 1:
            for (u32 k = n; k > 0; k--) {
                i = RandomArraySelection(n);
                j = RandomArraySelection(n);
                u32 t = out[i];
                out[i] = out[i];
                out[j] = t;
            }
            break;
        case 2:
            for (i = 0; i < n; i++)
                for (j = i + 1; j < n; j++)
                    if (keys[j] < keys[i]) {
                        u32 t = out[i];
                        out[i] = out[j];
                        out[j] = t;
                        u32 k = keys[i];
                        keys[i] = keys[j];
                        keys[j] = k;
                    }
            break;
        }
    }
    return n;
}
