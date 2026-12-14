#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Memory.h"
void __cdecl operator delete(void* p) throw();
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/ParticlesView.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

class C46ADB0_T { public: void Remove(int handle); void HandleSlot(int handle, u32 mode); };
struct C46ADB0_Owner { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; C46ADB0_T* m_target; };   // Players_Process::m_interface
class C46ADB0 { public: u8 pad[PMR_PLAYER_PROCESSES]; C46ADB0_Owner* m_owner; u8 pad14[PMR_VIEW_SIZE(0x58 - 0x14, 0x80 - 0x28)]; int m_handle; void Detach(); void Release(u32 mode); };   // Player_Base (m_interfaceHandle)
// FUNCTION: PMR 0x0046ADB0
void C46ADB0::Detach()
{
    if (m_handle != -1 && m_owner->m_target) {
        m_owner->m_target->Remove(m_handle);
        m_handle = -1;
    }
}

u32 strlcpy(char* dst, const char* src, u32 siz);
class C46AC90
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void OnChanged();
    u8 pad[PMR_PLAYER_NAME - sizeof(void*)];
    char m_name[0x20];
    u8 pad44[PMR_PLAYER_NUM - PMR_PLAYER_NAME - 0x20];
    u32 m_id;
    void Set(u32 id, const char* name);
};
// FUNCTION: PMR 0x0046AC90
void C46AC90::Set(u32 id, const char* name)
{
    strlcpy(m_name, name, 0x20);
    m_id = id;
    OnChanged();
}

// FUNCTION: PMR 0x0046ADE0
void C46ADB0::Release(u32 mode)
{
    if (m_handle != -1 && m_owner->m_target) {
        m_owner->m_target->HandleSlot(m_handle, mode);
        if (mode == 1)
            m_handle = -1;
    }
}

#if !defined(_MSC_VER)
namespace sbi { namespace Shape { struct Header; } }
class Quaternion; class Vector;
#endif
struct C460D90_Mask; struct C460D90_Quad; struct C4630E0_Sprite; struct C4637C0_Rgba; struct C463D50_Vec; struct C464180_Mat; struct C464180_State; struct C464180_Vec; struct Vector_5; class Vector_Base;
namespace Gfx { class GFX_Base
{
public:
    bool IsViewportEnabled(u32 view);
    void PushDrawCmd(C464180_State* s);
    void PopDrawCmd(int a);
#if defined(_MSC_VER)
    void DrawShape(u32 tex, C464180_Mat* m, C464180_Vec* scale, C464180_Vec* pos);
#else
    void DrawShape(const sbi::Shape::Header& h, const Quaternion& q, const Vector& a, const Vector& b);
    void DrawShape(__w64 unsigned int tex, C464180_Mat* m, C464180_Vec* a, C464180_Vec* b)
        { DrawShape(*(const sbi::Shape::Header*)tex, *(const Quaternion*)m, *(const Vector*)a, *(const Vector*)b); }
#endif
    float FindMinCameraDistSquared(const C463D50_Vec* pos);
    void DrawSphere(const Vector_5* p, float size, C4637C0_Rgba color, int a);
    C4630E0_Sprite* Add3DSprite(u16 tex);
    Vector_Base* GetCameraPosition(u32 i);
    C460D90_Quad* Begin(u16 texture, u32 mode);
    void Flush(u32 count);
    void DrawModel(u32 model, const Vector_Base* xform, C460D90_Mask mask, u32 flags);
}; }

struct C463770_Item { u8 pad[0x75]; u8 m_flags; u8 pad76[PMR_SIZEOF_ParticleHeat - 0x76]; };
struct C463770_Group { C463770_Item* m_items; u32 m_count; u8 pad8[0xC]; };
class C463770 { public: u8 pad[PMR_PARTICLES_HEAT]; C463770_Group* m_groups; void UpdateItem(u32 g, u32 i); void UpdateGroup(u32 g); };
// FUNCTION: PMR 0x00463770
void C463770::UpdateGroup(u32 g)
{
    C463770_Group* grp = &m_groups[g];
    for (u32 i = 0; i < grp->m_count; i++) {
        if (!(grp->m_items[i].m_flags & 8))
            UpdateItem(g, i);
    }
}

struct C461980_Flags { u8 m_v; C461980_Flags& operator|=(u8 f) { m_v |= f; return *this; } };
struct C461980_Item { u8 pad[0xD4]; C461980_Flags m_flags; u8 padd5[PMR_SIZEOF_ParticleGX - 0xD5]; };
struct C461980_Group { C461980_Item* m_items; u32 m_count; u32 m_8; u32 m_c; u32 m_10; };
class C461980 { public: u8 pad[PMR_PARTICLES_GX]; C461980_Group* m_groups; u8 pad20[PMR_PARTICLES_ACTIVE_GX - PMR_PARTICLES_GX - sizeof(void*)]; u32 m_3c; u8 pad40[PMR_PARTICLES_48 - PMR_PARTICLES_ACTIVE_GX - 4]; u8 m_48; void ResetGroup(u32 g); };
// FUNCTION: PMR 0x00461980
void C461980::ResetGroup(u32 g)
{
    C461980_Group* grp = &m_groups[g];
    for (u32 i = 0; i < grp->m_count; i++)
        grp->m_items[i].m_flags |= 0xC;
    grp->m_c = 0;
    grp->m_8 = 0;
    m_3c = 0;
    m_48 = 0;
}

struct C464130_Item { u8 pad[0xD4]; u8 m_flags; u8 padd5[PMR_SIZEOF_ParticleGX - 0xD5]; };
struct C464130_Group { C464130_Item* m_items; u32 m_count; u8 pad8[0xC]; };
class C464130 { public: u8 pad[PMR_PARTICLES_GX]; C464130_Group* m_groups; void UpdateItem(u32 g, u32 i); void UpdateGroup(u32 g); };
// FUNCTION: PMR 0x00464130
void C464130::UpdateGroup(u32 g)
{
    C464130_Group* grp = &m_groups[g];
    for (u32 i = 0; i < grp->m_count; i++) {
        if (!(grp->m_items[i].m_flags & 8))
            UpdateItem(g, i);
    }
}

