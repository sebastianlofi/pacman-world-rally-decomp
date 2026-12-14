#include "pmr/types.h"
#include "pmr/Memory.h"
#line 4 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\MatrixCache.cpp"

struct CacheSlot4A07B0 { __w64 int m_owner; __w64 unsigned int m_data[2]; };
struct MatrixCacheData
{
    CacheSlot4A07B0* m_slots4;
    CacheSlot4A07B0* m_slots16;
    CacheSlot4A07B0* m_slots64;
    CacheSlot4A07B0* m_slots128;
    void* m_matrices;
    void* m_extras;
    u32 m_count4;
    u32 m_count16;
    u32 m_count64;
    u32 m_count128;
};
// GLOBAL: PMR 0x0081CD74
MatrixCacheData g_MatrixCacheData;
// FUNCTION: PMR 0x004A0700
void FreeCache4A0700()
{
    if (g_MatrixCacheData.m_slots4) { operator delete[](g_MatrixCacheData.m_slots4); g_MatrixCacheData.m_slots4 = 0; }
    if (g_MatrixCacheData.m_slots16) { operator delete[](g_MatrixCacheData.m_slots16); g_MatrixCacheData.m_slots16 = 0; }
    if (g_MatrixCacheData.m_slots64) { operator delete[](g_MatrixCacheData.m_slots64); g_MatrixCacheData.m_slots64 = 0; }
    if (g_MatrixCacheData.m_slots128) { operator delete[](g_MatrixCacheData.m_slots128); g_MatrixCacheData.m_slots128 = 0; }
    if (g_MatrixCacheData.m_matrices) { operator delete[](g_MatrixCacheData.m_matrices); g_MatrixCacheData.m_matrices = 0; }
    operator delete[](g_MatrixCacheData.m_extras);
    g_MatrixCacheData.m_extras = 0;
    g_MatrixCacheData.m_count4 = 0;
    g_MatrixCacheData.m_count16 = 0;
    g_MatrixCacheData.m_count64 = 0;
    g_MatrixCacheData.m_count128 = 0;
}

// FUNCTION: PMR 0x004A07B0 // PSP: MatrixCache_Get(unsigned int, void*)
__w64 unsigned int* MatrixCache_Get(u32 size, __w64 int owner)
{
    __w64 unsigned int* r = 0;
    u32 i;
    if (size > 0x40) {
        for (i = 0; i < g_MatrixCacheData.m_count128; i++) {
            if (g_MatrixCacheData.m_slots128[i].m_owner == 0) {
                g_MatrixCacheData.m_slots128[i].m_owner = owner;
                r = g_MatrixCacheData.m_slots128[i].m_data;
                break;
            }
        }
    } else if (size > 0x10) {
        for (i = 0; i < g_MatrixCacheData.m_count64; i++) {
            if (g_MatrixCacheData.m_slots64[i].m_owner == 0) {
                g_MatrixCacheData.m_slots64[i].m_owner = owner;
                r = g_MatrixCacheData.m_slots64[i].m_data;
                break;
            }
        }
    } else if (size > 4) {
        for (i = 0; i < g_MatrixCacheData.m_count16; i++) {
            if (g_MatrixCacheData.m_slots16[i].m_owner == 0) {
                g_MatrixCacheData.m_slots16[i].m_owner = owner;
                r = g_MatrixCacheData.m_slots16[i].m_data;
                break;
            }
        }
    } else {
        for (i = 0; i < g_MatrixCacheData.m_count4; i++) {
            if (g_MatrixCacheData.m_slots4[i].m_owner == 0) {
                g_MatrixCacheData.m_slots4[i].m_owner = owner;
                r = g_MatrixCacheData.m_slots4[i].m_data;
                break;
            }
        }
    }
    return r;
}

