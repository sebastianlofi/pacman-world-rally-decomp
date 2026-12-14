#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/TimeHandler.h"
#include <stdio.h>
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/InterfaceManager_Process.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/VSlots.h"

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();
#define VSLOTS16(a) VSLOTS4(a##0) VSLOTS4(a##1) VSLOTS4(a##2) VSLOTS4(a##3)

// Vectors and models as the remaining functions use them.
class __declspec(align(16)) SpVec { public: void Set(const void* p); float x, y, z, w; };
struct SpModel;

struct C454DE0_Vec2 { float x, y; C454DE0_Vec2() {} };
class __declspec(align(16)) C454DE0_Vec4 { public: C454DE0_Vec4(float x, float y, float z, float w); float x, y, z, w; };
struct C454DE0_Color { u8 r, g, b, a; C454DE0_Color(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; } };
namespace Gfx { class Text
{
public:
    Text(bool screen);
#if defined(_MSC_VER)
    C454DE0_Vec2 GetPrintSize(const char* s, __w64 int flags);
#else
    Vector2 GetPrintSize(const char* s, u32* visible) const;
    C454DE0_Vec2 GetPrintSize(const char* s, int flags) { Vector2 v = GetPrintSize(s, (u32*)0); C454DE0_Vec2 r; __builtin_memcpy(&r, &v, sizeof r); return r; }
#endif
#if defined(_MSC_VER)
    float Print(const char* s, __w64 int len);
#else
    float Print(const char* s, u32 len);
#endif
    u32 m_0;
    u32 m_4;
    u32 m_8;
    u32 m_c;
    u32 pad10[12];
    float m_x, m_y;
    u32 pad48[2];
}; }
struct Matrix; struct SpColor; union TuColor; struct TuRect;
namespace Gfx { class GFX_Base
{
public:
    void SetTextColor(C454DE0_Color c);
    float FindMinCameraDistSquared(const float* pos);
    int FrustumSphereTestAny(const float* pos, float radius);
    void DrawShape(SpModel* m, const Matrix& mat, SpColor c);
    void ReleaseFont(u32 id);
    void AddAmbientLight(TuColor c);
    void AddDirectionalLight(TuColor c, const TuRect& r);
#if defined(_MSC_VER)
    void AddSpotLight(TuColor c, const void* uv, u32 tex, const TuRect& r, u32 flags);
#else
    void AddSpotLight(TuColor c, const void* uv, float range, const TuRect& r, float angle);
#endif
    void NewLightState();
}; }
class InterfaceManager_Process_2
{
public:
    void RenderBox(const C454DE0_Vec4* p, float w, float h, C454DE0_Color color);
    void RenderSafeFrames();
};
// FUNCTION: PMR 0x00454DE0 // PSP: InterfaceManager_Process::RenderSafeFrames()
void InterfaceManager_Process_2::RenderSafeFrames()
{
    C454DE0_Vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
    Gfx::Text t1(0);
    Gfx::Text t2(0);
    C454DE0_Color white(255, 255, 255, 255);
    C454DE0_Color green(0, 255, 0, 255);
    RenderBox(&pos, 640.0f, 480.0f, white);
    pos.y = 20.0f;
    pos.x = 20.0f;
    RenderBox(&pos, 600.0f, 440.0f, green);
    t1.m_4 = 0;
    t1.m_c = 5;
    t2.m_4 = 0;
    t2.m_c = 5;
    Singleton<Gfx::GFX_Base>::pSingleton->SetTextColor(white);
    char buf[16];
    sprintf(buf, "640 x 480");
    C454DE0_Vec2 size = t1.GetPrintSize(buf, 0);
    t1.m_x = 320.0f;
    t1.m_y = 480.0f - size.y;
    t1.Print(buf, strlen(buf));
    Singleton<Gfx::GFX_Base>::pSingleton->SetTextColor(green);
    sprintf(buf, "600 x 440");
    t2.m_x = 320.0f;
    t2.m_y = 460.0f - size.y;
    t2.Print(buf, strlen(buf));
}

extern "C" void ExtractF32Key(const void* keys, void* out, float t);
struct C456E90_VarTable;
struct C457D10_Cond { u8 m_type; u8 pad[sizeof(void*) == 8 ? 0x37 : 0x23]; };
struct C4577E0_Rule { u32 m_type; void* m_4; u32 m_8; u32 m_c; void* m_10; u32 m_condCount; C457D10_Cond* m_conds; };
struct C457D10_RuleList { u32 m_count; C4577E0_Rule* m_rules; };
struct C457D10_VarOp { u32 m_var; u8 m_op[4]; int m_val[4]; };
struct C457D10_Info
{
    u8 m_pr; u8 m_keys[4]; u8 m_5; u8 pad6[2];
    u32 m_opCount; C457D10_VarOp* m_ops;
    u8 m_10[sizeof(void*) == 8 ? 0x10 : 8];
    u8 m_18[sizeof(void*) == 8 ? 0x10 : 8];
    C457D10_RuleList m_rules;
};
struct C457D10_Rec { const char* m_name; u32 m_id; };
struct C4577E0_PartDef { u8 pad[sizeof(void*) == 8 ? 0x38 : 0x20]; C457D10_Info* m_info; u8 pad24[sizeof(void*) == 8 ? 0x90 - 0x40 : 100 - 0x24]; };
struct C459EB0_Script
{
    u8 m_0; u8 m_mode; u16 m_kind; C456E90_VarTable* m_vars; u32 m_ruleCount; C4577E0_Rule* m_rules; u32 m_priority;
    u8 pad14[8]; __w64 unsigned int m_sound; u32 m_20; __w64 unsigned int m_24, m_28;
    union { u8 m_curve[0x18]; struct { u32 m_fadeCount; void* m_fade; __w64 unsigned int m_34; C457D10_Rec* m_38; float m_3c; u32 m_40; }; };
    u32 m_partCount; C4577E0_PartDef* m_partDefs;
    C457D10_RuleList* Rules() { return (C457D10_RuleList*)&m_ruleCount; }
};
struct C459EB0_Event { u32 m_slot; u16 m_type; u16 m_kind; u16 m_8; u16 m_a; u8 padc[0x18]; u32 m_24; u8 m_28; u8 pad29[0x3C - 0x29]; int* m_vars; u8 pad40[4]; };
class InterfaceManager_Process_2;
typedef void (*C459EB0_Callback)(InterfaceManager_Process_2* r, C459EB0_Event* e, void* arg);
struct C456E90_VarDef { u8 pad[PMR_VIEW_SIZE(4, 8)]; u8 m_4; u8 pad5[3]; int m_8; u8 padc[PMR_VIEW_SIZE(0x21 - 0xC, 0x29 - 0x10)]; u8 m_21; u8 pad22[PMR_VIEW_SIZE(2, 6)]; };
struct C456E90_VarTable { u32 m_count; C456E90_VarDef* m_defs; };
struct C4577E0_PartInfo { u8 pad[sizeof(void*) == 8 ? 0x30 : 0x1C]; u8 m_1c; u8 pad1d[sizeof(void*) == 8 ? 7 : 3]; union { u8* m_20; C457D10_Info* m_info; };
    u8 pad24[sizeof(void*) == 8 ? 0x61 - 0x40 : 0x39 - 0x24]; u8 m_39; };
