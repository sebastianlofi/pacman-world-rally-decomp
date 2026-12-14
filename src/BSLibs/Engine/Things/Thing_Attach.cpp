#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Singleton.h"
#include "pmr/Color.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/d2c_things.h"
#include <math.h>
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

namespace Gfx { struct DrawCmd { static u32 mask[]; }; }

class Collisions_Process
{
public:
    bool RayHitsTerrainAndObjects(u32 mask, Vector* from, Vector* dir, float* t, CollisionLib::CollisionInfo* info,
                                  u32 a, char b);
};

struct Script_VectorKey_ARRAY { u32 m_count; void* m_keys; };
struct Script_ColorKey_ARRAY { u32 m_count; void* m_keys; };
void ExtractColorKey(Script_ColorKey_ARRAY* keys, ColorFrame* out, float t);
void ExtractScaleKey(Script_VectorKey_ARRAY* keys, ScaleFrame* out, float t);

struct Script_Attach_Range { float m_near, m_far; };               // corona fade distances
struct Script_Attach_Cone { Vector m_normal; float m_angle; };     // facing normal, angle (degrees)
struct Script_Attach_Spin { Vector m_axis; float m_speed; float m_speedRange; };

// The attach script.
class Script_Attach
{
public:
    u8 m_type;
    u8 m_kind;
    u8 m_animated;
    u8 m_blendMode;
    int m_lifetime;
    Script_Attach_Range* m_range;
    u32 m_frameCount;
    __w64 unsigned int* m_frames;
    int m_frameTime;
    u8 m_occlude;
    u8 m_cone;
    u8 pad1a[2];
    Script_Attach_Cone* m_coneDef;
    Script_VectorKey_ARRAY m_scaleC;
    Script_VectorKey_ARRAY m_scaleB;
    Script_ColorKey_ARRAY m_colorKeys;
    const Script_Attach_Spin* m_spin;
};

// Init_Internal's data.
struct Attach_InitData
{
    u8 pad0[0x10];
    Script_Attach* m_script;
    u8 pad14[0x20 - 0x10 - sizeof(Script_Attach*)];
    Vector m_pos;
    Quaternion m_rotation;
    u32 m_attached;
    Player_Base* m_player;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Attach_InitData, m_pos) == 0x20 && __builtin_offsetof(Attach_InitData, m_player) == 0x48, "Attach_InitData natively (ThingManager_Process.cpp's EvAttachN)");
#endif

// The corona sprite (CreateSpriteRotated).
struct Attach_Quad { float x, y, sx, sy; };

static inline Gfx::GFX_Base* GfxBase() { return Singleton<Gfx::GFX_Base>::pSingleton; }

// DYNINIT: PMR 0x004F6F00
TypeRegistrationObject Thing_Attach::m_TypeID(1, "Thing_Attach");

// FUNCTION: PMR 0x00481D00 // PSP: Thing_Attach::Init_Internal(void*)
char Thing_Attach::Init_Internal(void* data)
{
    Attach_InitData* d = (Attach_InitData*)data;
    SetPlayer(d->m_player);
    m_script = d->m_script;
    m_scaleB.x = m_scaleB.y = m_scaleB.z = 1.0f;
    m_scaleC.m_dirty = 1;
    m_scaleB.m_dirty = 1;
    m_color.m_dirty = 1;
    m_rotation = d->m_rotation;
    Matrix& xf = *GetMatrix();
    xf.FromQuaternion_(m_rotation, 1.0f);
    *(Vector*)GetMatrix()->m[3] = d->m_pos;
    if (m_script->m_spin)
        m_spinSpeed = RandomAdd(m_script->m_spin->m_speed, m_script->m_spin->m_speedRange);
    Script_Attach* script = m_script;
    Script_ColorKey_ARRAY* colors = &script->m_colorKeys;
    int still = 1;
    if (colors->m_count > 1 || script->m_scaleB.m_count > 1 || script->m_scaleC.m_count > 1)
        still = 0;
    m_static = still;
    if (script->m_cone == 1)
        m_minFacing = (float)cos(script->m_coneDef->m_angle * 0.017453292f);
    ExtractColorKey(colors, &m_color, 0.0f);
    ExtractScaleKey(&m_script->m_scaleB, &m_scaleB, 0.0f);
    ExtractScaleKey(&m_script->m_scaleC, &m_scaleC, 0.0f);
    m_thingFlags |= 0x41000;
    m_occludeTimer = 100;
    m_alpha = 1.0f;
    GetVelocity()->x = 0.0f;
    GetVelocity()->y = 0.0f;
    GetVelocity()->z = 1.0f;
    m_attached = (s8)(d->m_attached != 0);
    m_hidden = 0;
    script = m_script;
    if (script->m_animated == 0)
        m_frame = RandomArraySelection(script->m_frameCount);
    else if (script->m_animated == 2) {
        m_frame = RandomArraySelection(script->m_frameCount);
        m_frameLeft = m_script->m_frameTime;
    } else {
        m_frame = 0;
        m_frameLeft = script->m_frameTime;
    }
    switch (m_script->m_type) {
    case 1:
        m_timeLeft = m_script->m_lifetime;
        break;
    }
    return true;
}

