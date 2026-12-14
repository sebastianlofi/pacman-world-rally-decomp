#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/TimeHandler.h"

#include <string.h>
#line 7 "C:\\Projects_PMR\\BSLibs\\Engine\\Core\\ShaderHolder.cpp"

void* operator new(size_t size, const char* file, int line);

struct ShaderAnim { u32 m_count; u8 pad4[sizeof(void*) == 8 ? 0xF : 7]; u8 m_b; };
struct ShaderDef { u8 m_type; u8 m_frame; u16 m_2; ShaderAnim* m_4; u32 m_8; __w64 unsigned int m_c; u32 m_10; __w64 unsigned int m_14; u32 m_18; __w64 unsigned int m_1c; u32 m_20; };
struct ShaderFlags { u32 bits; void Set(u32 f) { bits |= f; } bool Test(int bit) const { return (bits >> bit) & 1; } };
struct Shader
{
    ShaderDef* m_def;
    ShaderFlags m_flags;
    u8 m_8[0x24];
    u32 m_2c;
    u8 pad30[4];
    u8 m_34;
    u8 pad35[3];
    u16 m_frame;
    u8 pad3a[6];
    u8 m_40;
    u8 pad41[7];
    float m_u;
    float m_v;
    u8 pad50[0x10];
    u8 m_60;
    u8 pad61[0x1B];
    u8 m_7c;
    u8 pad7d[0x13];
    u8 m_90;
    u8 pad91[0xF];
    int m_refs;
    Shader() { m_flags.bits = 0; }
};
struct ShaderLink { __w64 int m_key; Shader* m_res; };
struct ShaderHolder
{
    Shader* m_items[0x40];
    Shader m_res[0x40];
    ShaderLink m_links[0x96];
    u32 m_count;
    u32 m_linkCount;
};
// GLOBAL: PMR 0x0081CD70
ShaderHolder* g_pShaderHolder;

// FUNCTION: PMR 0x004A0220 // PSP: ShaderHolder_Destroy()
void ShaderHolder_Destroy()
{
    if (g_pShaderHolder) {
        operator delete[](g_pShaderHolder);
        g_pShaderHolder = 0;
    }
}

// FUNCTION: PMR 0x004A0240 // PSP: ShaderHolder_Init()
void ShaderHolder_Init() { g_pShaderHolder->m_count = 0; g_pShaderHolder->m_linkCount = 0; }

// FUNCTION: PMR 0x004A0260
void ShaderHolder_Release(ShaderDef* def)
{
    if (!g_pShaderHolder)
        return;
    for (u32 i = 0; i < g_pShaderHolder->m_count; i++) {
        if (g_pShaderHolder->m_items[i]->m_def == def) {
            if (--g_pShaderHolder->m_items[i]->m_refs == 0) {
                g_pShaderHolder->m_count--;
                g_pShaderHolder->m_items[i] = g_pShaderHolder->m_items[g_pShaderHolder->m_count];
            }
            return;
        }
    }
}

// FUNCTION: PMR 0x004A02D0 // PSP: ShaderHolder_AddShape(Gfx::DrawCmd*, unsigned int)
void ShaderHolder_AddShape(__w64 int key, u32 index)
{
    if (key && index < g_pShaderHolder->m_count) {
        for (u32 i = 0; i < g_pShaderHolder->m_linkCount; i++) {
            if (g_pShaderHolder->m_links[i].m_key == key)
                return;
        }
        u32 n = g_pShaderHolder->m_linkCount++;
        g_pShaderHolder->m_links[n].m_key = key;
        g_pShaderHolder->m_links[n].m_res = g_pShaderHolder->m_items[index];
    }
}

// FUNCTION: PMR 0x004A0340
void ShaderHolder_Unlink(__w64 int key)
{
    if (!g_pShaderHolder)
        return;
    for (u32 i = 0; i < g_pShaderHolder->m_linkCount; i++) {
        if (g_pShaderHolder->m_links[i].m_key == key) {
            g_pShaderHolder->m_linkCount--;
            g_pShaderHolder->m_links[i] = g_pShaderHolder->m_links[g_pShaderHolder->m_linkCount];
            return;
        }
    }
}

// FUNCTION: PMR 0x004A03B0
u32 ShaderHolder_Add(ShaderDef* def)
{
    u32 n = g_pShaderHolder->m_count;
    u32 slot = (u32)-1;
    u32 i;
    for (i = 0; i < n; i++) {
        if (g_pShaderHolder->m_items[i]->m_def == def)
            return i;
    }
    for (i = 0; i < 0x40; i++) {
        if (g_pShaderHolder->m_res[i].m_refs == 0) {
            slot = i;
            break;
        }
    }
    Shader* r = &g_pShaderHolder->m_res[slot];
    g_pShaderHolder->m_items[n] = r;
    r->m_def = def;
    r->m_40 = 1;
    r->m_60 = 1;
    r->m_90 = 1;
    r->m_7c = 1;
    r->m_flags.bits = 0;
    if (def->m_8 > 1)
        r->m_flags.Set(1);
    if (def->m_4->m_count > 0)
        r->m_flags.Set(2);
    if (def->m_10 > 1)
        r->m_flags.Set(4);
    if (def->m_20 > 1)
        r->m_flags.Set(8);
    if (def->m_18 > 1)
        r->m_flags.Set(0x10);
    r->m_refs = 1;
    return g_pShaderHolder->m_count++;
}