struct C457D10_Ctx { __w64 unsigned int m_0; u32 m_slot; u32 pad8[PMR_VIEW_SIZE(11, 15)]; };
#if !defined(_MSC_VER)
static_assert(sizeof(C457D10_Ctx) == 0x48 && __builtin_offsetof(C457D10_Ctx, m_slot) == 8, "ThingInterfaceInfo natively (Thing_Base.cpp)");
#endif
typedef InterfaceData C459EB0_Slot;
class C459EB0_Thing { public: virtual void F0(); virtual void F1(); virtual u8* GetMatrix(); };
struct C459EB0_Rig { u8 pad[PMR_PLAYER_THING]; C459EB0_Thing* m_44; };
class C459EB0_Cam : public C459EB0_Thing { public: u8 pad4[PMR_THING_PLAYER - sizeof(void*)]; C459EB0_Rig* m_28; };
#if !defined(_MSC_VER) || defined(__clang__)
static_assert(__builtin_offsetof(C459EB0_Rig, m_44) == PMR_PLAYER_THING && __builtin_offsetof(C459EB0_Cam, m_28) == PMR_THING_PLAYER, "C459EB0 views: Player_Base / Thing_Base");
#endif
class FileStreaming_Process { public: int GetPackID(__w64 unsigned int a, u32 b, u32 c); bool ReleaseAllDataPacks(u32 key, bool force); };
class Triggers_Process { public: void MissionObjectives_SaveState(); };
struct C458F60_Item { u32 m_0; u32 m_4; };
struct C458F60_ItemList { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; u32 m_count; C458F60_Item** m_items; };   // TACScript_Root (its objectives)
struct C458F60_Track { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; C458F60_ItemList* m_18; };                // WorldData::m_tac
struct C458F60_Course { u8 pad[PMR_WORLD_DATA]; C458F60_Track* m_2c; };                            // World_Process::m_2c
class SoundManager { public: void PlaySong(); };
typedef void (*C456E90_Callback)(InterfaceManager_Process_2* r, u32 slot, u32 arg);
struct C456E90_Time
{
    float x, y;
    C456E90_Time() {}
    C456E90_Time(const C456E90_Time& o) { x = o.x; y = o.y; }
    C456E90_Time& operator=(const C456E90_Time& o) { x = o.x; y = o.y; return *this; }
};
class StateManager { public: void RestoreState(); };
class C458F60_Src { public: virtual StateManager* Get(); };
struct C458F60_Net { u32 m_0; C458F60_Src* m_4; };
struct C458F60_Action;
class ProcessManager;
inline void InterfaceManager_Process::AddPart(C459EB0_Slot* s, C4577E0_PartDef* def) { u32 n = s->m_used++; s->m_parts[n].Initialize(m_processes, s, (Script_Elements*)def, m_objectCounter, n); }
inline void InterfaceManager_Process::StartTimed(__w64 unsigned int id, u32 queued, __w64 unsigned int ops, C456E90_Time t, __w64 unsigned int e)
{
    int n = -1;
    if (!queued) {
        n = CreateInterface(id, e, 0, 0);
        if (t.x != 0.0f || t.y != 0.0f)
            Follow(n, t.x, t.y);
    }
    InterfaceUpdateData(n, ops);
}
inline void InterfaceManager_Process::Follow(u32 n, float a, float b)
{
#if defined(_MSC_VER)
    C459EB0_Slot* c = &m_slots[n];
#else
    // Original bug: ButtonAction's case 31 uses CreateInterface's result unchecked, -1 while the script is being
    // released, and writes slot -1 (the end of m_blocks). The index is taken as signed, so this build writes the
    // same slot as the PC game.
    C459EB0_Slot* c = &m_slots[(int)n];
#endif
    c->m_92 = 1;
    c->m_60 = a;
    c->m_64 = b;
    c->m_68 = 0;
}
// FUNCTION: PMR 0x00459EB0 // PSP: InterfaceManager_Process::Heartbeat(ProcessManager*)
void InterfaceManager_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        float dt = g_fDeltaTimeMS;
        for (u32 i = 0; i < 0x46; i++) {
            C459EB0_Slot* s = &m_slots[i];
            if (s->m_used && !s->m_93 && !s->m_95) {
                if (s->m_callback2) {
                    ExtractF32Key(s->m_script->m_curve, s->m_curve, dt);
                    C459EB0_Event e;
                    e.m_slot = s->m_index;
                    e.m_type = 0xC;
                    e.m_kind = s->m_script->m_kind;
                    s->m_callback2((InterfaceManager_Process_2*)this, &e, s->m_callbackArg);
                }
                MoveInterface(s, dt);
            }
        }
        MoveAllParticles();
        if (m_countdown > 0)
            m_countdown -= g_iDeltaTimeMS;
        C459EB0_Cam* c = m_cam;
        if (c) {
            u8* m;
            C459EB0_Thing* t = 0;
            if (c->m_28)
                t = c->m_28->m_44;
            if (t)
                m = t->GetMatrix();
            else
                m = c->GetMatrix();
            m_target = m + 0x30;
        }
        UpdateButtonValues();
    }
}

// FUNCTION: PMR 0x00456E90 // PSP: InterfaceManager_Process::ReleaseInterface(unsigned int)
void InterfaceManager_Process::ReleaseInterface(u32 slot)
{
    if (slot < 0x46) {
        C459EB0_Slot* s = &m_slots[slot];
        if (s->m_used) {
            RemoveOrder(slot);
            if (s->m_callback2) {
                C459EB0_Event e;
                e.m_slot = s->m_index;
                e.m_type = 5;
                e.m_kind = 0;
                e.m_8 = 0;
                e.m_24 = 0;
                e.m_a = 0;
                e.m_28 = 0;
                s->m_callback2((InterfaceManager_Process_2*)this, &e, s->m_callbackArg);
            }
            for (u32 i = 0; i < s->m_used; i++) {
                InterfaceObject* p = &s->m_parts[i];
                switch (p->m_type) {
                case 4:
                    Unmark(p);
                    break;
                case 3:
                    if (p->m_240)
                        p->m_240 = 0;
                    break;
                case 6:
                    if (&m_slots[p->m_slot] != s)
                        ReleaseInterface(p->m_slot);
                    break;
                case 5:
                    for (int k = 0; k < 3; k++)
                        if (p->m_textures[k])
                            Singleton<Gfx::GFX_Base>::pSingleton->ReleaseFont(p->m_textures[k]);
                    break;
                case 7:
                    if (p->m_260)
                        Thing_SoundSequence_Stop(FxCtx(), (Thing_Base*)p->m_264);
                    FileStreaming()->ReleaseAllDataPacks(m_c94b0, 1);
                    break;
                case 14:
                    p->m_100.Release();
                    if (p->m_sound) {
                        Thing_SoundSequence_Stop(FxCtx(), (Thing_Base*)p->m_sound);
                        p->m_sound = 0;
                        p->m_218u = 0;
                    }
                    break;
                }
            }
            C456E90_VarTable* vt = s->m_script->m_vars;
            for (u32 j = 0; j < vt->m_count; j++) {
                C456E90_VarDef* d = &vt->m_defs[j];
                if (!d->m_4 && d->m_21)
                    d->m_8 = s->m_vars[j];
                vt = s->m_script->m_vars;
            }
            if (m_c9384 && m_c937c) {
                FileStreaming()->GetPackID((__w64 unsigned int)m_c937c, m_c94b4, m_c9380);
                FileStreaming()->ReleaseAllDataPacks(m_c94b4, 1);
                m_c937c = 0;
            }
            if (m_onRelease)
                m_onRelease((InterfaceManager_Process_2*)this, slot, m_onReleaseArg);
            ReleaseInterfaceObjects(m_slots[slot].m_parts);
            if ((__w64 unsigned int)s->m_script == m_timers[0].m_id) {
                for (u32 i = 0; i != 9; ++i)
                    m_timers[i] = m_timers[i + 1];
                memset(&m_timers[9], 0, sizeof(m_timers[9]));
                if (m_timers[0].m_id) {
                    StartTimed(m_timers[0].m_id, 0, m_timers[0].m_ops, *(C456E90_Time*)m_timers[0].m_pos, m_timers[0].m_4);
                }
            }
            s->m_used = 0;
        }
    }
}

