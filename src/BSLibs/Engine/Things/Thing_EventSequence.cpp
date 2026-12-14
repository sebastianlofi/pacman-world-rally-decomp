#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Singleton.h"
#include "pmr/Player.h"
#include "pmr/Collisions_Process.h"
#include "pmr/RandomNumberGenerator.h"
#include "PMR/agents/d2c_things.h"
#include <math.h>
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

void RandomNumberGenerator_GetRandomVector(Vector* out);
void RandomNumberGenerator_GetRandomSubMatrix(Matrix* out);
void SinCos(float degrees, float* s, float* c);

namespace Gfx {
struct CameraPosition
{
    u32 m_index;
    u32 m_4, m_8, m_c;
    Vector m_pos;
    CameraPosition();
};
class GFX_Base { public: int GetAllCameraPositions(CameraPosition* out); };
}

class ViewManager_Process { public: bool IsPointInFrontofCamera(Vector* pos, float fov, float* distSq); };

struct DOMEntryData { u32 m_mask; void* m_pThing; const Vector* m_pVelocity; };
class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius) = 0;
    virtual void MoveObject(u32 id, const Vector* pos) = 0;
    virtual void SetRadius(u32 id, float radius) = 0;
    virtual void FreeObject(u32 id) = 0;
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max) = 0;
};

class Script_Slave_ARRAY { public: u32 m_count; void* m_data; u32 m_8; };

struct Script_BlastTargets
{
    u32 m_local;
    u32 m_4;
    u8 m_8;
    u8 m_lineOfSight;
    u8 m_a, m_b;
#if defined(_MSC_VER)
    u32 m_c;
#else
    void* m_c;
#endif
    u32 m_count;
    u32* m_types;
    u32 m_18;
    Script_Slave_ARRAY m_slaves;
};
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(Script_BlastTargets, m_count) == 0x18 && __builtin_offsetof(Script_BlastTargets, m_types) == 0x20
              && __builtin_offsetof(Script_BlastTargets, m_slaves) == 0x30, "Script_BlastTargets natively (pmr/PackRecords_Thing.h)");
#endif
struct Script_BlastRange { float m_inner; float m_outer; float m_x[5]; };
class Script_Blast
{
public:
    u32 m_0;
    Script_BlastTargets* m_targets;
    u32 m_8[PMR_VIEW_SIZE(0x24 - 8, 0x48 - 0x10) / 4];
    Script_BlastRange* m_range;
    u8 m_mode;
};
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(Script_Blast, m_range) == 0x48 && __builtin_offsetof(Script_Blast, m_mode) == 0x50, "Script_Blast natively");
#endif

struct RangeF { float lo, hi; };
struct Script_Cmd_Advanced
{
    RangeF m_count;
    RangeF m_speed;
    RangeF m_spin;
    RangeF m_inherit;
    RangeF m_life;
    u8 m_shape;
    u8 m_29;
    u8 m_velKind;
    u8 m_2b;
    float m_jitter;
    RangeF* m_rot;
    void* m_vel;
};
struct BoxVelocity { RangeF x, y, z; };                                 // kind 1: one random range per axis
struct AxisScale { float x, y, z; };                                    // kind 2, model 0
struct HalfSpace { u8 m_side; u8 m_1, m_2, m_3; float m_scale; };       // kind 2, model 1
struct Cone                                                             // kind 2, model 2
{
    RangeF m_len;
    u8 m_axis;
    u8 m_scaled;
    u8 m_spin;
    u8 m_0b;
    float m_scale;
    float m_turns;
};
struct DirVelocity { RangeF m_speed; u8 m_model; u8 m_9, m_a, m_b; void* m_data; };   // kind 2 (Script_DirVelocity)
struct ViewVelocity { RangeF m_speed; float m_jitter; };

// Init_Internal's data (every thing that spawns an event sequence fills it).
struct EventSequence_InitData
{
    int m_team;
    u32 m_4, m_8, m_c;
    Vector m_pos;
    Quaternion m_rotation;
    Vector m_velocity;
    Vector m_spin;
    Script_EventSequence* m_script;
    Player_Base* m_player;
    float m_speedScale;
    float m_5c;
    u32 m_60;
    u8 m_flag27;
};