struct ShaderUV { float u, v; };
struct ShaderTarget { ShaderFlags m_dirty; ShaderFlags m_used; ShaderUV m_uv; u32 m_frame; u32 m_color; };
namespace Gfx { struct DrawCmd { static u32 mask[]; }; }
void ExtractTextureKey(ShaderAnim* anim, u16* frame, float t);
void ExtractColorKey(const void* curve, void* state, float t);
void ExtractPointKey(const void* curve, void* state, float t);
// FUNCTION: PMR 0x004A0480 // PSP: ShaderHolder_Heartbeat()
void ShaderHolder_Heartbeat()
{
    float t = g_fDeltaTimeMS ;
    u32 i;
    for (i = 0; i < g_pShaderHolder->m_count; i++) {
        if (g_pShaderHolder->m_items[i]->m_flags.Test(1)) {
            switch (g_pShaderHolder->m_items[i]->m_def->m_type) {
            case 0: {
                u16 old = g_pShaderHolder->m_items[i]->m_frame;
                ExtractTextureKey(g_pShaderHolder->m_items[i]->m_def->m_4, &g_pShaderHolder->m_items[i]->m_frame, t);
                if (old != g_pShaderHolder->m_items[i]->m_frame && g_pShaderHolder->m_items[i]->m_def->m_4->m_b) {
                    g_pShaderHolder->m_items[i]->m_34 = 1;
                    g_pShaderHolder->m_items[i]->m_60 = 1;
                    g_pShaderHolder->m_items[i]->m_90 = 1;
                    g_pShaderHolder->m_items[i]->m_7c = 1;
                }
                break;
            }
            case 1:
                g_pShaderHolder->m_items[i]->m_frame = 1;
                break;
            case 2:
                g_pShaderHolder->m_items[i]->m_frame = g_pShaderHolder->m_items[i]->m_def->m_frame;
                break;
            }
        }
        if (g_pShaderHolder->m_items[i]->m_flags.Test(0))
            ExtractColorKey(&g_pShaderHolder->m_items[i]->m_def->m_8, g_pShaderHolder->m_items[i]->m_8, t);
        if (g_pShaderHolder->m_items[i]->m_flags.Test(2))
            ExtractPointKey(&g_pShaderHolder->m_items[i]->m_def->m_10, &g_pShaderHolder->m_items[i]->m_u, t);
    }
    for (i = 0; i < g_pShaderHolder->m_linkCount; i++) {
        Shader* s = g_pShaderHolder->m_links[i].m_res;
        ShaderTarget* dst = (ShaderTarget*)g_pShaderHolder->m_links[i].m_key;
        u16 frame = s->m_frame;
        if (frame) {
            dst->m_dirty.Set(1);
            dst->m_used.Set(1);
            dst->m_frame = frame;
        }
        if (s->m_flags.Test(0)) {
            u32 color = s->m_2c;
            dst->m_dirty.Set(Gfx::DrawCmd::mask[1]);
            dst->m_used.Set(Gfx::DrawCmd::mask[1]);
            dst->m_color = color;
        }
        if (s->m_flags.Test(2)) {
            ShaderUV uv;
            uv.u = s->m_u;
            uv.v = 1.0f - s->m_v;
            dst->m_dirty.Set(2);
            dst->m_used.Set(2);
            dst->m_uv = uv;
        }
    }
}

// FUNCTION: PMR 0x004A0660
void ShaderHolder_Create()
{
    if (g_pShaderHolder)
        operator delete[](g_pShaderHolder);
    g_pShaderHolder = new(__FILE__, 0x5F) ShaderHolder;
    memset(g_pShaderHolder, 0, sizeof(ShaderHolder));
    g_pShaderHolder->m_count = 0;
    g_pShaderHolder->m_linkCount = 0;
}

// FUNCTION: PMR 0x004a06f0 sym=?C4A06F0_Empty@@
void C4A06F0_Empty() {}

#if !defined(_MSC_VER)
#include <stddef.h>
static_assert(offsetof(ShaderDef, m_4) == 0x8 && offsetof(ShaderDef, m_8) == 0x10 && offsetof(ShaderDef, m_10) == 0x20 && offsetof(ShaderDef, m_20) == 0x40, "native ShaderDef");
static_assert(offsetof(ShaderAnim, m_b) == 0x13, "native ShaderAnim");
#endif