struct C4577E0_Src { u8 pad[PMR_VIEW_SIZE(0x48, 0x70)]; u32 m_48; u8 m_4c; void Fill(C457D10_Ctx* c); };
extern "C" void C455170_Callback(InterfaceManager_Process_2* r, C459EB0_Event* e, void* arg);
// FUNCTION: PMR 0x004577E0 // PSP: InterfaceManager_Process::CreateInterface(Script_Interface*, Player_Base*, void (*)(InterfaceManager_Process*, InterfaceCallbackData*, void*), void*) // STANDIN: dead two-arm switch (0) before the rule loop
u32 InterfaceManager_Process::CreateInterface(C459EB0_Script* sc, C4577E0_Src* src, C459EB0_Callback cb, void* arg)
{
    u32 r = 0xFFFFFFFF;
    if (sc) {
        u32 best = 0xFFFFFFFF;
        if (sc == m_c2088s) {
            m_c2088s = 0;
        } else {
            C459EB0_Slot* s = 0;
            u32 idx = 0xFFFFFFFF;
            u32 i;
            for (i = 0; i < 0x46; i++) {
                if (m_slots[i].m_used == 0) {
                    s = &m_slots[i];
                    idx = i;
                    break;
                }
            }
            if (s) {
                s->m_parts = GetInterfaceObjects(sc->m_partCount);
                if (s->m_parts) {
                    s->m_190 = sc->m_20;
                    s->m_9a = 0;
                    s->m_93 = 0;
                    s->m_used = 0;
                    s->m_src = src;
                    s->m_c = 0;
                    s->m_script = sc;
                    s->m_74 = 0;
                    s->m_callback2 = cb;
                    s->m_callbackArg = arg;
                    s->m_18 = 0;
                    s->m_8e = 0;
                    s->m_8f = 0;
                    s->m_97 = 0;
                    s->m_94 = 0;
                    s->m_90 = 0;
                    s->m_91 = 0;
                    s->m_92 = 0;
                    s->m_60 = 0;
                    s->m_64 = 0;
                    s->m_20 = 0;
                    s->m_1c = 0;
                    s->m_fill = 0;
                    s->m_95 = 0;
                    s->m_158u = 0;
                    if (src)
                        s->m_96 = src->m_4c;
                    else
                        s->m_96 = m_ctx[0];
                    s->m_index = (u8)i;
                    s->m_98 = 0;
                    s->m_99 = 0;
                    s->m_7c = 500.0f;
                    s->m_10 = 0;
                    s->m_180 = 1;
                    ExtractF32Key(sc->m_curve, s->m_curve, 0);
                    switch (sc->m_mode) {
                    case 0:
                        s->m_16ci = -1;
                        break;
                    case 1:
                        s->m_16ci = 0;
                        break;
                    case 2:
                        s->m_16ci = 1;
                        break;
                    case 3:
                        s->m_16ci = 2;
                        break;
                    case 4:
                        s->m_16ci = 3;
                        break;
                    default:
                        s->m_16ci = -2;
                        break;
                    }
                    AddInterfaceToRender(i, sc->m_priority);
                    s->m_varCount = sc->m_vars->m_count;
                    UpdateVariables(s, (u32)1, (__w64 unsigned int)0, (u32)0);
                    switch (sc->m_kind) {
                    case 8:
                        s->m_callback2 = C455170_Callback;
                        s->m_callbackArg = 0;
                        break;
                    case 7:
                        if (GameSettings())
                            GameSettings()->GetSaveGameName((u32*)s->m_vars);
                        break;
                    }
                    for (i = 0; i < sc->m_partCount; i++)
                        AddPart(s, &sc->m_partDefs[i]);
                    SetLoadState(s, 0);
                    u32 k;
                    switch (0) { case 1: m_c9384 = 0; break; case 2: m_c9384 = 1; break; }
                    for (k = 0; k < s->m_script->m_ruleCount; k++) {
                        if (s->m_script->m_rules[k].m_type == 0x401) {
                            s->m_20 = &s->m_script->m_rules[k];
                            s->m_1c = (float)(u32)s->m_script->m_rules[k].m_8;
                            break;
                        }
                    }
                    bool found = false;
                    for (k = 0; k < s->m_used; k++) {
                        InterfaceObject* p = &s->m_parts[k];
                        if (p->m_partInfo->m_1c) {
                            u8 pr = *p->m_partInfo->m_20;
                            if (pr > 0 && pr < best && pr >= s->m_96) {
                                best = pr;
                                s->m_c = p;
                                found = true;
                            }
                        }
                    }
                    if (s->m_96 > 1) {
                        u32 best2 = 0xFFFFFFFF;
                        for (k = 0; k < s->m_used; k++) {
                            InterfaceObject* p = &s->m_parts[k];
                            if (p->m_partInfo->m_1c) {
                                u8 pr = *p->m_partInfo->m_20;
                                if (pr > 0 && pr < best2 && pr >= s->m_96) {
                                    best2 = pr;
                                    s->m_c = p;
                                    found = true;
                                }
                            }
                        }
                    }
                    if (found == true)
                        ExecuteActions(s, s->m_c->m_partInfo->m_20 + (sizeof(void*) == 8 ? 0x18 : 0x10));   // (C457D10_Info::m_10)
                    if (s->m_callback2) {
                        C459EB0_Event e;
                        e.m_slot = s->m_index;
                        e.m_kind = sc->m_kind;
                        e.m_vars = s->m_vars;
                        e.m_type = 3;
                        e.m_a = 0;
                        e.m_28 = 0;
                        s->m_callback2((InterfaceManager_Process_2*)this, &e, s->m_callbackArg);
                        if (e.m_a) {
                            for (k = 0; k < s->m_used; k++) {
                                InterfaceObject* p = &s->m_parts[k];
                                if (p->m_partInfo->m_1c && *p->m_partInfo->m_20 == e.m_a)
                                    s->m_c = p;
                            }
                        }
                    }
                    PreprocessInterface(s);
                    PauseInterface(0, s->m_index);
                    UpdateVariables(s, (u32)1, (__w64 unsigned int)0, (u32)0);
                    r = idx;
                }
            }
        }
    }
    return r;
}