struct C4619E0_Flags { u8 m_v; C4619E0_Flags& operator|=(u8 f) { m_v |= f; return *this; } };
struct C4619E0_Item { u8 pad[0xB4]; C4619E0_Flags m_flags; u8 padb5[PMR_SIZEOF_ParticleSprite - 0xB5]; };
struct C4619E0_Group { C4619E0_Item* m_items; u32 m_count; u32 m_8; u32 m_c; u32 m_10; };
class C4619E0 { public: u8 pad[PMR_PARTICLES_SPRITE]; C4619E0_Group* m_groups; u8 pad24[PMR_PARTICLES_ACTIVE_SPRITE - PMR_PARTICLES_SPRITE - sizeof(void*)]; u32 m_40; u8 pad44[PMR_PARTICLES_48 + 1 - PMR_PARTICLES_ACTIVE_SPRITE - 4]; u8 m_49; void ResetGroup(u32 g); };
// FUNCTION: PMR 0x004619E0
void C4619E0::ResetGroup(u32 g)
{
    C4619E0_Group* grp = &m_groups[g];
    for (u32 i = 0; i < grp->m_count; i++)
        grp->m_items[i].m_flags |= 0xC;
    grp->m_8 = 0;
    m_40 = 0;
    m_49 = 0;
}

struct C463D00_Color { u8 r, g, b, a; };
struct C463D00_Def { u8 pad[4]; const u16* m_texture; };
struct C463D00_Item
{
    float m_pos[3];
    u8 pad0c[0x54 - 0xC];
    C463D00_Color m_color;
    u8 pad58[0x64 - 0x58];
    u32 m_64;
    u32 m_68;
    u8 pad6c[0x74 - 0x6C];
    u8 m_type;
    u8 m_flags;
    u8 pad76[0x80 - 0x76];
#if defined(_MSC_VER)
    C463D00_Def* m_def;
#else
    u32 m_80;
#endif
    u8 pad84[0x90 - 0x84];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C463D00_Def)
#endif
};
struct C463D00_Group { C463D00_Item* m_items; u32 m_count; u8 pad8[0xC]; };
struct C463D00_Sprite { float m_pos[3]; u32 m_c; u32 m_10; u32 m_14; C463D00_Color m_color; C463D00_Color m_tint; u32 m_20; int m_type; };
class C463D00_Renderer { public: C463D00_Sprite* AddSprite(u16 texture); };
class C463D00
{
public:
    u8 pad[PMR_PARTICLES_HEAT];
    C463D00_Group* m_groups;
    void DrawItem(u32 g, u32 i);
    void DrawGroup(u32 g);
};
// FUNCTION: PMR 0x00463D00
void C463D00::DrawGroup(u32 g)
{
    for (u32 i = 0; i < m_groups[g].m_count; i++) {
        if (!(m_groups[g].m_items[i].m_flags & 8))
            DrawItem(g, i);
    }
}

#if defined(_MSC_VER)
class Vector { public: void ScaleAdd(const Vector& v, float s); float x, y, z, w; };
#else
class alignas(16) Vector { public: void ScaleAdd(const Vector& v, float s); float x, y, z, w; };
#endif
struct C463CA0_Item { Vector m_pos; Vector m_vel; Vector m_acc; u8 pad30[0xB4 - 0x30]; u8 m_flags; u8 padb5[PMR_SIZEOF_ParticleSprite - 0xB5]; };
struct C463CA0_Group { C463CA0_Item* m_items; u32 m_count; u8 pad8[0xC]; };
class C463CA0 { public: u8 pad[PMR_PARTICLES_SPRITE]; C463CA0_Group* m_groups; void DrawItem(u32 g, u32 i); void DrawGroup(u32 g); void UpdateItem(u32 g, u32 i); void Integrate(u32 g); };
// FUNCTION: PMR 0x00463CA0
void C463CA0::DrawGroup(u32 g)
{
    for (u32 i = 0; i < m_groups[g].m_count; i++) {
        if (!(m_groups[g].m_items[i].m_flags & 8))
            DrawItem(g, i);
    }
}

// FUNCTION: PMR 0x004636E0
void C463CA0::Integrate(u32 g)
{
    C463CA0_Group* grp = &m_groups[g];
    float dt = g_fDeltaTimeMS;
    for (u32 i = 0; i < grp->m_count; i++) {
        if (!(grp->m_items[i].m_flags & 8)) {
            UpdateItem(g, i);
            grp->m_items[i].m_vel.ScaleAdd(grp->m_items[i].m_acc, dt);
            grp->m_items[i].m_pos.ScaleAdd(grp->m_items[i].m_vel, dt);
        }
    }
}