static inline bool TestFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

// DYNINIT: PMR 0x004F6EE0
TypeRegistrationObject Thing_EventSequence::m_TypeID(1, "Thing_EventSequence");

// FUNCTION: PMR 0x0047E2B0 // PSP: Thing_EventSequence::Release_Internal()
void Thing_EventSequence::Release_Internal()
{
}

#if defined(_WIN64)
void Thing_EventSequence::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x0047E2C0 // PSP: Thing_EventSequence::InvalidateRange(long, long)
void Thing_EventSequence::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x0047E2E0 // PSP: Thing_EventSequence::InCameraRange(float, char*)
int Thing_EventSequence::InCameraRange(float dist, char* visible)
{
    ProcessManager* active = m_pThingManager->m_pProcessManager;
    *visible = true;
    if (active)
    {
        ViewManager_Process* views = m_pThingManager->m_pViewManager;
        if (views)
        {
            if (!views->IsPointInFrontofCamera((Vector*)GetMatrix()->m[3], 45.0f, &m_cameraDistSq))
                *visible = false;
        }
    }
    if (dist * dist > m_cameraDistSq)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x0047E350 // PSP: Thing_EventSequence::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_EventSequence::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    SlaveMove_TransformQuaternionOnly(m, v, c);
}

// FUNCTION: PMR 0x0047E360 // PSP: Thing_EventSequence::SlaveTransform(const Matrix*)
void Thing_EventSequence::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

static inline bool IsReleasedThing(const Thing_Base* t) { return (t->m_thingFlags & 1) != 0; }
static inline bool IsRemote(const Thing_Base* t) { return ((t->m_thingFlags >> 4) & 1) != 0; }

// FUNCTION: PMR 0x0047E370 // PSP: Blast_Action(Thing_Base*, Script_Blast*, Vector*, Player_Base*)
void Blast_Action(Thing_Base* thing, Script_Blast* blast, Vector* pos, Player_Base* player)
{
    ThingManager_Process* things = thing->m_pThingManager;
    if (!things->m_pDynamicObjectManager)
        return;
    Script_BlastRange rg;
    rg.m_inner = blast->m_range->m_inner;
    rg.m_outer = blast->m_range->m_outer;
    float inner2 = rg.m_inner * rg.m_inner;
    u32 n = 0;
    u32 mask = 0;
    float outer2 = rg.m_outer * rg.m_outer;
    for (u32 i = 0; i < blast->m_targets->m_count; i++)
    {
        ThingTypeData* d = things->GetThingTypeData(blast->m_targets->m_types[i]);
        if (d)
            mask |= d->m_domMask;
    }
    DOMEntryData hits[0x100];
    if (mask)
    {
        Vector s;
        s = *pos;
        s.w = rg.m_outer;
        n = things->m_pDynamicObjectManager->GetObjectsWithinRadius(s, mask, hits, 0x100);
    }
    for (u32 k = 0; k < n; k++)
    {
        Thing_Base* o = (Thing_Base*)hits[k].m_pThing;
        if (!o)
            continue;
        float t = 1.0f;
        switch (blast->m_mode)
        {
        case 0:
            if (player && player == o->m_pPlayer)
                continue;
            break;
        case 2:
            if (player && o->m_pPlayer != player)
                continue;
            break;
        }
        if (IsReleasedThing(o))
            continue;
        if (IsRemote(o) && !blast->m_targets->m_local)
            continue;
        if (o->m_thingFlags & 0x201000)
            continue;
        if (o->GetThingShape(0) == 0 || o->GetThingShape(0) == 3)
            continue;
        float dsq = pos->DistanceSquared(*(Vector*)o->GetMatrix()->m[3]);
        if (!(dsq < outer2))
            continue;
        float f = 1.0f;
        if (blast->m_targets->m_lineOfSight)
        {
            Collisions_Process* c = things->m_pCollisions;
            if (!c)
                continue;
            if (c->RayHitsTerrain(pos, (Vector*)o->GetMatrix()->m[3], &f, 0))
                continue;
        }
        if (dsq > inner2)
            t = (rg.m_outer - sqrtf(dsq)) / (rg.m_outer - rg.m_inner);
        if (o->ProcessBlast(blast, pos, t, thing))
            o->InitAllSlavesNow(&blast->m_targets->m_slaves, 0x85);
    }
}