#if defined(_MSC_VER)
extern "C" void Thing_SoundSequence_Play(void* ctx, __w64 unsigned int id, u32 a, u32 b, C4577E0_Src* src);
#else
static inline void Thing_SoundSequence_Play(void* ctx, __w64 unsigned int id, u32 a, u32 b, C4577E0_Src* src)
{
    Thing_SoundSequence_Play((ThingManager_Process*)ctx, (Script_Sound_Sequence*)id, (Vector*)(unsigned long long)a, (char)b, (Player_Base*)src);
}
#endif
extern "C" void C458F60_Select(C458F60_Item* it, int on);
struct C458F60_Ref
{
    u8 m_indirect; u8 pad[3]; int m_value;
    __forceinline int Get(C459EB0_Slot* s) { if (m_indirect) return s->m_vars[m_value]; return m_value; }
};
struct C458F60_Op { u8 m_var; u8 pad[3]; int m_delta; };
#if defined(_MSC_VER)
template<class T> struct C458F60_Ptr32 { typedef T* P; };
#else
template<class T> struct C458F60_Raw32 { u32 v; operator T*() const { return (T*)(__w64 unsigned int)v; } };
template<class T> struct C458F60_Ptr32 { typedef C458F60_Raw32<T> P; };
#endif
struct C458F60_Action
{
    u8 m_type; u8 m_flags; u16 m_2;
    C459EB0_Script* m_script;
    union { C458F60_Ref** m_refs; C458F60_Ref* m_ref; };
    C458F60_Ptr32<u8>::P m_bytes;
    C458F60_Ptr32<char>::P m_10;
    int m_14;
    __w64 unsigned int m_sound;
    u32 m_opCount;
    C458F60_Ptr32<C458F60_Op>::P m_ops;
};
struct C458F60_Event
{
    u32 m_slot; u16 m_type; u16 m_kind; u16 m_8; u16 m_a; u8 padc[0x14]; int m_20; __w64 int m_24; u8 m_28; u8 m_29; u8 m_2a; u8 pad2b[5];
    u32 m_30, m_34, m_38; int* m_vars; u16 m_40; u8 pad42[2];
};
typedef void (*C458F60_Callback)(InterfaceManager_Process* r, C458F60_Event* e, void* arg);
// FUNCTION: PMR 0x00458F60 // PSP: InterfaceManager_Process::ButtonAction(InterfaceData*, InterfaceObject*, Script_Interface_Triggers*, Script_Ele_Button_Info*, unsigned short)
int InterfaceManager_Process::ButtonAction(C459EB0_Slot* s, InterfaceObject* p, __w64 unsigned int r, C458F60_Action* act, u16 arg)
{
    bool fired = false;
    if (p && !p->m_partInfo->m_20[5] && p->m_partInfo->m_39) {
        p->SetState(s, 3, 0);
        fired = true;
    }
    void* fx = FxCtx();
    GameSettings_Process* rules = GameSettings();
    C458F60_Course* course = (C458F60_Course*)World();
    Triggers_Process* map = Triggers();
    if (act->m_sound)
        Thing_SoundSequence_Play(fx, act->m_sound, 0, 0, s->m_src);
    s->m_91 = 0;
    for (u32 i = 0; i < act->m_opCount; i++) {
        if (act->m_ops[i].m_var < s->m_varCount) {
            u32 v = act->m_ops[i].m_var;
            SetVar(s, v, s->m_vars[v] + act->m_ops[i].m_delta);
            ClampVariable(s, v);
            CheckConditions(s, p);
        }
    }
    u8 t = act->m_type;
    switch (t) {
    case 1:
    case 32: {
        C458F60_Event e = {0};
        if (s->m_8f) {
            if (t != 32)
                return 1;
            s = &m_slots[s->m_parent];
        }
        e.m_slot = s->m_index;
        e.m_kind = act->m_2;
        e.m_type = 0xF;
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        e.m_20 = 0;
        if (act->m_script)
            e.m_40 = act->m_script->m_kind;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        e.m_vars = s->m_vars;
        if (s->m_callback2) {
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
            if (e.m_20 == 0xB)
                break;
        }
        if (act->m_sound)
            Thing_SoundSequence_Play(fx, act->m_sound, 0, 0, s->m_src);
        s->m_8c = act->m_flags;
        s->m_74 = act->m_script;
        if (!fired && s->m_74) {
            SetLoadState(s, 1);
            if (s->m_8c & 1) {
                s->m_14 = 0;
                return 0;
            }
        }
        if (s->m_74)
            return 0;
        break;
    }
    case 3: {
        if (s->m_script->m_kind == 2) {
            if (rules && rules->GetCodeVariable(0xC9, s->m_96, 0, 0, 0) != 3)
                return 0;
        } else if (s->m_script->m_kind == 3 && rules && rules->GetCodeVariable(0xC9, s->m_96, 0, 0, 0) != 3)
            return 0;
        if (s->m_8f)
            return 0;
        C458F60_Event e;
        e.m_slot = s->m_index;
        e.m_kind = act->m_2;
        e.m_8 = arg;
        e.m_type = 0x10;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        e.m_40 = 0xFFFF;
        e.m_20 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        e.m_vars = s->m_vars;
        if (s->m_callback2) {
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
            if (e.m_20 == 0xB)
                return 1;
        }
        if (!GetCurrentGameState())
            SignalGameStateChange((InterfaceManager_StateTypes)1);
        SetLoadState(s, 1);
        if (s->m_8c & 1)
            s->m_14 = 0;
        return 0;
    }
    case 4: {
        C458F60_Event e;
        e.m_slot = s->m_index;
        e.m_type = 0;
        e.m_kind = act->m_2;
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        e.m_20 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        if ((!s->m_callback2 || (((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg), e.m_24 != -1)) &&
            act->m_sound && !e.m_28)
            Thing_SoundSequence_Play(fx, act->m_sound, 0, 0, s->m_src);
        if (e.m_20 == 4) {
            SetLoadState(s, 1);
            MoveInterface(s, 0);
            return 1;
        }
        if (e.m_24 == 0)
            return 1;
        if (e.m_24 != -1) {
            s->m_8c = act->m_flags;
            s->m_74 = (C459EB0_Script*)e.m_24;
            if (!fired) {
                SetLoadState(s, 1);
                if (s->m_8c & 1)
                    s->m_14 = 0;
            }
            return 0;
        }
    }
    case 2: {
        C458F60_Event e;
        u32 depth = s->m_90;
        e.m_slot = s->m_index;
        e.m_type = 0xF;
        e.m_kind = act->m_2;
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        e.m_20 = 0;
        if (depth > 0 && s->m_stack.e[depth - 1])
            e.m_40 = s->m_stack.e[depth - 1]->m_kind;
        else
            e.m_40 = 0xFFFF;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        e.m_vars = s->m_vars;
        if (s->m_callback2) {
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
            if (e.m_20 == 0xB)
                break;
        }
        Backup_Key(s, r, act->m_flags);
        return 0;
    }
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 30: {
        C458F60_Event e;
        e.m_slot = s->m_index;
        if (t == 7) {
            if (rules)
                rules->EndLevel(1, (u8)act->m_2);
        } else if (t == 8) {
            if (rules)
                rules->EndLevel(0, (u8)act->m_2);
        } else if (t == 6 || t == 30) {
            int a = 0;
            int b = 0;
            if (t == 6) {
                if (act->m_refs[0]->m_indirect)
                    a = s->m_vars[act->m_refs[0]->m_value];
                else
                    a = act->m_refs[0]->m_value;
                if (act->m_refs[1]->m_indirect)
                    b = s->m_vars[act->m_refs[1]->m_value];
                else
                    b = act->m_refs[1]->m_value;
            } else if (rules) {
                rules->GetLoadedProgression(&a, &b);
                if (b >= 99)
                    b -= 99;
            }
            if (rules)
                rules->SetProgressionScriptID(a, b);
            e.m_type = 6;
            SignalGameStateChange((InterfaceManager_StateTypes)1);
        } else if (t == 9) {
            e.m_kind = act->m_2;
            e.m_type = 9;
            ReleaseInterface(e.m_slot);
            SignalGameStateChange((InterfaceManager_StateTypes)0);
            return 1;
        } else if (t == 10) {
            e.m_type = 10;
            e.m_kind = act->m_2;
            if (rules)
                rules->RestartCurrentLevel();
        }
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        e.m_20 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        if ((!s->m_callback2 || (((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg), e.m_24 != -1)) &&
            act->m_sound && !e.m_28)
            Thing_SoundSequence_Play(fx, act->m_sound, 0, 0, s->m_src);
        if (e.m_20 == 4) {
            SetLoadState(s, 1);
            MoveInterface(s, 0);
            return 1;
        }
        if (e.m_24 == 0)
            return 1;
        if (e.m_24 == -1)
            return 1;
        s->m_8c = act->m_flags;
        s->m_74 = (C459EB0_Script*)e.m_24;
        if (!fired) {
            SetLoadState(s, 1);
            if (s->m_8c & 1)
                s->m_14 = 0;
        }
        return 0;
    }
    case 13: {
        C458F60_Event e;
        e.m_slot = s->m_index;
        e.m_kind = act->m_2;
        e.m_type = 0xD;
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        u8* b = act->m_bytes;
        e.m_30 = b[0];
        e.m_34 = b[1];
        e.m_38 = b[2];
        e.m_vars = s->m_vars;
        if (s->m_callback2)
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
        break;
    }
    case 14: {
        C458F60_Event e;
        e.m_slot = s->m_index;
        e.m_kind = act->m_2;
        e.m_type = 0xE;
        e.m_8 = arg;
        e.m_24 = 0;
        e.m_a = 0;
        e.m_28 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        e.m_30 = act->m_bytes[0];
        e.m_vars = s->m_vars;
        if (s->m_callback2)
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
        break;
    }
    case 11:
        ExecuteActions(s, act->m_script);
        break;
    case 15: {
        int a = act->m_refs[0]->Get(s);
        int b = act->m_refs[1]->Get(s);
        if (rules)
            rules->SetProgressionScriptID(a, b);
        break;
    }
    case 16: {
        C458F60_Event e = {0};
        e.m_slot = s->m_index;
        e.m_kind = act->m_2;
        e.m_type = 0x11;
        e.m_8 = arg;
        e.m_24 = (__w64 int)s->m_script;
        e.m_a = 0;
        e.m_28 = 0;
        if (s->m_c && s->m_c->m_partInfo)
            e.m_a = *s->m_c->m_partInfo->m_20;
        if (s->m_callback2)
            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
        if (e.m_20 == 4) {
            ReleaseInterface(s->m_index);
            if (rules) {
                rules->SetMovieToPlay((char*)act->m_10, 0, 0);
                SignalGameStateChange((InterfaceManager_StateTypes)2);
            }
        }
        break;
    }
    case 17: {
        C4577E0_Src* src = s->m_src;
        if (src) {
            int v = act->m_ref->Get(s);
            if (v)
                src->m_48 |= 2;
            else
                src->m_48 &= ~2;
        }
        break;
    }
    case 18:
        if (rules)
            rules->SetCodeVariable(0x1F7, 0, act->m_2, 0, 0, 0);
        break;
    case 19:
        if (rules)
            rules->SaveProfile(1, 1);
        break;
    case 20:
        if (rules)
            rules->LoadProfile(1, 1);
        break;
    case 40:
        if (rules) {
            int q = rules->GetCodeVariable(0x1F7, 0, 0, 0, 0);
            rules->GetMemoryCardStatus(q, 1);
        }
        break;
    case 41:
        if (rules) {
            u32 v;
            rules->GetDefaultMemoryCardStatus(&v, 1);
        }
        break;
    case 21:
        if (rules)
            rules->SetSaveGameName((u32*)&s->m_vars[act->m_2]);
        break;
    case 22: {
        int v = 0;
        if (rules)
            v = rules->GetCodeVariable(0xCF, 0, 0, 0, 0);
        int m = act->m_14;
        int d;
        if (m >= 100)
            d = -s->m_vars[m - 100];
        else
            d = m;
        v += d;
        if (v > 100)
            v = 100;
        else if (v < 0)
            v = 0;
        if (rules)
            rules->SetCodeVariable(0xCF, 0, v, 0, 0, 0);
        break;
    }
    case 23: {
        int v = 0;
        if (rules)
            v = rules->GetCodeVariable(0xD0, 0, 0, 0, 0);
        int m = act->m_14;
        int d;
        if (m >= 100)
            d = -s->m_vars[m - 100];
        else
            d = m;
        v += d;
        if (v > 100)
            v = 100;
        else if (v < 0)
            v = 0;
        if (rules)
            rules->SetCodeVariable(0xD0, 0, v, 0, 0, 0);
        break;
    }
    case 34: {
        int v = 0;
        if (rules)
            v = rules->GetCodeVariable(0xD9, 0, 0, 0, 0);
        int m = act->m_14;
        int d;
        if (m >= 200)
            d = -s->m_vars[m - 200];
        else
            d = m;
        v += d;
        if (v > 200)
            v = 200;
        else if (v <= 0)
            v = 1;
        if (rules)
            rules->SetCodeVariable(0xD9, 0, v, 0, 0, 0);
        break;
    }
    case 24:
        if (rules)
            rules->SaveProfile(1, 0);
        break;
    case 25:
        SignalGameStateChange((InterfaceManager_StateTypes)3);
        break;
    case 27:
        s->m_98 = 1;
        s->m_99 = 0;
        break;
    case 28:
        if (rules)
            rules->FormatMemoryCard();
        break;
    case 42:
        if (rules)
            rules->RefreshMemoryCardState();
        break;
    case 29:
        if (s->m_4 == 2)
            rules->SetCodeVariable(0x198, 0, 1, 0, 0, 0);
        break;
    case 31: {
        u32 i;
        for (i = 0; i < 0x46; i++) {
            if (m_slots[i].m_used > 0 && m_slots[i].m_script == act->m_script)
                break;
        }
        if (i == 0x46) {
            u32 n = CreateInterface(act->m_script, 0, 0, 0);
            Follow(n, s->m_60, s->m_64);
        }
        break;
    }
    case 33:
        if (rules)
            rules->DeleteGameFile();
        break;
    case 35:
        if (rules)
            rules->PauseGame(1, 0);
        break;
    case 36:
        if (rules)
            rules->PauseGame(0, 0);
        break;
    case 37:
        if (map)
            map->MissionObjectives_SaveState();
        break;
    case 38: {
        C458F60_Net* n = m_net;
        if (n) {
            StateManager* sub = n->m_4->Get();
            sub->RestoreState();
        }
        break;
    }
    case 39:
        if (course) {
            C458F60_Track* tr = course->m_2c;
            if (tr && m_net && act->m_2 < s->m_varCount) {
                C458F60_ItemList* l = tr->m_18;
                if (l) {
                    for (u32 i = 0; i < l->m_count; i++)
                        l->m_items[i]->m_4 = 0;
                    C458F60_Item* it = l->m_items[s->m_vars[act->m_2]];
                    if (it)
                        C458F60_Select(it, 1);
                    m_net->m_4->Get()->RestoreState();
                }
            }
        }
        break;
    case 12:
    case 26:
        break;
    default:
        ButtonAction_Internal(s, p, (Script_Interface_Triggers*)r, (Script_Ele_Button_Info*)act, arg);
        break;
    }
    return 1;
}

extern "C" void AudioLib_SetMasterVolume(int a, int b, int ms);
// FUNCTION: PMR 0x00457D10 // PSP: InterfaceManager_Process::MoveInterface(InterfaceData*, float)
void InterfaceManager_Process::MoveInterface(C459EB0_Slot* s, float dt)
{
    if (!s->m_used)
        return;
    if (s->m_99) {
        s->m_98 = 0;
        s->m_99 = 0;
    }
    if (s->m_1c != 0.0f) {
        if (dt < s->m_1c)
            s->m_1c -= dt;
        else {
            s->m_1c = 0;
            PlayEvent(s, 0, s->m_20, 0xFFFF);
        }
    }
    u32 fade = s->m_10;
    if (fade) {
        if (fade > dt)
            s->m_10 = fade - (int)dt;
        else {
            if (Sound())
                Sound()->PlaySong();
            AudioLib_SetMasterVolume(1, 0, (int)(s->m_script->m_3c * 32767.0f));
            s->m_10 = 0;
        }
    }
    switch (s->m_4) {
    case 0:
        if (s->m_14 > dt)
            s->m_14 -= (int)dt;
        else {
            s->m_14 = 0;
            SetLoadState(s, 2);
            if (s->m_callback2) {
                C458F60_Event e;
                e.m_slot = s->m_index;
                e.m_type = 4;
                e.m_kind = 0;
                e.m_8 = 0;
                e.m_24 = 0;
                e.m_a = 0;
                e.m_28 = 0;
                ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
            }
        }
        break;
    case 1:
        if (s->m_14 > dt)
            s->m_14 -= (int)dt;
        else {
            s->m_14 = 0;
            if (s->m_18)
                Thing_SoundSequence_Stop(FxCtx(), (Thing_Base*)s->m_18);
            if (s->m_74) {
                u8 depth = s->m_90;
                u8 linked = s->m_91;
                u8 flags = s->m_8c;
                u32 owner = s->m_16ci;
                u8 pr = 0;
                C459EB0_Script* cur = s->m_script;
                if (s->m_c)
                    pr = *s->m_c->m_partInfo->m_20;
                const char* name = m_name;
                if (name) {
                    C457D10_Rec* r = s->m_74->m_38;
                    if (!r || !r->m_name || (!strcmp(name, r->m_name) && m_c9380 == r->m_id))
                        m_c9384 = 0;
                }
                ReleaseInterface(s->m_index);
                s->m_used = 1;
                C459EB0_Slot* t = &m_slots[CreateInterface(s->m_74, s->m_src, s->m_callback2, s->m_callbackArg)];
                t->m_stack = s->m_stack;
                t->m_prs = s->m_prs;
                s->m_used = 0;
                m_c9384 = 1;
                if (!t->m_94)
                    SetInput(t->m_index, owner);
                if (!linked) {
                    bool found = false;
                    u8 j;
                    for (j = 0; j < t->m_script->m_ruleCount; j++) {
                        if (found)
                            break;
                        for (u8 k = 0; k < t->m_script->m_rules[j].m_condCount; k++) {
                            if (found)
                                break;
                            if (t->m_script->m_rules[j].m_conds[k].m_type == 2)
                                found = true;
                        }
                    }
                    for (u8 d = 0; d < t->m_script->m_partCount; d++) {
                        if (found)
                            break;
                        C457D10_Info* info = t->m_script->m_partDefs[d].m_info;
                        if (info) {
                            for (j = 0; j < t->m_script->m_partDefs[d].m_info->m_rules.m_count; j++) {
                                if (found)
                                    break;
                                for (u8 k = 0; k < t->m_script->m_partDefs[d].m_info->m_rules.m_rules[j].m_condCount; k++) {
                                    if (found)
                                        break;
                                    if (t->m_script->m_partDefs[d].m_info->m_rules.m_rules[j].m_conds[k].m_type == 2)
                                        found = true;
                                }
                            }
                        }
                    }
                    if (found) {
                        for (u8 i = 0; i < depth; i++) {
                            if (t->m_stack.e[i] == s->m_script) {
                                depth = i;
                                break;
                            }
                        }
                        t->m_stack.e[depth] = cur;
                        t->m_prs.e[depth] = pr;
                        t->m_90 = depth + 1;
                    }
                } else {
                    u8 want = t->m_prs.e[depth];
                    for (u32 i = 0; i < t->m_used; i++) {
                        InterfaceObject* q = &t->m_parts[i];
                        if (q->m_partInfo->m_1c && *q->m_partInfo->m_20 == want) {
                            t->m_c = q;
                            UpdateVariables(t, (u32)0, (__w64 unsigned int)0, (u32)0);
                            break;
                        }
                    }
                    t->m_90 = depth;
                }
                if (flags & 2)
                    SetLoadState(t, 2);
                return;
            }
            if (!s->m_8f) {
                ReleaseInterface(s->m_index);
                return;
            }
        }
        break;
    case 3:
        if (s->m_14 > dt)
            s->m_14 -= (int)dt;
        else {
            s->m_c->SetState(s, 2, 0);
            if (s->m_74) {
                SetLoadState(s, 1);
                if (s->m_8c & 1) {
                    s->m_14 = 0;
                    return;
                }
            } else
                SetLoadState(s, 2);
        }
        break;
    }
    u32 i;
    C457D10_Ctx c;
    memset(&c, 0, sizeof(c));
    c.m_slot = s->m_index;
    if (s->m_src)
        s->m_src->Fill(&c);
    else if (s->m_fill)
        s->m_fill(this, &c);
    for (i = 0; i < s->m_used; i++) {
        InterfaceObject* p = &s->m_parts[i];
        if (!s->m_parts[i].m_208) {
            if (p->m_partInfo->m_20 && s->m_parts[i].m_248 > dt)
                s->m_parts[i].m_248 -= (int)dt;
            else if (p->m_partInfo->m_20 && !p->m_20b) {
                p->m_248 = 0;
                s->m_parts[i].m_20b = 1;
                u32 k = 0;
                C457D10_Info* info = s->m_parts[i].m_partInfo->m_info;
                for (; k < s->m_parts[i].m_partInfo->m_info->m_rules.m_count; k++) {
                    if (info->m_rules.m_rules[k].m_8 > 0) {
                        PlayEvent(s, &s->m_parts[i], &info->m_rules.m_rules[k], 0xFFFF);
                        s->m_parts[i].m_248 = s->m_parts[i].m_partInfo->m_info->m_rules.m_rules[k].m_8;
                        s->m_parts[i].m_20b = 0;
                        break;
                    }
                }
            }
        }
        s->m_parts[i].Move(s, &c, dt);
    }
    bool done = false;
    if ((s->m_4 == 2 || s->m_4 == 0) && s->m_7c > 0.0f) {
        if (s->m_7c > dt) {
            s->m_7c -= (float)(int)dt;
            UpdateVariables(s, 0, (__w64 unsigned int)&c, 0);
            for (i = 0; i < s->m_used; i++)
                CheckConditions(s, &s->m_parts[i]);
            ProcessInput(s, 0, s->m_script->Rules(), 0);
            done = true;
        } else
            s->m_7c = 0;
    }
    for (i = 0; i < s->m_used; i++) {
        if (s->m_parts[i].m_21c != 3)
            s->m_parts[i].PostMove(s);
    }
    if (done)
        return;
    if (s->m_4 == 2 && s->m_7c == 0.0f) {
        InterfaceObject* own = s->m_c;
        InterfaceObject* bp = 0;
        u16 sel = 0;
        u8 changed = 0;
        if (own && own->m_208) {
            u32 best = 0xFFFFFFFF;
            u32 pr = *own->m_partInfo->m_20;
            for (i = 0; i < s->m_used; i++) {
                InterfaceObject* q = &s->m_parts[i];
                if (!q->m_208 && q->m_partInfo->m_1c) {
                    u8 b = *q->m_partInfo->m_20;
                    if (b > 0 && b < best) {
                        best = b;
                        bp = q;
                    }
                }
            }
            if (best != 0xFFFFFFFF) {
                s->m_c = bp;
                SetObjectReactive(s, pr, best);
            }
        }
        UpdateVariables(s, 0, (__w64 unsigned int)&c, 0);
        u8 p2 = GetButtonPress(s->m_16ci, 2);
        u8 p3 = GetButtonPress(s->m_16ci, 3);
        u8 p1 = GetButtonPress(s->m_16ci, 1);
        u8 p0 = GetButtonPress(s->m_16ci, 0);
        for (i = 0; s->m_c; i++) {
            C457D10_Info* info = own->m_partInfo->m_info;
            if (i >= info->m_opCount)
                break;
            u32 var = info->m_ops[i].m_var;
            if (var < s->m_varCount) {
                int val;
                u8 op;
                if (p2) {
                    val = own->m_partInfo->m_info->m_ops[i].m_val[0];
                    op = own->m_partInfo->m_info->m_ops[i].m_op[0];
                } else if (p3) {
                    val = own->m_partInfo->m_info->m_ops[i].m_val[1];
                    op = own->m_partInfo->m_info->m_ops[i].m_op[1];
                } else if (p1) {
                    val = own->m_partInfo->m_info->m_ops[i].m_val[2];
                    op = own->m_partInfo->m_info->m_ops[i].m_op[2];
                } else if (p0) {
                    val = own->m_partInfo->m_info->m_ops[i].m_val[3];
                    op = own->m_partInfo->m_info->m_ops[i].m_op[3];
                } else
                    break;
                int cur = s->m_vars[var];
                switch (op) {
                case 0:
                    SetVar(s, var, cur + val);
                    break;
                case 1:
                    SetVar(s, var, cur - val);
                    break;
                case 2:
                    SetVar(s, var, cur * val);
                    break;
                case 3:
                    SetVar(s, var, cur / val);
                    break;
                case 4:
                    SetVar(s, var, val);
                    break;
                case 6:
                    SetVar(s, var, 1);
                    break;
                case 7:
                    SetVar(s, var, 0);
                    break;
                }
                ClampVariable(s, var);
                changed = 1;
            }
        }
        for (i = 0; i < s->m_used; i++) {
            u8 was = s->m_parts[i].m_208;
            CheckConditions(s, &s->m_parts[i]);
            if (!s->m_parts[i].m_208 && was) {
                s->m_parts[i].Move(s, &c, dt);
                s->m_parts[i].PostMove(s);
            }
        }
        if (!ProcessInput(s, 0, s->m_script->Rules(), 1))
            return;
        if (s->m_4 != 2)
            return;
        InterfaceObject* oc = s->m_c;
        if (!oc)
            return;
        if (!ProcessInput(s, oc, &oc->m_partInfo->m_info->m_rules, 1))
            return;
        if (changed)
            UpdateVariables(s, (u32)0, (__w64 unsigned int)0, (u32)0);
        u16 key;
        InterfaceObject* kc;
        if (s->m_190 > (u32)dt || !(kc = s->m_c) || !kc->m_partInfo->m_info) {
            s->m_190 -= (u32)dt;
            key = 0;
        } else {
            s->m_190 = 0;
            C457D10_Info* info = kc->m_partInfo->m_info;
            if ((key = info->m_keys[0]) != 0 && p2)
                sel = 0;
            else if ((key = info->m_keys[1]) != 0 && p3)
                sel = 1;
            else if ((key = info->m_keys[2]) != 0 && p1)
                sel = 2;
            else if ((key = info->m_keys[3]) != 0 && p0)
                sel = 3;
            else
                key = 0;
            if (key) {
                s->m_190 = s->m_script->m_20;
                ExecuteActions(s, kc->m_partInfo->m_info->m_18);
            }
        }
        if (s->m_script->m_kind == 5 || s->m_script->m_kind == 6) {
            if (GameSettings()) {
                if (!s->m_parts[5].m_208)
                    GameSettings()->SetCodeVariable(0x1F7, 0, 1, 0, 0, 0);
                else
                    GameSettings()->SetCodeVariable(0x1F7, 0, 2, 0, 0, 0);
            }
        }
        if (key) {
            u16 first = key;
            for (i = 0; i < s->m_used; i++) {
                InterfaceObject* q = &s->m_parts[i];
                if (q->m_partInfo->m_1c && *q->m_partInfo->m_20 == key) {
                    if (!q->m_208) {
                        u16 npr = *s->m_c->m_partInfo->m_20;
                        if (!npr)
                            return;
                        if (s->m_script->m_sound)
                            Thing_SoundSequence_Play(FxCtx(), s->m_script->m_sound, 0, 0, s->m_src);
                        if (s->m_callback2) {
                            C458F60_Event e;
                            e.m_slot = s->m_index;
                            e.m_type = 0;
                            e.m_kind = sel + 10001;
                            e.m_8 = 0;
                            e.m_24 = 0;
                            e.m_a = key;
                            e.m_28 = 0;
                            e.m_2a = 1;
                            ((C458F60_Callback)s->m_callback2)(this, &e, s->m_callbackArg);
                            if (!e.m_2a)
                                return;
                        }
                        ExecuteActions(s, q->m_partInfo->m_info->m_10);
                        s->m_c = q;
                        SetObjectReactive(s, npr, key);
                        goto tail;
                    }
                    u32 k;
                    switch (sel) {
                    case 0:
                        key = q->m_partInfo->m_20[1];
                        for (k = 0; k < own->m_partInfo->m_info->m_opCount; k++) {
                            u32 var = own->m_partInfo->m_info->m_ops[k].m_var;
                            SetVar(s, var, s->m_vars[var] + own->m_partInfo->m_info->m_ops[k].m_val[0]);
                            ClampVariable(s, var);
                        }
                        break;
                    case 1:
                        key = q->m_partInfo->m_20[2];
                        for (k = 0; k < own->m_partInfo->m_info->m_opCount; k++) {
                            u32 var = own->m_partInfo->m_info->m_ops[k].m_var;
                            SetVar(s, var, s->m_vars[var] + own->m_partInfo->m_info->m_ops[k].m_val[1]);
                            ClampVariable(s, var);
                        }
                        break;
                    case 2:
                        key = q->m_partInfo->m_20[3];
                        for (k = 0; k < own->m_partInfo->m_info->m_opCount; k++) {
                            u32 var = own->m_partInfo->m_info->m_ops[k].m_var;
                            SetVar(s, var, s->m_vars[var] + own->m_partInfo->m_info->m_ops[k].m_val[2]);
                            ClampVariable(s, var);
                        }
                        break;
                    case 3:
                        key = q->m_partInfo->m_20[4];
                        for (k = 0; k < own->m_partInfo->m_info->m_opCount; k++) {
                            u32 var = own->m_partInfo->m_info->m_ops[k].m_var;
                            SetVar(s, var, s->m_vars[var] + own->m_partInfo->m_info->m_ops[k].m_val[3]);
                            ClampVariable(s, var);
                        }
                        break;
                    }
                    if (key == first)
                        return;
                    i = (u32)-1;
                }
            }
        }
        return;
    }
tail:
    for (i = 0; i < s->m_used; i++) {
        if (s->m_parts[i].m_21c == 3)
            s->m_parts[i].PostMove(s);
    }
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Script.h"
static_assert(sizeof(C457D10_Cond) == sizeof(Script_Interface_Action), "C457D10_Cond: Script_Interface_Action");
static_assert(sizeof(C458F60_Action) == sizeof(Script_Interface_Action), "C458F60_Action: Script_Interface_Action");
static_assert(offsetof(C458F60_Action, m_script) == offsetof(Script_Interface_Action, m_arg), "Script_Interface_Action::m_arg");
static_assert(offsetof(C458F60_Action, m_refs) == offsetof(Script_Interface_Action, m_8), "Script_Interface_Action::m_8");
static_assert(offsetof(C458F60_Action, m_bytes) == offsetof(Script_Interface_Action, m_c), "Script_Interface_Action::m_c");
static_assert(offsetof(C458F60_Action, m_sound) == offsetof(Script_Interface_Action, m_sound), "Script_Interface_Action::m_sound");
static_assert(offsetof(C458F60_Action, m_opCount) == offsetof(Script_Interface_Action, m_1c), "Script_Interface_Action::m_1c");
static_assert(sizeof(C4577E0_PartDef) == sizeof(Script_Elements) && offsetof(C4577E0_PartDef, m_info) == offsetof(Script_Elements, m_buttonInfo), "C4577E0_PartDef: Script_Elements");
static_assert(sizeof(C4577E0_Rule) == sizeof(Script_Interface_Triggers), "C4577E0_Rule: Script_Interface_Triggers");
static_assert(sizeof(C456E90_VarDef) == sizeof(Script_Variable) && offsetof(C456E90_VarDef, m_4) == offsetof(Script_Variable, m_kind)
              && offsetof(C456E90_VarDef, m_8) == offsetof(Script_Variable, m_default) && offsetof(C456E90_VarDef, m_21) == offsetof(Script_Variable, m_21),
              "C456E90_VarDef: Script_Variable");
static_assert(offsetof(C459EB0_Script, m_vars) == offsetof(Script_Interface, m_variables) && offsetof(C459EB0_Script, m_38) == offsetof(Script_Interface, m_name)
              && offsetof(C459EB0_Script, m_partCount) == offsetof(Script_Interface, m_elementCount) && offsetof(C459EB0_Script, m_partDefs) == offsetof(Script_Interface, m_elements),
              "C459EB0_Script: Script_Interface");
static_assert(offsetof(C4577E0_PartInfo, m_1c) == offsetof(Script_Elements, m_selectable) && offsetof(C4577E0_PartInfo, m_info) == offsetof(Script_Elements, m_buttonInfo)
              && offsetof(C4577E0_PartInfo, m_39) == offsetof(Script_Elements, m_38) + 1, "C4577E0_PartInfo: Script_Elements");
static_assert(offsetof(C457D10_Info, m_opCount) == offsetof(Script_Ele_Button_Info, m_keyCount) && offsetof(C457D10_Info, m_ops) == offsetof(Script_Ele_Button_Info, m_keys)
              && offsetof(C457D10_Info, m_10) == offsetof(Script_Ele_Button_Info, m_enterCount) && offsetof(C457D10_Info, m_18) == offsetof(Script_Ele_Button_Info, m_pressCount)
              && offsetof(C457D10_Info, m_rules) == offsetof(Script_Ele_Button_Info, m_triggerCount) && sizeof(C457D10_Info) <= sizeof(Script_Ele_Button_Info), "C457D10_Info: Script_Ele_Button_Info");
static_assert(offsetof(C4577E0_Rule, m_8) == offsetof(Script_Interface_Triggers, m_8), "Script_Interface_Triggers::m_8");
static_assert(offsetof(C4577E0_Rule, m_condCount) == offsetof(Script_Interface_Triggers, m_actionCount), "Script_Interface_Triggers::m_actionCount");
static_assert(offsetof(C4577E0_Rule, m_conds) == offsetof(Script_Interface_Triggers, m_actions), "Script_Interface_Triggers::m_actions");
static_assert(offsetof(C458F60_Event, m_20) == 0x20 && offsetof(C458F60_Event, m_24) == PMR_IFCB_VALUE, "C458F60_Event: InterfaceCallbackData");
#endif