// FUNCTION: PMR 0x004A08E0 // PSP: MatrixCache_Free(Gfx::AnimFrame*)
bool MatrixCache_Free(__w64 unsigned int* data)
{
    bool found = false;
    u32 i;
    for (i = 0; !found && i < g_MatrixCacheData.m_count128; i++) {
        if (g_MatrixCacheData.m_slots128[i].m_data == data) {
            g_MatrixCacheData.m_slots128[i].m_owner = 0;
            found = true;
        }
    }
    for (i = 0; !found && i < g_MatrixCacheData.m_count64; i++) {
        if (g_MatrixCacheData.m_slots64[i].m_data == data) {
            g_MatrixCacheData.m_slots64[i].m_owner = 0;
            found = true;
        }
    }
    for (i = 0; !found && i < g_MatrixCacheData.m_count16; i++) {
        if (g_MatrixCacheData.m_slots16[i].m_data == data) {
            g_MatrixCacheData.m_slots16[i].m_owner = 0;
            found = true;
        }
    }
    for (i = 0; !found && i < g_MatrixCacheData.m_count4; i++) {
        if (g_MatrixCacheData.m_slots4[i].m_data == data) {
            g_MatrixCacheData.m_slots4[i].m_owner = 0;
            found = true;
        }
    }
    return found;
}

void* operator new(size_t size, const char* file, int line);

// FUNCTION: PMR 0x004A09D0
void MatrixCache_Create(u32 n4, u32 n16, u32 n64, u32 n128)
{
    if (g_MatrixCacheData.m_slots4)
        FreeCache4A0700();
    g_MatrixCacheData.m_slots4 = (CacheSlot4A07B0*)operator new(n4 * sizeof(CacheSlot4A07B0), __FILE__, 0x51);
    g_MatrixCacheData.m_slots16 = (CacheSlot4A07B0*)operator new(n16 * sizeof(CacheSlot4A07B0), __FILE__, 0x53);
    g_MatrixCacheData.m_slots64 = (CacheSlot4A07B0*)operator new(n64 * sizeof(CacheSlot4A07B0), __FILE__, 0x55);
    g_MatrixCacheData.m_slots128 = (CacheSlot4A07B0*)operator new(n128 * sizeof(CacheSlot4A07B0), __FILE__, 0x57);
    u32 total = n4 * 4 + n16 * 16 + n64 * 64 + n128 * 128;
    g_MatrixCacheData.m_matrices = operator new(total * 0x40, __FILE__, 0x59);
    g_MatrixCacheData.m_extras = operator new(total * 0x10, __FILE__, 0x5B);
    g_MatrixCacheData.m_count4 = n4;
    g_MatrixCacheData.m_count16 = n16;
    g_MatrixCacheData.m_count64 = n64;
    g_MatrixCacheData.m_count128 = n128;

    u8* mats = (u8*)g_MatrixCacheData.m_matrices;
    u8* extra = (u8*)g_MatrixCacheData.m_extras;
    u32 i;
    for (i = 0; i < n4; i++) {
        g_MatrixCacheData.m_slots4[i].m_data[0] = (__w64 unsigned int)mats;
        g_MatrixCacheData.m_slots4[i].m_data[1] = (__w64 unsigned int)extra;
        g_MatrixCacheData.m_slots4[i].m_owner = 0;
        mats += 4 * 0x40;
        extra += 4 * 0x10;
    }
    for (i = 0; i < n16; i++) {
        g_MatrixCacheData.m_slots16[i].m_data[0] = (__w64 unsigned int)mats;
        g_MatrixCacheData.m_slots16[i].m_data[1] = (__w64 unsigned int)extra;
        g_MatrixCacheData.m_slots16[i].m_owner = 0;
        mats += 16 * 0x40;
        extra += 16 * 0x10;
    }
    for (i = 0; i < n64; i++) {
        g_MatrixCacheData.m_slots64[i].m_data[0] = (__w64 unsigned int)mats;
        g_MatrixCacheData.m_slots64[i].m_data[1] = (__w64 unsigned int)extra;
        g_MatrixCacheData.m_slots64[i].m_owner = 0;
        mats += 64 * 0x40;
        extra += 64 * 0x10;
    }
    for (i = 0; i < n128; i++) {
        g_MatrixCacheData.m_slots128[i].m_data[0] = (__w64 unsigned int)mats;
        g_MatrixCacheData.m_slots128[i].m_data[1] = (__w64 unsigned int)extra;
        g_MatrixCacheData.m_slots128[i].m_owner = 0;
        mats += 128 * 0x40;
        extra += 128 * 0x10;
    }
}