struct __declspec(align(16)) C464180_Vec { float x, y, z, w; };
struct C464180_Mat { float m[12]; };
struct C464180_Part { float x, y, z, scale; u8 m_mat; u8 m_tex; u8 pad12[2]; };
struct C464180_PartSet { u32 m_count; C464180_Part* m_parts; };
#if defined(_MSC_VER)
struct C464180_Info { u8 pad[4]; u32* m_textures; u8 pad8[0x3C - 8]; u32 m_multi; C464180_PartSet* m_sets; };
#else
struct C464180_Info { u8 pad[4]; __w64 unsigned int* m_textures; u8 pad8[0x58 - 0x10]; u32 m_multi; C464180_PartSet* m_sets; };
#endif
struct C464180_Def { u8 pad[4]; C464180_Info* m_info; };
struct C464180_Item
{
    C464180_Vec m_pos;
    u8 pad10[0x20];
    C464180_Mat m_mat;
    u8 pad60[0x14];
    u32 m_74;
    u8 pad78[8];
    float m_sx, m_sy, m_sz;
    u8 pad8c[0xB0 - 0x8C];
    float m_spread;
    u8 padb4[0xD4 - 0xB4];
    u8 m_flags;
    u8 m_set;
    u8 m_ownState;
    u8 m_texIndex;
    u8 padd8[4];
#if defined(_MSC_VER)
    C464180_Def* m_def;
    u32 m_tex;
#else
    u32 m_dc;
    u32 m_e0;
#endif
    u8 pade4[0xF8 - 0xE4];
    float m_scale;
    u8 padfc[0x120 - 0xFC];
    C464180_Mat m_parts[3];
#if !defined(_MSC_VER)
    C464180_Def* m_def;
    __w64 unsigned int m_tex;
#endif
};
struct C464180_Group { C464180_Item* m_items; u32 m_count; u8 pad8[0xC]; };
struct C464180_State { u32 m_0, m_4, m_8, m_c, m_10, m_14; u8 m_18, m_19; u8 pad1a[2]; u32 m_1c; };
namespace Gfx { struct DrawCmd { static u32 mask[]; }; }
class Particles_Process_2 { public: u8 pad[PMR_PARTICLES_GX]; C464180_Group* m_groups; void RenderParticleGX(u32 g, u32 i); void DrawGroup(u32 g); };
// FUNCTION: PMR 0x00463E40 // STANDIN: volatile cast read of p->m_74 // PSP: Particles_Process::RenderParticleGX(unsigned int, unsigned int)
void Particles_Process_2::RenderParticleGX(u32 g, u32 i)
{
    C464180_Item* p = &m_groups[g].m_items[i];
    C464180_Info* info = p->m_def->m_info;
    C464180_State st;
    C464180_Vec pos;
    C464180_Vec scale;
    if (!info->m_multi) {
        p->m_tex = info->m_textures[p->m_texIndex];
        if (p->m_ownState) {
            u32 blend = Gfx::DrawCmd::mask[1];
            st.m_8 = 0;
            st.m_c = 0;
            st.m_18 = 0;
            st.m_19 = 0;
            st.m_1c = 0;
            u32 k74 = *(volatile u32*)&p->m_74;
            st.m_10 = 0xFFFF;
            st.m_0 = blend;
            st.m_4 = blend;
            st.m_14 = k74;
            Singleton<Gfx::GFX_Base>::pSingleton->PushDrawCmd(&st);
        }
        p->m_pos.w = 1.0f;
        scale.x = p->m_sx * p->m_scale;
        scale.y = p->m_sy * p->m_scale;
        scale.z = p->m_sz * p->m_scale;
        scale.w = 1.0f;
        Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(p->m_tex, &p->m_mat, &scale, &p->m_pos);
        if (p->m_ownState)
            Singleton<Gfx::GFX_Base>::pSingleton->PopDrawCmd(1);
    } else {
        for (u32 k = 0; k < info->m_sets[p->m_set].m_count; k++) {
            p->m_tex = info->m_textures[info->m_sets[p->m_set].m_parts[k].m_tex];
            if (p->m_ownState) {
                u32 blend = Gfx::DrawCmd::mask[1];
                st.m_8 = 0;
                st.m_c = 0;
                st.m_1c = 0;
                u32 k74 = p->m_74;
                st.m_0 = blend;
                st.m_4 = blend;
                st.m_14 = k74;
                st.m_10 = 0xFFFF;
                st.m_18 = 0;
                st.m_19 = 0;
                Singleton<Gfx::GFX_Base>::pSingleton->PushDrawCmd(&st);
            }
            pos.x = info->m_sets[p->m_set].m_parts[k].x * p->m_spread + p->m_pos.x;
            pos.y = info->m_sets[p->m_set].m_parts[k].y * p->m_spread + p->m_pos.y;
            pos.z = info->m_sets[p->m_set].m_parts[k].z * p->m_spread + p->m_pos.z;
            pos.w = 1.0f;
            scale.x = info->m_sets[p->m_set].m_parts[k].scale * p->m_sx;
            scale.y = info->m_sets[p->m_set].m_parts[k].scale * p->m_sy;
            scale.z = info->m_sets[p->m_set].m_parts[k].scale * p->m_sz;
            scale.w = 1.0f;
            Singleton<Gfx::GFX_Base>::pSingleton->DrawShape(p->m_tex, &p->m_parts[info->m_sets[p->m_set].m_parts[k].m_mat], &scale, &pos);
            if (p->m_ownState)
                Singleton<Gfx::GFX_Base>::pSingleton->PopDrawCmd(1);
        }
    }
}

// FUNCTION: PMR 0x00464180
void Particles_Process_2::DrawGroup(u32 g)
{
    for (u32 i = 0; i < m_groups[g].m_count; i++) {
        if (!(m_groups[g].m_items[i].m_flags & 8))
            RenderParticleGX(g, i);
    }
}

struct C463D50_Vec { C463D50_Vec& operator=(const C463D50_Vec& o); float v[4]; };
struct C463D50_Emitter { C463D50_Vec m_pos; u8 pad10[0xFC - 0x10]; int m_timer; C463D50_Vec m_target; u8 pad110[PMR_SIZEOF_ParticleGX - 0x110]; };
struct C463D50_Group { C463D50_Emitter* m_items; u8 pad4[0x10]; };
struct C463D50_View { u8 pad[PMR_VIEWMANAGER_PLAYERMODE]; int m_mode; };
struct __declspec(align(16)) Vector_5
{
    Vector_5& operator=(const Vector_5& o);
    void SetIdentity();
    void ScaleAdd(const Vector_5* v, float s);
    void ScaleAdd(const Vector_5* a, const Vector_5* b, float s);
    float x, y, z, w;
};
struct C4637C0_Kind { u8 pad[9]; u8 m_type; u8 pada[2]; u32 m_sound; };
struct C4637C0_Def { u8 pad[4]; C4637C0_Kind* m_kind; u8 pad8[0x14]; u32 m_effects; u32* m_effectTypes; };
struct C4637C0_P
{
    Vector_5 m_pos;
    Vector_5 m_vel;
    Vector_5 m_accel;
    Vector_5 m_rot;
    u8 m_anim[0x90];
    float m_bounce;
    u8 m_flags;
    u8 padd5[7];
    C4637C0_Def* m_def;
    u8 pade0[8];
    float m_spin;
    int m_life;
    u8 padf0[4];
    float m_radius;
    u8 padf8[4];
    int m_time;
    Vector_5 m_target;
    Vector_5 m_step;
};
struct C4637C0_Rgba { u8 r, g, b, a; };
struct __declspec(align(16)) C4637C0_Spawn
{
    u32 m_0, m_4;
    u8 pad8[8];
    Vector_5 m_pos;
    Vector_5 m_rot;
    Vector_5 m_vel;
    Vector_5 m_quat;
    u32 m_type;
    u32 m_54;
    union { struct { u32 m_58, m_5c; }; struct { float m_58f, m_5cf; }; };
    u8 pad60[4];
    u8 m_64;
    u8 pad65[0xB];
};
struct PMR_VIEW_ALIGN16 C4637C0_Hit { u8 pad[PMR_VIEW_SIZE(0x40, 0x60)]; float m_nx, m_ny, m_nz; u8 pad4c[PMR_VIEW_SIZE(0x40, 0x44)]; };   // CollisionInfo
class Collisions_Process { public: bool RayHitsTerrain(C4637C0_P* p, const Vector_5* to, float* frac, C4637C0_Hit* hit); };
extern "C" int RandomArraySelection(u32 n);
extern "C" void RandomNumberGenerator_GetRandomVector(void* anim);
extern "C" void Thing_SoundSequence_Play(ThingManager_Process* w, u32 snd, C4637C0_P* at, int a, int b);
class Particles_Process
{
public:
    u8 pad[PMR_PARTICLES_GX];
    C463D50_Group* m_groups;
    u8 pad20[PMR_PARTICLES_THINGS - PMR_PARTICLES_GX - sizeof(void*)];
    ThingManager_Process* m_world;
    C463D50_View* m_view;
    u8 pad30[PMR_PARTICLES_COLLISIONS - PMR_PARTICLES_LINES];
    Collisions_Process* m_coll;
    u8 pad38[PMR_PARTICLES_ACTIVE_GX - PMR_PARTICLES_COLLISIONS - sizeof(void*)];
    int m_live;
    void MoveParticleGX_MacroStep(u32 g, u32 i);
    __declspec(noinline) void MoveParticleGX_MicroStep(u32 g, u32 i);
    void MoveParticleGX(u32 g, u32 i);
};
extern "C" void ExtractColorKey(const void* keys, void* out, float t);
extern "C" void ExtractScaleKey(const void* keys, void* out, float t);