// FUNCTION: PMR 0x0047E5C0 // PSP: Thing_EventSequence::Init_Internal(void*)
char Thing_EventSequence::Init_Internal(void* data)
{
    EventSequence_InitData* d = (EventSequence_InitData*)data;
    *GetVelocity() = d->m_velocity;
    m_rotation = d->m_rotation;
    SetPlayer(d->m_player);
    m_spin = d->m_spin;
    m_speedScale = d->m_speedScale;
    Matrix& m = *GetMatrix();
    m.FromQuaternion_(m_rotation, 1.0f);
    *(Vector*)GetMatrix()->m[3] = d->m_pos;
    m_script = d->m_script;
    m_loopCount = 0;
    m_loopStart = 0;
    m_wait = 0;
    m_index = 0;
    m_randCount = 0;
    m_randFirst = 0;
    m_randSpan = 0;
    m_randState = false;
    m_shape = 0;
    m_160 = d->m_60;
    if (d->m_flag27)
        m_thingFlags |= 0x8000000;
    else
        m_thingFlags &= ~0x8000000;
    m_rotation = d->m_rotation;
    m_thingFlags |= 0x1028;
    return true;
}

// FUNCTION: PMR 0x0047E6B0 // PSP: Thing_EventSequence::Advanced_GetOffset(Script_Cmd_Advanced*, Matrix*, Vector*)
void Thing_EventSequence::Advanced_GetOffset(Script_Cmd_Advanced* desc, Matrix* owner, Vector* out)
{
    switch (desc->m_velKind) {
    default:
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
        out->w = 0.0f;
        break;
    case 3: {
        ViewVelocity* v = (ViewVelocity*)desc->m_vel;
        Gfx::CameraPosition views[4];
        u32 count = Singleton<Gfx::GFX_Base>::pSingleton->GetAllCameraPositions(views);
        float best = 0.0f;
        float speed = RandomAdd(v->m_speed.lo, v->m_speed.hi);
        Vector off;
        RandomNumberGenerator_GetRandomVector(&off);
        off.x *= v->m_jitter;
        off.y *= v->m_jitter;
        off.z *= v->m_jitter;
        for (u32 i = 0; i < count; i++) {
            float d = views[i].m_pos.DistanceSquared(*(Vector*)owner->m[3]);
            if (i == 0 || d < best) {
                best = d;
                out->x = (views[i].m_pos.x - owner->m[3][0]) + off.x;
                out->y = (views[i].m_pos.y - owner->m[3][1]) + off.y;
                out->z = (views[i].m_pos.z - owner->m[3][2]) + off.z;
                if (d == 0.0f) {
                    out->z = 0.0f;
                    out->y = 0.0f;
                    out->x = 0.0f;
                    out->w = 0.0f;
                } else {
                    out->Normalize();
                    out->x = speed * out->x;
                    out->y = speed * out->y;
                    out->z = speed * out->z;
                }
            }
        }
        break;
    }
    case 2: {
        DirVelocity* v = (DirVelocity*)desc->m_vel;
        float speed = RandomAdd(v->m_speed.lo, v->m_speed.hi);
        switch (v->m_model) {
        case 2: {
            Cone* c = (Cone*)v->m_data;
            float len = RandomAdd(c->m_len.lo, c->m_len.hi);
            float t = 1.0f;
            if (c->m_len.hi != 0.0f) {
                if (c->m_scaled && c->m_scale != 0.0f) {
                    t = 1.0f - (len - c->m_len.lo) / (c->m_scale * c->m_len.hi);
                    speed *= t;
                } else {
                    t = 1.0f - (len - c->m_len.lo) / c->m_len.hi;
                }
            }
            float angle;
            if (c->m_spin) {
                float a = c->m_turns * 360.0f;
                if (c->m_scaled)
                    angle = a * c->m_scale * t;
                else
                    angle = a * t;
            } else {
                angle = RandomAdd(0.0f, 360.0f);
            }
            float s, co;
            SinCos(angle, &s, &co);
            switch (c->m_axis) {
            case 2:
                out->x = co * speed;
                out->z = len;
                out->y = s * speed;
                break;
            case 1:
                out->x = co * speed;
                out->y = len;
                out->z = s * speed;
                break;
            case 0:
                out->x = len;
                out->y = co * speed;
                out->z = s * speed;
                break;
            }
            break;
        }
        case 1: {
            HalfSpace* h = (HalfSpace*)v->m_data;
            Vector k(1.0f, 1.0f, 1.0f, 0.0f);
            RandomNumberGenerator_GetRandomVector(out);
            switch (h->m_side) {
            case 4:
                if (out->x < 0.0f)
                    out->x *= -1.0f;
                k.x = h->m_scale;
                break;
            case 5:
                if (out->x > 0.0f)
                    out->x *= -1.0f;
                k.x = h->m_scale;
                break;
            case 2:
                if (out->y < 0.0f)
                    out->y *= -1.0f;
                k.y = h->m_scale;
                break;
            case 3:
                if (out->y > 0.0f)
                    out->y *= -1.0f;
                k.y = h->m_scale;
                break;
            case 0:
                if (out->z < 0.0f)
                    out->z *= -1.0f;
                k.z = h->m_scale;
                break;
            case 1:
                if (out->z > 0.0f)
                    out->z *= -1.0f;
                k.z = h->m_scale;
                break;
            }
            out->x = k.x * out->x * speed;
            out->y = k.y * out->y * speed;
            out->z = k.z * speed * out->z;
            break;
        }
        case 0: {
            AxisScale* a = (AxisScale*)v->m_data;
            RandomNumberGenerator_GetRandomVector(out);
            out->x = (out->x * speed) * a->x;
            out->y = a->y * out->y * speed;
            out->z = speed * a->z * out->z;
            break;
        }
        }
        break;
    }
    case 1: {
        BoxVelocity* b = (BoxVelocity*)desc->m_vel;
        out->x = RandomAdd(b->x.lo, b->x.hi);
        out->y = RandomAdd(b->y.lo, b->y.hi);
        out->z = RandomAdd(b->z.lo, b->z.hi);
        break;
    }
    }
}