// FUNCTION: PMR 0x00481F10 // PSP: Thing_Attach::Release_Internal()
void Thing_Attach::Release_Internal()
{
}

// FUNCTION: PMR 0x00481F20 // PSP: Thing_Attach::PreMove_Internal(char)
void Thing_Attach::PreMove_Internal(char paused)
{
    if (!paused && m_attached)
    {
        ExtractColorKey(&m_script->m_colorKeys, &m_color, g_fDeltaTimeMS);
        ExtractScaleKey(&m_script->m_scaleB, &m_scaleB, g_fDeltaTimeMS);
        Quaternion spin;
        spin(m_script->m_spin->m_axis, g_fDeltaTimeSec * m_spinSpeed * 0.017453292f);
        Quaternion q;
        q.Multiply(spin, m_rotation);
        m_rotation = q;
        Script_Attach* s = m_script;
        if (s->m_animated)
        {
            m_frameLeft -= g_iDeltaTimeMS;
            if (m_frameLeft < 0)
            {
                m_frame++;
                if (m_frame >= s->m_frameCount)
                    m_frame = 0;
                m_frameLeft = s->m_frameTime;
            }
        }
    }
}

// FUNCTION: PMR 0x00482010 // PSP: Thing_Attach::Move_Internal(char)
void Thing_Attach::Move_Internal(char a)
{
    if (a)
        return;
    if (!m_attached) {
        if (!m_static) {
            ExtractColorKey(&m_script->m_colorKeys, &m_color, g_fDeltaTimeMS);
            ExtractScaleKey(&m_script->m_scaleB, &m_scaleB, g_fDeltaTimeMS);
            ExtractScaleKey(&m_script->m_scaleC, &m_scaleC, g_fDeltaTimeMS);
        }
        Script_Attach* s = m_script;
        if (s->m_animated) {
            m_frameLeft -= g_iDeltaTimeMS;
            if (m_frameLeft < 0) {
                m_frame++;
                if (m_frame >= s->m_frameCount)
                    m_frame = 0;
                m_frameLeft = s->m_frameTime;
            }
        }
    }
    switch (m_script->m_type) {
    case 1:
        m_timeLeft -= g_iDeltaTimeMS;
        if (m_timeLeft < 0)
            Release();
        break;
    }
}

// FUNCTION: PMR 0x004820F0 // PSP: Thing_Attach::SlaveTransform(const Matrix*)
void Thing_Attach::SlaveTransform(const Matrix* m)
{
    if (!(m_attachFlags8 & 1))
    {
        Vector pos;
        pos = *(Vector*)GetMatrix()->m[3];
        Vector& p = *(Vector*)GetMatrix()->m[3];
        p.Transform(pos, *m);
        if (m_script->m_cone == 1)
        {
            m_attachFlags8 &= ~8;
            Vector cam;
            cam = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
            Vector dir;
            dir.Sub(*(Vector*)GetMatrix()->m[3], cam);
            dir.Normalize();
            Vector n;
            n.TransformOrientation(m_script->m_coneDef->m_normal, *m);
            float facing = -DotProduct(n, dir);
            if (facing < m_minFacing)
            {
                m_attachFlags8 |= 8;
                m_scaleB.m_dirty = 1;
                m_color.m_dirty = 1;
                m_scaleC.m_dirty = 1;
            }
            else
                m_alpha = (facing - m_minFacing) / (1.0f - m_minFacing);
        }
    }
    else
        SlaveTransformQuaternionOnly(m);
}

#if defined(_WIN64)
void Thing_Attach::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x00482220 // PSP: Thing_Attach::InvalidateRange(long, long)
void Thing_Attach::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

static inline Collisions_Process* CollisionsOf(ThingManager_Process* tm) { return tm->m_pCollisions; }