extern "C" void ExtractF32Key(const void* keys, void* out, float t);
#if !defined(_MSC_VER)
inline void ExtractColorKey(const PmrKeyTrack4& k, void* out, float t) { PmrKeyTrack n(k); ExtractColorKey((const void*)&n, out, t); }
inline void ExtractScaleKey(const PmrKeyTrack4& k, void* out, float t) { PmrKeyTrack n(k); ExtractScaleKey((const void*)&n, out, t); }
#endif
struct __declspec(align(16)) Vector_6
{
    Vector_6& operator=(const Vector_6& o);
    void ScaleAdd(const Vector_6* a, const Vector_6* b, float s);
    float v[4];
};
struct __declspec(align(16)) C462C00_Quat
{
    void SetAxisAngle(const Vector_6* axis, float angle);
    void Rotate(const C462C00_Quat* q);
    float v[4];
};
struct C462C00_Spin { C462C00_Quat m_rot; Vector_6 m_axis; float m_speed; u8 pad[0xC]; };
#if defined(_MSC_VER)
struct C462C00_Info { u8 pad[0x24]; u8 m_scale[8]; u8 m_frames[0x10]; u32 m_multiAxis; };
struct C462C00_Def { u8 pad[4]; C462C00_Info* m_info; u8 pad8[0xC]; u8 m_color[4]; };
#else
struct C462C00_Info { u8 pad[0x2C]; PmrKeyTrack4 m_scale; u8 m_frames[0x10]; u8 pad48[0x58 - 0x48]; u32 m_multiAxis; };
struct C462C00_Def { u8 pad[4]; C462C00_Info* m_info; u8 pad8[PMR_SCRIPTPARTICLE_COLORS - 8 - sizeof(void*)]; PmrKeyTrack4 m_color; };
#endif
struct C462C00_P
{
    Vector_6 m_pos;
    u8 pad10[0x20];
    C462C00_Quat m_rot;
    Vector_6 m_axis;
    u8 m_colorState[0x30];
    u8 m_scaleState[0x30];
    u8 m_frameState[0x28];
    float m_d8;
#if defined(_MSC_VER)
    C462C00_Def* m_def;
#else
    u32 m_dc;
#endif
    u8 pade0[8];
    float m_speed;
    u8 padec[4];
    float m_timeScale;
    u8 padf4[0x110 - 0xF4];
    Vector_6 m_vel;
    C462C00_Spin m_spins[3];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C462C00_Def)
#endif
};
// FUNCTION: PMR 0x00462C00 // PSP: Particles_Process::MoveParticleGX_MicroStep(unsigned int, unsigned int)
void Particles_Process::MoveParticleGX_MicroStep(u32 g, u32 i)
{
    C462C00_P* p = (C462C00_P*)&m_groups[g].m_items[i];
    C462C00_Info* info = p->m_def->m_info;
    C462C00_Quat q;
    Vector_6 v;
    v.ScaleAdd(&p->m_pos, &p->m_vel, g_fDeltaTimeMS);
    p->m_pos = v;
    if (info->m_multiAxis) {
        for (int k = 0; k < 3; k++) {
            q.SetAxisAngle(&p->m_spins[k].m_axis, g_fDeltaTimeMS * p->m_spins[k].m_speed * p->m_d8 * 0.01f);
            p->m_spins[k].m_rot.Rotate(&q);
        }

    } else {
        q.SetAxisAngle(&p->m_axis, p->m_speed * p->m_d8 * g_fDeltaTimeMS * 0.01f);
        p->m_rot.Rotate(&q);
    }
    ExtractColorKey(p->m_def->m_color, p->m_colorState, g_fDeltaTimeMS * p->m_timeScale);
    ExtractScaleKey(info->m_scale, p->m_scaleState, g_fDeltaTimeMS * p->m_timeScale);
    ExtractF32Key(info->m_frames, p->m_frameState, g_fDeltaTimeMS * p->m_timeScale);
}

// FUNCTION: PMR 0x00463D50 // PSP: Particles_Process::MoveParticleGX(unsigned int, unsigned int)
void Particles_Process::MoveParticleGX(u32 g, u32 i)

{
    C463D50_Emitter* e = &m_groups[g].m_items[i];
    if (e->m_timer <= 0) {
        e->m_pos = e->m_target;
        float d = Singleton<Gfx::GFX_Base>::pSingleton->FindMinCameraDistSquared(&e->m_pos);
        if (m_view && m_view->m_mode != 1)
            d *= 4.0f;
        if (d > 1000000.0f)
            e->m_timer = 700;
        else
            e->m_timer = (int)(((sqrtf(d) - 1.0f) / 999.0f) * 700.0f);
        if (e->m_timer < (int)g_iDeltaTimeMS)
            e->m_timer = g_iDeltaTimeMS;
        MoveParticleGX_MacroStep(g, i);
    }
    MoveParticleGX_MicroStep(g, i);
    e->m_timer -= g_iDeltaTimeMS;
}