// FUNCTION: PMR 0x0047EBA0 // PSP: Thing_EventSequence::EventSeq_Advanced_GetInitData(Script_Cmd_Advanced*, Vector*, Vector*, Quaternion*, Vector*)
void Thing_EventSequence::EventSeq_Advanced_GetInitData(Script_Cmd_Advanced* desc, Vector* vel, Vector* pos, Quaternion* rot, Vector* spin)
{
    float inherit = RandomAdd(desc->m_inherit.lo, desc->m_inherit.hi);
    Vector v;
    Advanced_GetOffset(desc, GetMatrix(), &v);
    Vector off;
    Vector a;
    Vector b;
    Matrix mat;
    switch (desc->m_shape) {
    case 0: {
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        a.x = 0.0f;
        a.y = 0.0f;
        a.z = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        if (rot)
            *rot = m_rotation;
        break;
    }
    case 2: {
        RangeF* r = desc->m_rot;
        float rx = RandomDirVar(r[1].lo, r[1].hi);
        float ry = -RandomDirVar(r[0].lo, r[0].hi);
        float rz = RandomDirVar(r[2].lo, r[2].hi);
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        Matrix e;
        e(rx * 0.017453292f, ry * 0.017453292f, rz * 0.017453292f);
        e.m[3][0] = e.m[3][1] = e.m[3][2] = 0.0f;
        mat.Multiply(e, *GetMatrix());
        a.x = 0.0f;
        a.y = 0.0f;
        a.z = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, mat);
        spin->TransformOrientation(b, mat);
        break;
    }
    case 3: {
        Vector d;
        mat = *GetMatrix();
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        d = v;
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        if (d.x == 0.0f && d.y == 0.0f && d.z == 0.0f) {
            d.x = 0.0f;
            d.y = 0.0f;
            d.z = 1.0f;
        } else {
            d.Normalize();
        }
        a.x = d.x * len;
        a.y = d.y * len;
        a.z = d.z * len;
        b.x = d.x * sp;
        b.y = d.y * sp;
        b.z = d.z * sp;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        break;
    }
    case 5: {
        Vector d;
        mat = *GetMatrix();
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        Vector j;
        RandomNumberGenerator_GetRandomVector(&j);
        j.x *= desc->m_jitter;
        j.y *= desc->m_jitter;
        j.z *= desc->m_jitter;
        if (desc->m_velKind != 3) {
            Gfx::CameraPosition views[4];
            u32 count = Singleton<Gfx::GFX_Base>::pSingleton->GetAllCameraPositions(views);
            float best = 0.0f;
            for (u32 i = 0; i < count; i++) {
                float dist = views[i].m_pos.DistanceSquared(*(Vector*)GetMatrix()->m[3]);
                if (i == 0 || dist < best) {
                    best = dist;
                    d.x = views[i].m_pos.x - GetMatrix()->m[3][0];
                    d.y = views[i].m_pos.y - GetMatrix()->m[3][1];
                    d.z = views[i].m_pos.z - GetMatrix()->m[3][2];
                }
            }
        }
        v += j;
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        d.Normalize();
        a.x = d.x * len;
        a.y = d.y * len;
        a.z = d.z * len;
        b.x = d.x * sp;
        b.y = d.y * sp;
        b.z = d.z * sp;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        break;
    }
    case 1:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11: {
        Matrix m;
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        float vx = v.x, vy = v.y, vz = v.z;
        RandomNumberGenerator_GetRandomSubMatrix(&m);
        if ((m.m[2][0] < 0.0f && desc->m_shape == 6) || (m.m[2][0] > 0.0f && desc->m_shape == 7)) {
            m.m[1][0] *= -1.0f;
            m.m[1][1] *= -1.0f;
            m.m[1][2] *= -1.0f;
            m.m[2][0] *= -1.0f;
            m.m[2][1] *= -1.0f;
            m.m[2][2] *= -1.0f;
        } else if ((m.m[2][1] < 0.0f && desc->m_shape == 8) || (m.m[2][1] > 0.0f && desc->m_shape == 9)) {
            m.m[0][0] *= -1.0f;
            m.m[0][1] *= -1.0f;
            m.m[0][2] *= -1.0f;
            m.m[2][0] *= -1.0f;
            m.m[2][1] *= -1.0f;
            m.m[2][2] *= -1.0f;
        } else if ((m.m[2][2] < 0.0f && desc->m_shape == 10) || (m.m[2][2] > 0.0f && desc->m_shape == 11)) {
            m.m[1][0] *= -1.0f;
            m.m[1][1] *= -1.0f;
            m.m[1][2] *= -1.0f;
            m.m[2][0] *= -1.0f;
            m.m[2][1] *= -1.0f;
            m.m[2][2] *= -1.0f;
        }
        a.x = m.m[2][0] * len;
        a.y = m.m[2][1] * len;
        a.z = m.m[2][2] * len;
        b.x = m.m[2][0] * sp;
        b.y = m.m[2][1] * sp;
        b.z = m.m[2][2] * sp;
        v.x = m.m[2][0] + v.x;
        v.y = m.m[2][1] + v.y;
        v.z = m.m[2][2] + v.z;
        if (rot)
            *rot = m;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        break;
    }
    }
    vel->x += inherit * GetVelocity()->x;
    vel->y += inherit * GetVelocity()->y;
    vel->z += inherit * GetVelocity()->z;
    pos->w = 1.0f;
}