// FUNCTION: PMR 0x00482240 // PSP: Thing_Attach::DrawCorona()
void Thing_Attach::DrawCorona()
{
    float half = m_scaleB.x * 0.5f;
    float farZ = m_script->m_range->m_far;
    float nearZ = m_script->m_range->m_near;
    Vector scr;
    GfxBase()->WorldTo2DSpace(*(const Vector*)GetMatrix()->m[3], &scr);
    scr.y = 480.0f - scr.y;
    float depth = scr.w;
    if (scr.w > 0.0f && scr.w < farZ && scr.x > -half && half + 640.0f > scr.x && scr.y > -half
        && half + 480.0f > scr.y)
    {
        if (m_script->m_occlude)
        {
            m_occludeTimer -= (s16)g_iDeltaTimeMS;
            if (m_occludeTimer < 0)
            {
                float frac = 1.0f;
                Vector cam;
                cam = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
                Vector dir;
                dir.Sub(*(Vector*)GetMatrix()->m[3], cam);
                m_occluded = 0;
                m_occludeTimer = 100;
                if (m_pThingManager->m_pCollisions)
                {
                    u32 f = m_pThingManager->GetDOMMaskDefault(1);
                    if (CollisionsOf(m_pThingManager)->RayHitsTerrainAndObjects(f, &cam, &dir, &frac, 0, 0, 0))
                    {
                        m_occluded = 1;
                        return;
                    }
                }
            }
        }
        else
            m_occluded = 0;
        if (!m_occluded)
        {
            Color c = m_color.m_color;
            float a;
            if (depth > nearZ)
                a = (1.0f - (depth - nearZ) / (farZ - nearZ)) * m_alpha;
            else
                a = m_alpha;
            Script_Attach* d = m_script;
            u8 mode = d->m_blendMode;
            if (mode == 5)
                c.a = (u8)(m_color.m_color.a * a);
            else
            {
                c.r = (u8)(m_color.m_color.r * a);
                c.g = (u8)(m_color.m_color.g * a);
                c.b = (u8)(m_color.m_color.b * a);
            }
            Attach_Quad* q = (Attach_Quad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, d->m_frames[m_frame], c, (Gfx::BlendMode)mode, 10, 0);
            q->x = scr.x;
            q->y = scr.y;
            q->sx = m_scaleB.x;
            q->sy = m_scaleC.x;
        }
    }
}

// FUNCTION: PMR 0x00482510 // PSP: Thing_Attach::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Attach::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    if (!m_attached)
        Thing_Base::SlaveMove_Internal(m, v, c);
    else
        SlaveMove_PreMove_Internal(m_pThingManager->m_paused, m, v, c);
}

// Draw state of a sprite with its own colour (Gfx::DrawCmd); the colour's operator= takes its argument by value.
struct Attach_Color { u32 v; Attach_Color& operator=(Attach_Color o) { v = o.v; return *this; } };
struct Attach_Link { u32 m_p; Attach_Link() { m_p = 0; } };
struct Attach_DrawState
{
    u32 m_0;
    Attach_Link m_4;
    u32 m_8;
    u32 m_C;
    u32 m_10;
    Attach_Color m_14;
    u8 m_18;
    u8 m_19;
    u8 pad1A[2];
    u32 m_1C;
    Attach_DrawState(Attach_Color c)
    {
        m_0 = 0;
        m_4.m_p = 0;
        m_10 = 0xFFFF;
        m_8 = 0;
        m_C = 0;
        m_14.v = -1;
        m_14 = c;
        m_18 = 0;
        m_19 = 0;
        m_1C = 0;
    }
    void Set(u32 f) { m_0 |= f; m_4.m_p |= f; }
};
struct Attach_Vec3
{
    float x, y, z;
    Attach_Vec3& operator=(const Attach_Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
// The 3D sprite a light adds (Add3DSprite).
struct Attach_Light
{
    Attach_Vec3 m_pos;
    float m_C;
    float m_10;
    Attach_Color m_14;
    u8 pad18[0x1E - 0x18];
    u8 m_1E;
    u8 m_1F;
};

// FUNCTION: PMR 0x00482550 // PSP: Thing_Attach::Draw_Internal()
char Thing_Attach::Draw_Internal()
{
    if (m_attachFlags & 1)
    {
        __w64 unsigned int tex = m_script->m_frames[m_frame];
        if (m_pThingManager->m_pThingLights)
            m_pThingManager->m_pThingLights->LightThing(this);
        if (m_script->m_colorKeys.m_count)
        {
            u32 g = Gfx::DrawCmd::mask[1];
            Attach_DrawState s((Attach_Color&)m_color.m_color);
            s.Set(g);
            Singleton<Gfx::GFX_Base>::pSingleton->PushDrawCmd((const Gfx::DrawCmd&)s);
        }
        m_scaleB.w = 1.0f;
#if defined(__LP64__) || defined(_WIN64)
        GfxBase()->DrawShape(*(const sbi::Shape::Header*)tex, m_rotation, PMR_LOAD_VEC(&m_scaleB), *(const Vector*)GetMatrix()->m[3]);
#else
        GfxBase()->DrawShape(*(const sbi::Shape::Header*)tex, m_rotation, (const Vector&)m_scaleB, *(const Vector*)GetMatrix()->m[3]);
#endif
        if (m_script->m_colorKeys.m_count)
        {
            Singleton<Gfx::GFX_Base>::pSingleton->PopDrawCmd(1);
            return true;
        }
    }
    else if (!(m_attachFlags & 8))
    {
        Singleton<Gfx::GFX_Base>::pSingleton->SetWorldMatrix(Matrix_Base::m_identity);
        switch (m_script->m_kind)
        {
        case 0:
        {
            Attach_Light* l = (Attach_Light*)Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(m_script->m_frames[m_frame]);
            l->m_pos = *(const Attach_Vec3*)GetMatrix()->m[3];
            l->m_C = m_scaleB.x;
            l->m_10 = m_scaleC.x;
            l->m_14 = (Attach_Color&)m_color.m_color;
            l->m_1F = m_script->m_blendMode;
            l->m_1E = 0;
            break;
        }
        case 1:
            DrawCorona();
            return true;
        }
    }
    return true;
}