#ifndef VSLOTS4
#define VSLOTS4(p) virtual void p##0(); virtual void p##1(); virtual void p##2(); virtual void p##3();
#endif
struct C46ACC0_Info { __w64 unsigned int m_0; u32 m_4; void* m_script; u32 m_a; u32 m_b; u32 m_rest[7]; void* m_30; };
class GameSettings_Process { public: u32 GetCodeVariable(u32 kind, u32 a, u32 b, u32 c, u32 d); };
struct C46ACC0_World { u8 pad[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_counter; };
class Thing_Base { public: void GetInterfaceInfo(C46ACC0_Info* info); u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; C46ACC0_World* m_world; };
class InterfaceManager_Process
{
public:
    void SetOffset(u32 slot, float a, float b);
    void ReleaseInterface(u32 slot);
    u32 CreateInterface(void* script, void* owner, void* a, void* b);
};
struct C46ACC0_Scene { u8 pad[PMR_VIEW_SIZE(0x24, 0x30)]; InterfaceManager_Process* m_runner; };   // Players_Process::m_interface
class Player_Base
{
public:
    virtual void a0(); PMR_VDTOR_2ND virtual void a1(); virtual void a2(); virtual void a3(); VSLOTS4(b) VSLOTS4(c) VSLOTS4(d) virtual void e0();
    virtual void Apply(C46ACC0_Info* info);
    u8 pad4[PMR_PLAYER_PROCESSES - sizeof(void*)];
    C46ACC0_Scene* m_scene;
    u8 pad14[PMR_PLAYER_THING - PMR_PLAYER_PROCESSES - sizeof(void*)];
    Thing_Base* m_thing;
    u32 m_flags;
    u8 pad4c[PMR_VIEW_SIZE(0x58 - 0x4C, 0x80 - 0x74)];
    u32 m_slot;
    void Destroy();
    void RefreshInterface();
};
// FUNCTION: PMR 0x0046AC80 // PSP: Player_Base::Destroy()
void Player_Base::Destroy()
{
}

// FUNCTION: PMR 0x0046ACC0 // PSP: Player_Base::RefreshInterface()
void Player_Base::RefreshInterface()
{
    if (m_scene->m_runner) {
        Thing_Base* t = m_thing;
        if (t && (m_flags & 1)) {
            if (t->m_world->m_counter->GetCodeVariable(0x198, 0, 0, 0, 0) == 0) {
                m_flags |= 0x200;
                C46ACC0_Info info;
                memset(&info, 0, sizeof(info));
                t->GetInterfaceInfo(&info);
                if (m_slot < 0xFFFFFFFF) {
                    m_scene->m_runner->ReleaseInterface(m_slot);
                    m_slot = 0xFFFFFFFF;
                }
                if (info.m_script) {
                    m_slot = m_scene->m_runner->CreateInterface(info.m_script, this, 0, 0);
                    m_scene->m_runner->SetOffset(m_slot, (float)info.m_a, (float)info.m_b);
                }
                Apply(&info);
                m_flags &= ~0x200;
            }
        }
    }
}

extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomAdd(float lo, float hi);
struct C462AB0_Vec { C462AB0_Vec& operator=(const C462AB0_Vec& o); float v[4]; };
struct C462AB0_Info { u8 pad[4]; u8 m_kind; u8 pad5[3]; float m_spinMin, m_spinMax; float m_sizeMin, m_sizeMax; };
#if defined(_MSC_VER)
struct C462AB0_Def { u8 pad[4]; C462AB0_Info* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; u8 m_color[4]; };
#else
struct C462AB0_Def { u8 pad[PMR_VIEW_SIZE(4, 0x8)]; C462AB0_Info* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; PmrKeyTrack4 m_color; };
#endif
struct C462AB0_Particle
{
    C462AB0_Vec m_pos, m_vel, m_acc;
    u8 m_colorState[0x2C];
    u8 m_5c;
    u8 pad5d[3];
    int m_life;
    float m_spin;
    float m_size;
    u32 m_6c;
    float m_rate;
    u8 m_kind;
    u8 m_flags;
    u8 m_76;
    u8 pad77[9];
#if defined(_MSC_VER)
    C462AB0_Def* m_def;
#else
    u32 m_80;
#endif
    u8 pad84[0x0C];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C462AB0_Def)
#endif
};
struct C462AB0_Ring { C462AB0_Particle* m_data; u32 m_capacity; u32 m_next; };
#if defined(_MSC_VER)
typedef u32 PmrPartArg;
typedef u32 PmrPartRot;
#define PMR_PART_ARG_BITS(a) (a)
#else
typedef float PmrPartArg;
typedef const void* PmrPartRot;
static inline u32 PMR_PART_ARG_BITS(float a) { u32 v; __builtin_memcpy(&v, &a, 4); return v; }
#endif
class Particles_Process_3
{
public:
    u8 pad[PMR_PARTICLES_HEAT];
    C462AB0_Ring* m_ring;
    u8 pad28[PMR_PARTICLES_ACTIVE_HEAT - PMR_PARTICLES_HEAT - sizeof(void*)];
    u32 m_spawned;
    void CreateParticleHeat(const C462AB0_Vec* pos, const C462AB0_Vec* vel, const C462AB0_Vec* acc, C462AB0_Def* def, PmrPartArg arg, float age);
};
// FUNCTION: PMR 0x00462AB0 // PSP: Particles_Process::CreateParticleHeat(Vector*, Vector*, Vector*, Script_Particle*, float, float)
void Particles_Process_3::CreateParticleHeat(const C462AB0_Vec* pos, const C462AB0_Vec* vel, const C462AB0_Vec* acc, C462AB0_Def* def, PmrPartArg arg, float age)
{
    int life = RandomAdd_s32(def->m_lifeMin, def->m_lifeMax);
    C462AB0_Info* info = def->m_info;
    float flife = (float)life;
    u32 t = (int)(flife * age);
    if (info) {
        C462AB0_Ring* r = m_ring;
        u32 i = r->m_next;
        r->m_next = i + 1;
        if (i + 1 >= r->m_capacity)
            r->m_next = 0;
        C462AB0_Particle* p = &r->m_data[i];
        p->m_pos = *pos;
        p->m_vel = *vel;
        p->m_acc = *acc;
        p->m_flags &= ~0xC;
        p->m_def = def;
        p->m_76 = 0;
        p->m_life = life;
        p->m_6c = PMR_PART_ARG_BITS(arg);
        p->m_rate = 1.0f;
        if (def->m_lifeMax && def->m_lifeMin)
            p->m_rate = 1.0f / (flife / (float)def->m_lifeMin);
        p->m_kind = info->m_kind;
        p->m_5c = 1;
        ExtractColorKey(def->m_color, p->m_colorState, (float)t);
        p->m_spin = RandomAdd(info->m_spinMin, info->m_spinMax);
        p->m_size = RandomAdd(info->m_sizeMin, info->m_sizeMax);
    }
    m_spawned++;
}