// FUNCTION: PMR 0x0047F490 // PSP: Thing_EventSequence::Advanced_GetInitData_NonDirectional(Script_Cmd_Advanced*, Vector*, Vector*, Quaternion*, Vector*)
void Thing_EventSequence::Advanced_GetInitData_NonDirectional(Script_Cmd_Advanced* desc, Vector* vel, Vector* pos, Quaternion* rot, Vector* spin)
{
    float inherit = RandomAdd(desc->m_inherit.lo, desc->m_inherit.hi);
    Vector v;
    Advanced_GetOffset(desc, GetMatrix(), &v);
    Vector off;
    Vector a;
    Vector b;
    Matrix mat;
    switch (desc->m_shape) {
    case 0: {
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        a.x = 0.0f;
        a.y = 0.0f;
        a.z = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        if (rot)
            *rot = m_rotation;
        break;
    }
    case 2: {
        RangeF* r = desc->m_rot;
        float rx = RandomDirVar(r[1].lo, r[1].hi);
        float ry = -RandomDirVar(r[0].lo, r[0].hi);
        float rz = RandomDirVar(r[2].lo, r[2].hi);
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        Matrix e;
        e(rx * 0.017453292f, ry * 0.017453292f, rz * 0.017453292f);
        e.m[3][0] = e.m[3][1] = e.m[3][2] = 0.0f;
        mat.Multiply(e, *GetMatrix());
        a.x = 0.0f;
        a.y = 0.0f;
        a.z = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        b.x = 0.0f;
        b.y = 0.0f;
        b.z = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, mat);
        spin->TransformOrientation(b, mat);
        break;
    }
    case 3: {
        Vector d;
        mat = *GetMatrix();
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        d = v;
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        if (d.x == 0.0f && d.y == 0.0f && d.z == 0.0f) {
            d.x = 0.0f;
            d.y = 0.0f;
            d.z = 1.0f;
        } else {
            d.Normalize();
        }
        a.x = d.x * len;
        a.y = d.y * len;
        a.z = d.z * len;
        b.x = d.x * sp;
        b.y = d.y * sp;
        b.z = d.z * sp;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        break;
    }
    case 5: {
        Vector d;
        mat = *GetMatrix();
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        d = v;
        Vector j;
        RandomNumberGenerator_GetRandomVector(&j);
        j.x *= desc->m_jitter;
        j.y *= desc->m_jitter;
        j.z *= desc->m_jitter;
        if (desc->m_velKind != 3) {
            Gfx::CameraPosition views[4];
            u32 count = Singleton<Gfx::GFX_Base>::pSingleton->GetAllCameraPositions(views);
            float best = 0.0f;
            for (u32 i = 0; i < count; i++) {
                float dist = views[i].m_pos.DistanceSquared(*(Vector*)GetMatrix()->m[3]);
                if (i == 0 || dist < best) {
                    best = dist;
                    d.x = views[i].m_pos.x - GetMatrix()->m[3][0];
                    d.y = views[i].m_pos.y - GetMatrix()->m[3][1];
                    d.z = views[i].m_pos.z - GetMatrix()->m[3][2];
                }
            }
        }
        v += j;
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        d.Normalize();
        a.x = d.x * len;
        a.y = d.y * len;
        a.z = d.z * len;
        b.x = d.x * sp;
        b.y = d.y * sp;
        b.z = d.z * sp;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        break;
    }
    case 1:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11: {
        Vector d;
        mat = *GetMatrix();
        float len = RandomAdd(desc->m_speed.lo, desc->m_speed.hi);
        float sp = RandomAdd(desc->m_spin.lo, desc->m_spin.hi) * 0.001f;
        RandomNumberGenerator_GetRandomVector(&d);
        if ((d.x < 0.0f && desc->m_shape == 6) || (d.x > 0.0f && desc->m_shape == 7))
            d.x *= -1.0f;
        else if ((d.y < 0.0f && desc->m_shape == 8) || (d.y > 0.0f && desc->m_shape == 9))
            d.y *= -1.0f;
        else if ((d.z < 0.0f && desc->m_shape == 10) || (d.z > 0.0f && desc->m_shape == 11))
            d.z *= -1.0f;
        off.TransformOrientation(v, *GetMatrix());
        pos->Add(*(Vector*)GetMatrix()->m[3], off);
        a.x = d.x * len;
        a.y = d.y * len;
        a.z = d.z * len;
        b.x = d.x * sp;
        b.y = d.y * sp;
        b.z = d.z * sp;
        if (rot)
            *rot = mat;
        vel->TransformOrientation(a, *GetMatrix());
        spin->TransformOrientation(b, *GetMatrix());
        break;
    }
    }
    vel->x += inherit * GetVelocity()->x;
    vel->y += inherit * GetVelocity()->y;
    vel->z += inherit * GetVelocity()->z;
    pos->w = 1.0f;
}