// Particle tick: integrates a live particle; an expired one is retired (flag 8) and may spawn a follow-up
// object picked at random from its definition.
extern "C" int RandomArraySelection(u32 count);
struct __declspec(align(16)) Vector_8
{
    Vector_8& operator=(const Vector_8& o);
    void ScaleAdd(const Vector_8* v, float s);
    Vector_8& SetIdentity();
    float x, y, z, w;
};
#if defined(_MSC_VER)
struct C462F80_Def { u8 pad[0x14]; u8 m_color[8]; u32 m_spawnCount; u32* m_spawns; };
#else
struct C462F80_Def { u8 pad[PMR_SCRIPTPARTICLE_COLORS]; PmrKeyTrack4 m_color; u32 m_spawnCount; void** m_spawns; };
#endif
struct C462F80_Particle
{
    Vector_8 m_pos, m_vel, m_acc;
    u8 m_colorState[0x30];
    int m_life;
    u8 pad64[8];
    float m_timeScale;
    float m_rate;
    u8 m_74;
    u8 m_flags;
    u8 pad76[0x80 - 0x76];
#if defined(_MSC_VER)
    C462F80_Def* m_def;
#else
    u32 m_80;
#endif
    u8 pad84[0x0C];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C462F80_Def)
#endif
};
struct C462F80_Group { C462F80_Particle* m_items; u8 pad4[0x10]; };
struct __declspec(align(16)) C462F80_Spawn
{
    u32 m_0, m_4;
    u8 pad8[8];
    Vector_8 m_pos;
    Vector_8 m_rot;
    Vector_8 m_vel;
    Vector_8 m_40;
#if defined(_MSC_VER)
    u32 m_def;
    u32 m_54, m_58, m_5c;
#else
    void* m_def;
    __w64 unsigned int m_54;
    u32 m_58, m_5c;
#endif
    u8 pad60[4];
    u8 m_64;
};
class C462F80
{
public:
    u8 pad[PMR_PARTICLES_HEAT];
    C462F80_Group* m_groups;
    ThingManager_Process* m_world;
    u8 pad2c[PMR_PARTICLES_ACTIVE_HEAT - PMR_PARTICLES_THINGS - sizeof(void*)];
    int m_live;
    void Tick(u32 g, u32 i);
};
// FUNCTION: PMR 0x00462F80
void C462F80::Tick(u32 g, u32 i)
{
    C462F80_Particle* p = &m_groups[g].m_items[i];
    float t = g_fDeltaTimeMS * p->m_timeScale;
    if (p->m_life < 0) {
        m_live--;
        if (p->m_def->m_spawnCount) {
            int k = RandomArraySelection(p->m_def->m_spawnCount);
            if (p->m_def->m_spawns[k] && m_world) {
                C462F80_Spawn s;
                s.m_def = p->m_def->m_spawns[k];
                s.m_pos = p->m_pos;
                s.m_vel = p->m_vel;
                s.m_rot.x = 0;
                s.m_rot.y = 0;
                s.m_rot.z = 0;
                s.m_rot.w = 1.0f;
                s.m_54 = 0;
                s.m_58 = 0;
                s.m_5c = 0;
                s.m_40.SetIdentity();
                s.m_64 = 0;
                s.m_0 = 0;
                s.m_4 = 0;
                m_world->CreateThing(0, 0x129960A0, &s);
            }
        }
        p->m_flags |= 8;
        return;
    }
    p->m_life -= (int)t;
    p->m_vel.ScaleAdd(&p->m_acc, t);
    p->m_pos.ScaleAdd(&p->m_vel, t);
    ExtractColorKey(p->m_def->m_color, p->m_colorState, t * p->m_rate);
}

struct C4630E0_Col { u32 v; C4630E0_Col& operator=(C4630E0_Col o) { v = o.v; return *this; } };
struct C4630E0_Sprite { float x, y, z, size, angle; C4630E0_Col color; u8 pad18[6]; u8 m_1e; u8 m_1f; };
float C4630E0_Angle(float a);
struct C4630E0_Frame { u16 m_tex; u16 m_2; };
struct C4630E0_Point { float x, y, z, size; u8 m_10; u8 m_frame; u8 pad12[2]; };
struct C4630E0_Shape { u32 m_count; C4630E0_Point* m_points; };
#if defined(_MSC_VER)
struct C4630E0_Info { u8 pad[4]; C4630E0_Frame* m_frames; u8 m_fixedFrame; u8 pad9[0x3C - 9]; u32 m_shaped; C4630E0_Shape* m_shapes; C4630E0_Shape& Shape(u32 i) { return m_shapes[i]; } };
#else
struct C4630E0_Info { u8 pad[4]; C4630E0_Frame* m_frames; u8 m_fixedFrame; u8 pad9[0x58 - 0x11]; u32 m_shaped; C4630E0_Shape* m_shapes; C4630E0_Shape& Shape(u32 i) { return m_shapes[i]; } };
#endif
struct C4630E0_Def { u8 pad[4]; C4630E0_Info* m_info; };
struct C4630E0_Emitter
{
    float x, y, z;
    u8 padc[0x54 - 0xC];
    C4630E0_Col m_color;
    u8 pad58[8];
    float m_size;
    u8 pad64[0x1C];
    float m_spread;
    u8 pad84[0x1C];
    float m_angle;
    u8 pada4[8];
    float m_sizeScale;
#if defined(_MSC_VER)
    C4630E0_Def* m_def;
#else
    u32 m_b0;
#endif
    u8 m_b4;
    u8 m_b5;
    u8 m_shape;
    u8 m_frame;
    u8 padb8[0xD0 - 0xB8];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C4630E0_Def)
#endif
};
struct C4630E0_Group { C4630E0_Emitter* m_items; u8 pad4[0x10]; };
class C4630E0
{
public:
    u8 pad[PMR_PARTICLES_SPRITE];
    C4630E0_Group* m_groups;
    void Submit(u32 g, u32 i);
};
// FUNCTION: PMR 0x004630E0
void C4630E0::Submit(u32 g, u32 i)
{
    C4630E0_Emitter* e = &m_groups[g].m_items[i];
    C4630E0_Info* info = e->m_def->m_info;
    if (!info->m_shaped) {
        C4630E0_Sprite* s = Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(info->m_frames[e->m_frame].m_tex);
        s->x = e->x;
        s->y = e->y;
        s->z = e->z;
        s->size = e->m_sizeScale * e->m_size;
        s->angle = C4630E0_Angle(e->m_angle);
        s->color = e->m_color;
        s->m_1f = e->m_b5;
        s->m_1e = 0;
        return;

    }
    for (u32 k = 0; k < info->Shape(e->m_shape).m_count; k++) {
        C4630E0_Sprite* s;
        if (!info->m_fixedFrame)
            s = Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(info->m_frames[info->Shape(e->m_shape).m_points[k].m_frame].m_tex);
        else
            s = Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(info->m_frames[e->m_frame].m_tex);
        s->x = info->Shape(e->m_shape).m_points[k].x * e->m_spread + e->x;
        s->y = info->Shape(e->m_shape).m_points[k].y * e->m_spread + e->y;
        s->z = info->Shape(e->m_shape).m_points[k].z * e->m_spread + e->z;
        s->size = info->Shape(e->m_shape).m_points[k].size * e->m_size;
        s->angle = C4630E0_Angle(e->m_angle);
        s->color = e->m_color;
        s->m_1f = e->m_b5;
        s->m_1e = 0;
    }
}

#if defined(_MSC_VER)
struct C462D60_Info { u32 m_frameCount; u8 pad4[4]; u8 m_mode; u8 pad9[3]; int m_frameTime; u8 pad10[0x18]; u8 m_keys0[8]; u8 m_keys1[8]; };
struct C462D60_Def { u8 pad[4]; C462D60_Info* m_info; u8 pad8[0xC]; u8 m_color[8]; u32 m_spawnCount; u32* m_spawns; };
#else
struct C462D60_Info { u32 m_frameCount; u8 pad4[0xC]; u8 m_mode; u8 pad9[3]; int m_frameTime; u8 pad10[0x18]; u8 m_keys0[0x10]; u8 m_keys1[0x10]; };
struct C462D60_Def { u8 pad[4]; C462D60_Info* m_info; u8 pad8[PMR_SCRIPTPARTICLE_COLORS - 8 - sizeof(void*)]; PmrKeyTrack4 m_color; u32 m_spawnCount; void** m_spawns; };
#endif
struct C462D60_Particle
{
    Vector_8 m_pos, m_vel;
    u8 pad20[0x10];
    u8 m_colorState[0x30];
    u8 m_state0[0x20];
    u8 m_state1[0x20];
    float m_angle;
    float m_spin;
    int m_life;
    u8 padac[4];
#if defined(_MSC_VER)
    C462D60_Def* m_def;
#else
    u32 m_b0;
#endif
    u8 m_flags;
    u8 padb5[2];
    u8 m_frame;
    float m_timeScale;
    float m_rate;
    int m_frameTimer;
    u8 padc4[0xC];
#if !defined(_MSC_VER)
    PMR_PARTICLE_DEF(C462D60_Def)
#endif
};
struct C462D60_Group { C462D60_Particle* m_items; u8 pad4[0x10]; };
class C462D60
{
public:
    u8 pad[PMR_PARTICLES_SPRITE];
    C462D60_Group* m_groups;
    u8 pad24[PMR_PARTICLES_THINGS - PMR_PARTICLES_SPRITE - sizeof(void*)];
    ThingManager_Process* m_world;
    u8 pad2c[PMR_PARTICLES_ACTIVE_SPRITE - PMR_PARTICLES_THINGS - sizeof(void*)];
    int m_live;
    void Tick(u32 g, u32 i);
};
// FUNCTION: PMR 0x00462D60
void C462D60::Tick(u32 g, u32 i)
{
    C462D60_Particle* p = &m_groups[g].m_items[i];
    float t = g_fDeltaTimeMS * p->m_timeScale;
    int life = p->m_life;
    C462D60_Info* info = p->m_def->m_info;
    if (life < 0) {
        m_live--;
        if (p->m_def->m_spawnCount) {
            int k = RandomArraySelection(p->m_def->m_spawnCount);
            if (p->m_def->m_spawns[k] && m_world) {
                C462F80_Spawn s;
                s.m_def = p->m_def->m_spawns[k];
                s.m_pos = p->m_pos;
                s.m_vel = p->m_vel;
                s.m_rot.x = 0;
                s.m_rot.y = 0;
                s.m_rot.z = 0;
                s.m_rot.w = 1.0f;
                s.m_54 = 0;
                s.m_58 = 0;
                s.m_5c = 0;
                s.m_40.SetIdentity();
                s.m_64 = 0;
                s.m_0 = 0;
                s.m_4 = 0;
                m_world->CreateThing(0, 0x129960A0, &s);
            }
        }
        p->m_flags |= 8;
        return;
    }
    p->m_life = life - (int)t;
    if (info && info->m_mode) {
        if (p->m_frameTimer < 0) {
            p->m_frameTimer = info->m_frameTime;
            p->m_frame++;
            if (p->m_frame >= info->m_frameCount) {
                if (info->m_mode == 2 || info->m_mode == 3)
                    p->m_frame = 0;
                else
                    p->m_frame = (u8)info->m_frameCount - 1;
            }
        } else {
            p->m_frameTimer -= (int)t;
        }
    }
    ExtractColorKey(p->m_def->m_color, p->m_colorState, t * p->m_rate);
    ExtractF32Key(info->m_keys0, p->m_state0, t * p->m_rate);
    ExtractF32Key(info->m_keys1, p->m_state1, t * p->m_rate);
    if (p->m_spin != 0.0f)
        p->m_angle = p->m_spin * p->m_timeScale * g_fDeltaTimeSec + p->m_angle;
}

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Thing.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(C461980_Item) == PMR_SIZEOF_ParticleGX && sizeof(C464130_Item) == PMR_SIZEOF_ParticleGX && sizeof(C464180_Item) == PMR_SIZEOF_ParticleGX
              && sizeof(C463D50_Emitter) == PMR_SIZEOF_ParticleGX && sizeof(C462C00_P) == PMR_SIZEOF_ParticleGX, "the GX particle views");
static_assert(sizeof(C4619E0_Item) == PMR_SIZEOF_ParticleSprite && sizeof(C463CA0_Item) == PMR_SIZEOF_ParticleSprite && sizeof(C4630E0_Emitter) == PMR_SIZEOF_ParticleSprite
              && sizeof(C462D60_Particle) == PMR_SIZEOF_ParticleSprite, "the sprite particle views");
static_assert(sizeof(C463770_Item) == PMR_SIZEOF_ParticleHeat && sizeof(C463D00_Item) == PMR_SIZEOF_ParticleHeat && sizeof(C462AB0_Particle) == PMR_SIZEOF_ParticleHeat
              && sizeof(C462F80_Particle) == PMR_SIZEOF_ParticleHeat, "the heat particle views");
static_assert(offsetof(C464180_Item, m_def) == 0x1B0 && offsetof(C462C00_P, m_def) == 0x1B0 && offsetof(C4630E0_Emitter, m_def) == 0xD0
              && offsetof(C462D60_Particle, m_def) == 0xD0 && offsetof(C463D00_Item, m_def) == 0x90 && offsetof(C462AB0_Particle, m_def) == 0x90
              && offsetof(C462F80_Particle, m_def) == 0x90, "the definition at the element's 32-bit end (PMR_PARTICLE_DEF)");
static_assert(offsetof(C464180_Info, m_textures) == offsetof(Script_ParticleMeshInfo, m_meshes) && offsetof(C464180_Info, m_multi) == offsetof(Script_ParticleMeshInfo, m_setCount)
              && offsetof(C464180_Info, m_sets) == offsetof(Script_ParticleMeshInfo, m_sets)
              && offsetof(C462C00_Info, m_scale) == offsetof(Script_ParticleMeshInfo, m_keyCount24) && offsetof(C462C00_Info, m_frames) == offsetof(Script_ParticleMeshInfo, m_keyCount2c)
              && offsetof(C462C00_Info, m_multiAxis) == offsetof(Script_ParticleMeshInfo, m_setCount), "the mesh particle info views");
static_assert(offsetof(C4630E0_Info, m_frames) == offsetof(Script_ParticleSpriteInfo, m_frames) && offsetof(C4630E0_Info, m_fixedFrame) == offsetof(Script_ParticleSpriteInfo, m_mode)
              && offsetof(C4630E0_Info, m_shaped) == offsetof(Script_ParticleSpriteInfo, m_setCount) && offsetof(C4630E0_Info, m_shapes) == offsetof(Script_ParticleSpriteInfo, m_sets)
              && offsetof(C462D60_Info, m_mode) == offsetof(Script_ParticleSpriteInfo, m_mode) && offsetof(C462D60_Info, m_frameTime) == offsetof(Script_ParticleSpriteInfo, m_c)
              && offsetof(C462D60_Info, m_keys0) == offsetof(Script_ParticleSpriteInfo, m_keyCount28) && offsetof(C462D60_Info, m_keys1) == offsetof(Script_ParticleSpriteInfo, m_keyCount30)
              && sizeof(C4630E0_Shape) == sizeof(Script_ParticlePointSet), "the sprite particle info views");
static_assert(offsetof(C462D60_Def, m_color) == offsetof(Script_Particle, m_colorCount) && offsetof(C462D60_Def, m_spawnCount) == offsetof(Script_Particle, m_spawnCount)
              && offsetof(C462D60_Def, m_spawns) == offsetof(Script_Particle, m_spawns) && offsetof(C462F80_Def, m_color) == offsetof(Script_Particle, m_colorCount)
              && offsetof(C462F80_Def, m_spawns) == offsetof(Script_Particle, m_spawns) && offsetof(C462AB0_Def, m_lifeMin) == offsetof(Script_Particle, m_lifeMin)
              && offsetof(C462AB0_Def, m_color) == offsetof(Script_Particle, m_colorCount) && offsetof(C462C00_Def, m_color) == offsetof(Script_Particle, m_colorCount)
              && offsetof(C464180_Def, m_info) == offsetof(Script_Particle, m_info) && offsetof(PmrKeyTrack4, m_keys) == 4, "the Script_Particle views");
static_assert(offsetof(C462F80_Spawn, m_def) == 0x50 && offsetof(C462F80_Spawn, m_58) == 0x60 && offsetof(C462F80_Spawn, m_64) == 0x6C,
              "the event sequence spawn (Thing_EventSequence.cpp's EventSequence_InitData)");
static_assert(offsetof(Particles_Process, m_groups) == PMR_PARTICLES_GX && offsetof(Particles_Process, m_world) == PMR_PARTICLES_THINGS
              && offsetof(Particles_Process, m_view) == PMR_PARTICLES_VIEWS && offsetof(Particles_Process, m_coll) == PMR_PARTICLES_COLLISIONS
              && offsetof(Particles_Process, m_live) == PMR_PARTICLES_ACTIVE_GX && offsetof(C462D60, m_world) == PMR_PARTICLES_THINGS
              && offsetof(C462D60, m_live) == PMR_PARTICLES_ACTIVE_SPRITE && offsetof(C462F80, m_world) == PMR_PARTICLES_THINGS
              && offsetof(C462F80, m_live) == PMR_PARTICLES_ACTIVE_HEAT && offsetof(Particles_Process_3, m_spawned) == PMR_PARTICLES_ACTIVE_HEAT
              && offsetof(C461980, m_48) == PMR_PARTICLES_48 && offsetof(C4619E0, m_49) == PMR_PARTICLES_48 + 1, "the Particles_Process views");
#pragma clang diagnostic pop
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Player_Base, m_scene) == PMR_PLAYER_PROCESSES && __builtin_offsetof(Player_Base, m_thing) == PMR_PLAYER_THING && __builtin_offsetof(Player_Base, m_slot) == 0x80, "Player_Base (RefreshInterface)");
static_assert(sizeof(C46ACC0_Info) == 0x48 && __builtin_offsetof(Thing_Base, m_world) == 0x30, "ThingInterfaceInfo / Thing_Base natively");
static_assert(__builtin_offsetof(C46AC90, m_name) == PMR_PLAYER_NAME && __builtin_offsetof(C46AC90, m_id) == PMR_PLAYER_NUM, "C46AC90 (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
