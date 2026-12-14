#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Plane.h"
#include "pmr/math_util.h"
#include "pmr/Player.h"
#include "pmr/ThingSource_Base.h"
#include "pmr/Collisions_Process.h"
#include "pmr/RandomNumberGenerator.h"
#include "PMR/agents/d2c_things.h"
#include <math.h>
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

bool FloatsEqual(const float a, const float b, const float eps);
class Script_CollisionProperties;

class BulletHoles_Process
{
public:
    void AddBulletHole(const Matrix* m, float size, u16 texture, u32 mode, u32 color, int life, bool flip);
};

class ThingSource_Projectile : public ThingSource_Base
{
public:
#if !defined(_MSC_VER)
    virtual void PmrNativeGetThing();
#endif
    virtual void PreMove_Finish(ProcessManager* processes, Thing_Projectile* projectile) = 0;
    virtual u32 GetProximityDetectionDOMTypeMask(const ThingManager_Process* things) = 0;
};

struct DOMEntryData
{
    u32 m_mask;
    void* m_pThing;
    const Vector* m_pVelocity;
};

class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius) = 0;
    virtual void MoveObject(u32 id, const Vector* pos) = 0;
    virtual void SetRadius(u32 id, float radius) = 0;
    virtual void FreeObject(u32 id) = 0;
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max) = 0;
};

class Script_SurfaceScript;
namespace CollisionLib {
class CollisionInfo
{
public:
    CollisionInfoThing m_a;
    u8 pad8[0x14 - 0x8];
    CollisionInfoThing m_b;
    u8 pad1c[0x30 - 0x1C];
    Vector m_pos;
    Plane m_plane;
    u8 pad50[0x60 - 0x50];
    Script_SurfaceScript* m_pSurface;
    u8 pad64[0x90 - 0x64];
};
class __declspec(align(16)) CollisionQuery
{
public:
    void Init(Script_CollisionProperties* props, const Matrix* m, const Vector* dir, float length,
              CollisionActor_Base* actor, u32 flags, int nodeType);
    u8 pad0[PMR_SIZEOF_CollisionQuery];
};
}
// The other side of a hit: either a thing, or valid while the id is not -1.
static inline bool IsValid(const CollisionInfoThing& t)
{
    return t.m_invalid == 0 ? t.m_pThing != 0 : t.m_pThing != (Thing_Base*)-1;
}

// A surface: its id (the hit rules' key), whether impacts spawn on it, the impact direction it wants, its
// bullet-hole kind and its own hole texture / def, its debris things.
struct Script_BulletHole { float m_size, m_sizeRange; int m_life, m_lifeRange; u8 m_mode; u8 pad11[3]; u32* m_color; };
#if defined(__LP64__) || defined(_WIN64)
template <class T> struct FileWord32
{
    u32 m_v;
    operator T*() const { return (T*)(unsigned long long)m_v; }
    T* operator->() const { return (T*)(unsigned long long)m_v; }
};
#define PMR_FILE_PTR32(T) FileWord32<T>
#else
#define PMR_FILE_PTR32(T) T*
#endif
class Script_SurfaceScript
{
public:
    u32 m_id;
    u8 pad4[0x8 - 0x4];
    float m_restitution;
    u8 padc[PMR_VIEW_SIZE(0x69 - 0xC, 0x89 - 0xC)];
    u8 m_spawnImpact;
    u8 m_impactDir;
    u8 m_bulletHoleMode;
    u8 pad6C[0x70 - 0x6C];
    u32 m_debrisCount;
    PMR_FILE_PTR32(u32) m_debris;
    u16 m_holeTexture;
    u8 pad7A[2];
    PMR_FILE_PTR32(Script_BulletHole) m_hole;
};

// The projectile script.
struct Script_ProjectileHit
{
    u32* m_surface;
    u8 m_dir;
    u8 pad5[3];
    __w64 unsigned int m_thing;
    int m_damage;
    int m_damageRange;
};
struct Script_ProjectileHole        // the projectile's bullet hole
{
    u16 m_texture;
    u8 pad2[2];
    bool m_flip;
    u8 m_mode;
    u8 pad6[2];
    float m_size, m_sizeRange;
    int m_life, m_lifeRange;
    u32* m_color;
};
struct Script_ProjectileTrail { float m_offset; float m_range; u32 m_script; };   // hitscan trail (Thing_Tracer)
struct Script_ProjectileShot { float m_range; u8 pad4[4]; Script_ProjectileTrail* m_trail; };
struct Script_ProjectileRange { u32 m_base, m_range; };
struct Script_ProjectileRangeF { float m_base, m_range; };
class Script_Slave_ARRAY { public: u32 m_count; void* m_data; u32 m_8; };
class Script_Projectile
{
public:
    u8 m_flag27;
    u8 m_kind;
    u8 m_state;
    u8 m_rotMode;
    int m_life, m_lifeRange;
    int m_damage, m_damageRange;
    float m_thrust;
    float m_maxSpeed;
    float m_bounce;
    __w64 unsigned int m_bounceThing;
    const Script_TargetInfo* m_targetInfo;
    float m_mass;
    u8 pad2c[0x30 - 0x2C];
    Script_CollisionProperties* m_collision;
    float m_impulse;
    __w64 unsigned int m_hitThing;
    u32 m_hitCount;
    Script_ProjectileHit* m_hits;
    __w64 unsigned int m_endThing;
    u8 m_trailMode;
    u8 m_bulletHoles;
    u8 m_aim;
    u8 pad4b;
    __w64 unsigned int m_trailThing;
    void* m_trail;
    Script_ProjectileHole* m_hole;
    Script_ProjectileShot* m_shot;
    u8 pad5c[0x60 - 0x5C];
    u32 m_slaveCount;
    void* m_slaves;
    float m_proximityRadius;
    int m_proximityPeriod;
};
#if !defined(_MSC_VER) && (defined(__LP64__) || defined(_WIN64))
static_assert(__builtin_offsetof(Script_Projectile, m_hitThing) == 0x48 && __builtin_offsetof(Script_Projectile, m_trailThing) == 0x70
              && __builtin_offsetof(Script_Projectile, m_shot) == 0x88 && __builtin_offsetof(Script_Projectile, m_slaveCount) == 0x94
              && __builtin_offsetof(Script_Projectile, m_slaves) == 0x98 && __builtin_offsetof(Script_Projectile, m_proximityPeriod) == 0xA4
              && sizeof(Script_ProjectileHit) == 0x20 && __builtin_offsetof(Script_ProjectileHit, m_thing) == 0x10
              && __builtin_offsetof(Script_SurfaceScript, m_spawnImpact) == 0x89 && __builtin_offsetof(Script_SurfaceScript, m_debrisCount) == 0x90
              && __builtin_offsetof(Script_SurfaceScript, m_hole) == 0x9C, "Script_Projectile / Hit / SurfaceScript natively");
#endif

// The thing header of every init data.
struct ThingInitHeader
{
    int m_team;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad8[0x10 - 8];
#endif
};
#if !defined(_MSC_VER)
static_assert(sizeof(ThingInitHeader) == 0x10, "ThingInitHeader: the init data's members start at +0x10");
#endif

struct NewProjectileData : public ThingInitHeader
{
    Vector m_pos;
    Vector m_velocity;
    float m_gravity;
    u8 pad34[0x40 - 0x34];
    Quaternion m_rotation;
    Script_Projectile* m_script;
    Player_Base* m_player;
    u8 m_flag27;
    u8 pad59[0x5C - 0x59];
    u32 m_target;
};

// Thing_EventSequence's init data (impact, trail and end things).
struct EventSequence_InitData : public ThingInitHeader
{
    Vector m_pos;
    Quaternion m_rotation;
    Vector m_velocity;
    Vector m_spin;
    __w64 unsigned int m_thingType;
    Player_Base* m_player;
    float m_58;
    float m_5c;
    u8 pad60[4];
    u8 m_flag;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(EventSequence_InitData, m_player) == 0x58 && __builtin_offsetof(EventSequence_InitData, m_flag) == 0x6C),
              "EventSequence_InitData natively (Thing_EventSequence.cpp's m_script / m_player / m_flag27)");
#endif

// Thing_Tracer's init data (the hitscan trail).
struct Tracer_InitData
{
    int m_team;
    Thing_Base* m_owner;
    u8 pad8[PMR_VIEW_SIZE(0x20 - 0x8, 0x10)];
    Quaternion m_rotation;
    u8 pad30[0x40 - 0x30];
    __w64 unsigned int m_script;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad44[4];
#endif
    u32 m_48;
    float m_4c;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Tracer_InitData, m_owner) == 8 && __builtin_offsetof(Tracer_InitData, m_rotation) == 0x20
              && __builtin_offsetof(Tracer_InitData, m_script) == 0x40 && __builtin_offsetof(Tracer_InitData, m_48) == 0x48), "Tracer_InitData natively (Thing_Tracer.cpp's m_script +0x40)");
#endif

struct EngineProcesses { ThingManager_Process* m_pThingManager; };
struct ProcessManager_Head { void* pad[0x78 / 4]; };
class ProcessManager : public ProcessManager_Head, public EngineProcesses {};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(ProcessManager_Head) == 2 * 0x78, "the thing manager slot (pointer-sized slots)");
#endif
class InterfaceManager_Process : public Process_Base
{
public:
    ProcessManager* m_pProcessManager;
};
static inline EngineProcesses* Engine() { return Singleton<InterfaceManager_Process>::pSingleton->m_pProcessManager; }

static inline ThingManager_Process* Things() { return Engine()->m_pThingManager; }
static inline Collisions_Process* CollisionsOf(ThingManager_Process* tm) { return tm->m_pCollisions; }
static inline bool TestFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }
static inline float Dot(const Vector& a, const Vector& b) { return DotProduct(a, b); }
static inline Player_Base* PlayerOf(Thing_Base* t) { return t ? t->m_pPlayer : 0; }
static inline int TeamOf(Thing_Base* t) { return t ? t->m_team : 0; }
static inline void InvTransform(Vector& r, const Vector& v, const Matrix& m) { r.InvTransform(v, m); }

// DYNINIT: PMR 0x004F6FC0
TypeRegistrationObject Thing_Projectile::m_TypeID(1, "Thing_Projectile");

// FUNCTION: PMR 0x00489760 // PSP: Thing_Projectile::GetCollisionProperties(Matrix*)
void* Thing_Projectile::GetCollisionProperties(Matrix* m)
{
    if (!m_script || m_script->m_state != 3)
        return 0;
    if (m && TestFlag(this, 2))
        *m = m_slaveMatrix;
    return m_script->m_collision;
}

// FUNCTION: PMR 0x004897B0 // PSP: Thing_Projectile::Release_Internal()
void Thing_Projectile::Release_Internal()
{
}

// FUNCTION: PMR 0x004897C0 // PSP: Thing_Projectile::Draw_Internal()
char Thing_Projectile::Draw_Internal()
{
    return true;
}

// FUNCTION: PMR 0x004897D0 // PSP: Thing_Projectile::GetMass()
float Thing_Projectile::GetMass()
{
    return m_script->m_mass;
}

#if defined(_WIN64)
void Thing_Projectile::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x004897E0 // PSP: Thing_Projectile::InvalidateRange(long, long)
void Thing_Projectile::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x00489800 // PSP: Thing_Projectile::ProximityDetection()
void Thing_Projectile::ProximityDetection()
{
    m_proximityTimer -= g_iDeltaTimeMS;
    if (m_proximityTimer < 0 && m_pThingManager->m_pDynamicObjectManager) {
        ThingSource_Projectile* source = (ThingSource_Projectile*)m_pThingTypeData->m_pSource;
        if (source) {
            u32 mask = source->GetProximityDetectionDOMTypeMask(m_pThingManager);
            if (mask > 0) {
                DOMEntryData hits[16];
                Vector sphere;
                float radius = m_script->m_proximityRadius;
                Thing_Base* self = GetSource();
                sphere = *(Vector*)GetMatrix()->m[3];
                *(float*)&sphere.w = radius;
                u32 n = m_pThingManager->m_pDynamicObjectManager->GetObjectsWithinRadius(sphere, mask, hits, 16);
                for (u32 i = 0; i < n; i++) {
                    Thing_Base* o = (Thing_Base*)hits[i].m_pThing;
                    if (o && o != self) {
                        CollisionLib::CollisionInfo info;
                        float impulse = Dot(*(Vector*)GetMatrix()->m[2], *GetVelocity());
                        impulse *= 0.01f;
                        radius = 1.0f / GetMass();
                        impulse = impulse / (1.0f / o->GetMass() + radius);
                        info.m_pos.x = o->GetMatrix()->m[3][0];
                        info.m_pos.y = o->GetMatrix()->m[3][1];
                        info.m_pos.z = o->GetMatrix()->m[3][2];
                        info.m_plane(*(Vector*)GetMatrix()->m[2], 1.0f);
                        info.m_a.m_invalid = 0;
                        info.m_b.m_invalid = 0;
                        info.m_a.m_pThing = this;
                        info.m_b.m_pThing = o;
                        HandleThingCollision(o);
                        o->DynamicCollideImpact(&info, -impulse, GetDamagePoints());
                        GetVelocity()->x = 0.0f;
                        GetVelocity()->y = 0.0f;
                        GetVelocity()->z = 0.0f;
                        Release();
                        m_thingFlags |= 0x1000;
                        return;
                    }
                }
            }
            m_proximityTimer += m_script->m_proximityPeriod;
        }
    }
}

// FUNCTION: PMR 0x004899F0 // PSP: Thing_Projectile::YAim(Vector*, float, float)
void Thing_Projectile::YAim(Vector* target, float a, float b)
{
    Vector axis(1.0f, 0.0f, 0.0f, 1.0f);
    Vector local;
    local.InvTransform(*target, *GetMatrix());
    float angle = (float)atan2(local.y, local.z);
    if (FloatsEqual(angle, 0.0f, 0.2617994f))
    {
        float speed = GetVelocity()->Magnitude();
        Quaternion turn;
        turn(axis, -angle);
        Quaternion rot;
        rot.Multiply(m_rotation, turn);
        m_rotation = rot;
        Matrix& m = *GetMatrix();
        m.FromQuaternion_(m_rotation, 1.0f);
        Matrix* xf = GetMatrix();
        GetVelocity()->x = speed * xf->m[2][0];
        GetVelocity()->y = speed * GetMatrix()->m[2][1];
        GetVelocity()->z = speed * GetMatrix()->m[2][2];
    }
}

// FUNCTION: PMR 0x00489B20 // PSP: Thing_Projectile::HandleThingCollision(Thing_Base*)
void Thing_Projectile::HandleThingCollision(Thing_Base* thing)
{
    __w64 unsigned int type = m_script->m_hitThing;
    Vector dir;
    dir = *(Vector*)thing->GetMatrix()->m[3];
    dir.y += thing->GetRadius();
    dir -= *(Vector*)GetMatrix()->m[3];
    dir.Normalize();
    dir *= thing->GetRadius();
    if (thing->GetSurfaceScript() && m_script->m_hitCount) {
        for (u32 i = 0; i < m_script->m_hitCount; i++) {
            if (m_script->m_hits[i].m_surface && *m_script->m_hits[i].m_surface == thing->GetSurfaceScript()->m_id) {
                SetDamagePoints(RandomAdd_s32(m_script->m_hits[i].m_damage, m_script->m_hits[i].m_damageRange));
                if (m_script->m_hits[i].m_thing)
                    type = m_script->m_hits[i].m_thing;
            }
        }
    }
    if (type) {
        EventSequence_InitData d;
        d.m_58 = 0.0f;
        d.m_5c = 0.0f;
        d.m_player = m_pPlayer;
        d.m_thingType = type;
        d.m_spin.Zero();
        d.m_flag = (m_thingFlags >> 27) & 1;
        d.m_velocity = *GetVelocity();
        dir += *(Vector*)thing->GetMatrix()->m[3];
        d.m_pos = dir;
        d.m_rotation.w = 1.0f;
        d.m_rotation.x = 0.0f;
        d.m_rotation.y = 0.0f;
        d.m_rotation.z = 0.0f;
        d.m_team = m_team;
        d.m_4 = 0;
        m_pThingManager->CreateThing(m_pParent, 0x129960A0, &d);
        m_hitThing = 1;
    }
}

// FUNCTION: PMR 0x00489D40 // PSP: Thing_Projectile::ResetTargetingScript()
void Thing_Projectile::ResetTargetingScript()
{
    m_hasTargetInfo = false;
    m_targetInfo = 0;
}

// FUNCTION: PMR 0x00489D50 // PSP: Thing_Projectile::SetTargetingScript(const Script_TargetInfo*)
void Thing_Projectile::SetTargetingScript(const Script_TargetInfo* info)
{
    m_hasTargetInfo = true;
    m_targetInfo = info;
}

// FUNCTION: PMR 0x00489D70 // PSP: Thing_Projectile::GetTargetingScript() const
const Script_TargetInfo* Thing_Projectile::GetTargetingScript() const
{
    if (m_hasTargetInfo)
        return m_targetInfo;
    return m_script->m_targetInfo;
}

// FUNCTION: PMR 0x00489D90 // PSP: Thing_Projectile::Init_Internal(void*)
char Thing_Projectile::Init_Internal(void* data)
{
    NewProjectileData* d = (NewProjectileData*)data;
    Thing_Base* thing = 0;
    if (d->m_script->m_flag27 && d->m_flag27)
        m_thingFlags |= 0x8000000;
    else
        m_thingFlags &= ~0x8000000;
    if (d->m_player)
        thing = d->m_player->m_thing;
    m_collisionCount = 0;
    SetDamagePoints(RandomAdd_s32(d->m_script->m_damage, d->m_script->m_damageRange));
    m_script = d->m_script;
    ResetTargetingScript();
    m_lifeTime = RandomAdd_s32(m_script->m_life, m_script->m_lifeRange);
    *(Vector*)GetMatrix()->m[3] = d->m_pos;
    m_rotation = d->m_rotation;
    *GetVelocity() = d->m_velocity;
    m_gravity = d->m_gravity;
    m_pPlayer = d->m_player;
    m_spinAxis.x = 0.0f;
    m_spinAxis.y = 0.0f;
    m_spinAxis.z = 1.0f;
    m_spinSpeed = 0.0f;
    m_hitThing = 0;
    m_proximityTimer = 0;
    if (m_script->m_trailMode == 1)
    {
        Script_ProjectileRange* r = (Script_ProjectileRange*)m_script->m_trail;
        m_trailStep = RandomAdd((float)r->m_base, (float)r->m_range);
    }
    else if (m_script->m_trailMode == 2)
    {
        Script_ProjectileRangeF* r = (Script_ProjectileRangeF*)m_script->m_trail;
        m_trailStep = RandomAdd(r->m_base, r->m_range);
    }
    m_trailAccum = 0.0f;
    Matrix* xf = GetMatrix();
    xf->FromQuaternion_(m_rotation, 1.0f);
    m_shape = 3;
    switch (m_script->m_kind)
    {
    case 0:
    case 1:
    case 6:
        m_thingFlags = (m_thingFlags & ~0x1000) | 0x400;
        m_pThingManager->AddToDOM(this);
        break;
    case 5:
        m_thingFlags |= 0x1400;
        m_pThingManager->AddToDOM(this);
        break;
    }
    m_168 = 0;
    m_16C = 0;
    m_170 = 0;
    m_target = 0;
    if (thing && m_script->m_impulse != 0.0f)
    {
        Vector* vel = GetVelocity();
        const Vector& fwd = *(Vector*)GetMatrix()->m[2];
        float d = (DotProduct(fwd, *vel));
        float invB = 1.0f / thing->GetMass();
        float invS = 1.0f / GetMass();
        CollisionLib::CollisionInfo hit;
        hit.m_plane(*(Vector*)GetMatrix()->m[2], 1.0f);
        hit.m_pos = *(Vector*)GetMatrix()->m[3];
        hit.m_pSurface = 0;
        hit.m_a.m_pThing = thing;
        hit.m_b.m_pThing = 0;
        Vector n;
        Vector t;
        {
            Vector r;
            r.Sub(hit.m_pos, *(Vector*)thing->GetMatrix()->m[3]);
            n = hit.m_plane;
            Vector c;
            c.Cross(r, n);
            Vector inertia;
            thing->GetInverseLocalInertiaTensor(&inertia);
            Vector lc;
            lc.InvTransformOrientation(c, *thing->GetMatrix());
            Vector li;
            li.x = inertia.x * lc.x;
            li.y = inertia.y * lc.y;
            li.z = inertia.z * lc.z;
            Vector wc;
            wc.TransformOrientation(li, *thing->GetMatrix());
            t.Cross(wc, r);
        }
        float vn = -d;
        float j = -((thing->GetSurfaceScript()->m_restitution + 1.0f) * vn);
        float denom;
        {
            Vector sum;
            sum.Add(t, *(Vector*)GetMatrix()->m[2]);
            denom = DotProduct(sum, *(Vector*)GetMatrix()->m[2]) + (invS + invB);
        }
        if ((*(u32*)&denom & 0x7F800000) == 0x7F800000)
            denom = 1.0f;
        thing->DynamicCollideImpact(&hit, -(m_script->m_impulse / denom * j), 0);
    }
    Player_Base* saved = m_pThingManager->m_pSlaveOwner;
    m_pThingManager->m_pSlaveOwner = m_pPlayer;
#if defined(__LP64__) || defined(_WIN64)
    Script_Slave_ARRAY slaves;
    slaves.m_count = m_script->m_slaveCount;
    slaves.m_data = m_script->m_slaves;
    slaves.m_8 = 0;
    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &slaves, 0xFF);
#else
    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, (Script_Slave_ARRAY*)&m_script->m_slaveCount, 0xFF);
#endif
    m_pThingManager->m_pSlaveOwner = saved;
    SetRadius(50.0f);
    return true;
}

// FUNCTION: PMR 0x0048A1F0 // PSP: Thing_Projectile::PreMove_Internal(char)
void Thing_Projectile::PreMove_Internal(char a)
{
    Quaternion spin;
    spin(m_spinAxis, g_fDeltaTimeSec * m_spinSpeed);
    Quaternion q;
    q.Multiply(m_rotation, spin);
    m_rotation = q;
    GetVelocity()->y += g_fDeltaTimeSec * m_gravity;
    if (m_script->m_thrust != 0.0f) {
        float t = g_fDeltaTimeSec * m_script->m_thrust;
        GetVelocity()->x += t * GetMatrix()->m[2][0];
        GetVelocity()->y += t * GetMatrix()->m[2][1];
        GetVelocity()->z += t * GetMatrix()->m[2][2];
    }
    float lenSq = GetVelocity()->MagnitudeSquared();
    float maxSpeed = m_script->m_maxSpeed;
    if (lenSq > maxSpeed * maxSpeed) {
        float k = 1.0f / (float)sqrt(lenSq);
        GetVelocity()->x *= k;
        GetVelocity()->y *= k;
        GetVelocity()->z *= k;
    }
    if (m_script->m_proximityRadius != 0.0f && m_script->m_state != 3)
        ProximityDetection();
    if (m_target && !m_target->IsAValidTarget(0, (ETargetingType)0))
        m_target = 0;
    if (m_script->m_aim == 2 && m_target) {
        Vector aim;
        m_target->GetTargetingPosition(aim);
        Vector dir;
        dir = aim;
        dir -= *(Vector*)GetMatrix()->m[3];
        dir.Normalize();
        dir.GetMatrix(*GetMatrix(), *(Vector*)GetMatrix()->m[1]);
        float speed = GetVelocity()->Magnitude();
        *GetVelocity() = *(Vector*)GetMatrix()->m[2];
        *GetVelocity() *= speed;
    }
    if (m_script->m_state != 3) {
        ThingSource_Projectile* source = (ThingSource_Projectile*)m_pThingTypeData->m_pSource;
        if (source)
            source->PreMove_Finish(m_pThingManager->m_pProcessManager, this);
    }
}

// FUNCTION: PMR 0x0048A470 // PSP: Thing_Projectile::TrailUpdate(float)
void Thing_Projectile::TrailUpdate(float dt)
{
    u8 mode = m_script->m_trailMode;
    if (mode == 0)
        return;
    if (mode == 1)
        m_trailAccum += dt * 1000.0f;
    else if (mode == 2) {
        Vector moved;
        moved.Scale(*GetVelocity(), dt);
        m_trailAccum += moved.Magnitude();
    }
    if (m_trailAccum >= 0.0f) {
        Vector pos;
        pos = *(Vector*)GetMatrix()->m[3];
        Vector step;
        step.Scale(*GetVelocity(), -m_trailStep);
        if (m_trailStep != 0.0f && m_trailAccum > m_trailStep) {
            do {
                __w64 unsigned int type = m_script->m_trailThing;
                if (type) {
                    EventSequence_InitData d;
                    d.m_thingType = type;
                    d.m_pos = pos;
                    d.m_rotation = m_rotation;
                    d.m_velocity = *GetVelocity();
                    d.m_player = m_pPlayer;
                    d.m_58 = 0.0f;
                    d.m_5c = 0.0f;
                    d.m_spin.Zero();
                    d.m_flag = (m_thingFlags >> 27) & 1;
                    d.m_team = m_team;
                    d.m_4 = 0;
                    m_pThingManager->CreateThing(m_pParent, 0x129960A0, &d);
                }
                m_trailAccum -= m_trailStep;
                pos += step;
            } while (m_trailAccum > m_trailStep);
        }
    }
}

// FUNCTION: PMR 0x0048A630 // PSP: Thing_Projectile::MoveBase()
void Thing_Projectile::MoveBase()
{
    float dt = g_fDeltaTimeSec;
    m_collisionCount = 0;
    if (m_lifeTime < 0) {
        __w64 unsigned int type = m_script->m_endThing;
        if (type) {
            EventSequence_InitData d;
            d.m_thingType = type;
            d.m_pos = *(Vector*)GetMatrix()->m[3];
            d.m_rotation = m_rotation;
            d.m_velocity = *GetVelocity();
            d.m_player = m_pPlayer;
            d.m_58 = 0.0f;
            d.m_5c = 0.0f;
            d.m_spin.Zero();
            d.m_flag = (m_thingFlags >> 27) & 1;
            d.m_team = m_team;
            d.m_4 = 0;
            m_pThingManager->CreateThing(m_pParent, 0x129960A0, &d);
        }
        Release();
    }
    m_lifeTime -= g_iDeltaTimeMS;
    TrailUpdate(dt);
}

// FUNCTION: PMR 0x0048A720 // PSP: static Thing_Projectile::DynamicCollisionCorrection(ThingManager_Process*, Thing_Projectile*, Script_Projectile*, Thing_Base*, Matrix&, CollisionLib::CollisionInfo*, int&)
void Thing_Projectile::DynamicCollisionCorrection(ThingManager_Process* things, Thing_Projectile* proj,
                                                  Script_Projectile* script, Thing_Base* owner, Matrix& m,
                                                  CollisionLib::CollisionInfo* info, int& damage)
{
    Matrix* xf = &m;
    damage = RandomAdd_s32(script->m_damage, script->m_damageRange);
    Script_SurfaceScript* surface = info->m_pSurface;
    if (proj && (proj->m_thingFlags & 1))
        return;
    Vector dir;
    dir = info->m_plane;
    Thing_Base* other = info->m_b.Get();
    if (proj) {
        if (++proj->m_collisionCount > 8)
            return;
        if (info->m_b.Get() == proj) {
            other = info->m_a.Get();
            dir.Negate();
        }
    }
    switch (script->m_kind) {
    case 1: {
        if (!proj)
            return;
        if (!(Dot(*proj->GetVelocity(), dir) < 0.0f))
            return;
        float d = DotProduct(dir, *proj->GetVelocity());
        Vector n;
        n.Scale(dir, d + d);
        *proj->GetVelocity() -= n;
        *proj->GetVelocity() *= script->m_bounce;
        ((Vector*)proj->GetMatrix()->m[3])->ScaleAdd(*proj->GetVelocity(), g_fDeltaTimeSec);
        __w64 unsigned int type = script->m_bounceThing;
        if (!type)
            return;
        EventSequence_InitData msg;
        msg.m_player = proj->m_pPlayer;
        msg.m_58 = 0.0f;
        msg.m_5c = 0.0f;
        msg.m_thingType = type;
        msg.m_spin.Zero();
        msg.m_velocity = *proj->GetVelocity();
        msg.m_pos = *(Vector*)proj->GetMatrix()->m[3];
        msg.m_rotation = dir;
        msg.m_flag = (proj->m_thingFlags >> 27) & 1;
        msg.m_team = proj->m_team;
        msg.m_4 = 0;
        things->CreateThing(proj->m_pParent, 0x129960A0, &msg);
        return;
    }
    case 6:
        if (!proj)
            return;
        if (other) {
            Matrix a;
            a = *proj->GetMatrix();
            Matrix b;
            b.Transpose3x3(*other->GetMatrix());
            proj->GetMatrix()->Multiply3x3(b, a);
            proj->m_rotation = *proj->GetMatrix();
            InvTransform(*(Vector*)proj->GetMatrix()->m[3], *(Vector*)a.m[3], *other->GetMatrix());
            if (proj->m_domId) {
                things->m_pDynamicObjectManager->FreeObject(proj->m_domId);
                proj->m_domId = 0;
            }
            proj->m_slaveType = 0xEF;
            things->m_activeList.Remove(proj);
            other->m_slaves.Append(proj);
            proj->GetVelocity()->Zero();
            return;
        } else {
            proj->m_thingFlags |= 0x20;
            proj->GetVelocity()->Zero();
            return;
        }
    case 0: {
    Quaternion x0;
    Quaternion x1;
    Quaternion x2;
    Quaternion x3;
    Quaternion x4;
    Quaternion x5;
    Quaternion x6;
    Quaternion x7;
        if (!proj || !proj->m_hitThing) {
            __w64 unsigned int type = script->m_hitThing;
            bool found = false;
            if (surface && script->m_hitCount) {
                for (u32 i = 0; i < script->m_hitCount && !found; i++) {
                    Script_ProjectileHit* e = &script->m_hits[i];
                    if (e->m_surface && *e->m_surface == surface->m_id) {
                        Script_ProjectileHit* sel = 0;
                        switch (e->m_dir) {
                        case 0:
                            sel = &script->m_hits[i];
                            break;
                        case 1:
                            if (dir.y > 0.1f || surface->m_impactDir == 1)
                                sel = &script->m_hits[i];
                            break;
                        case 2:
                            if ((dir.y < 0.1f && dir.y > -0.1f) || surface->m_impactDir == 2)
                                sel = &script->m_hits[i];
                            break;
                        case 3:
                            if (dir.y < -0.1f || surface->m_impactDir == 3)
                                sel = &script->m_hits[i];
                            break;
                        }
                        if (sel) {
                            damage = RandomAdd_s32(sel->m_damage, sel->m_damageRange);
                            type = sel->m_thing;
                            found = true;
                        }
                    }
                }
            }
            if (type && (!surface || surface->m_spawnImpact)) {
                float d = (DotProduct(dir, *(Vector*)xf->m[2]));
                EventSequence_InitData msg;
                Quaternion q;
                Vector axis;
                float a;
                switch (script->m_rotMode) {
                case 0:
                    msg.m_rotation = *xf;
                    break;
                case 1:
                    if (d < -0.97f) {
                        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
                        q(up, 3.1415925f);
                        x0 = *xf;
                        msg.m_rotation.Multiply(q, x0);
                    } else {
                        a = SafeAcos(d);
                        axis.Cross(*(Vector*)xf->m[2], dir);
                        if (d > 0.99f)
                            axis = *(Vector*)xf->m[0];
                        else
                            axis.Normalize();
                        q(axis, a);
                        x1 = *xf;
                        msg.m_rotation.Multiply(q, x1);
                    }
                    break;
                case 2:
                    if (d < -0.97f) {
                        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
                        q(up, 3.1415925f);
                        x2 = *xf;
                        msg.m_rotation.Multiply(q, x2);
                    } else {
                        if (d > 0.97f)
                            a = -1.5707964f;
                        else
                            a = SafeAcos(d) - 1.5707964f;
                        axis.Cross(*(Vector*)xf->m[2], dir);
                        if (d > 0.99f)
                            axis = *(Vector*)xf->m[0];
                        else
                            axis.Normalize();
                        q(axis, a + a);
                        x3 = *xf;
                        msg.m_rotation.Multiply(q, x3);
                    }
                    break;
                }
                msg.m_thingType = type;
                msg.m_velocity.Zero();
                Player_Base* player = PlayerOf(owner);
                msg.m_player = player;
                msg.m_58 = 0.0f;
                msg.m_5c = 0.0f;
                msg.m_spin.Zero();
                msg.m_flag = proj ? (proj->m_thingFlags >> 27) & 1 : 0;
                int team = TeamOf(owner);
                msg.m_team = team;
                if (other) {
                    msg.m_pos.InvTransform(*(Vector*)xf->m[3], *other->GetTransform());
                    msg.m_4 = (__w64 unsigned int)other->m_pMaster;
                    things->CreateSlave(owner, other, &other->m_slaves, 0x129960A0, &msg, 0xEF, 0xFF);
                } else {
                    msg.m_pos = *(Vector*)xf->m[3];
                    msg.m_pos.ScaleAdd(dir, 0.1f);
                    msg.m_4 = 0;
                    things->CreateThing(owner, 0x129960A0, &msg);
                }
            }
        }
        if (proj)
            proj->GetVelocity()->Zero();
        if (!proj || !proj->m_hitThing) {
            if (info->m_pSurface && surface->m_debrisCount > 0) {
                EventSequence_InitData msg;
                msg.m_thingType = surface->m_debris[RandomAdd_s32(0, surface->m_debrisCount)];
                msg.m_pos = info->m_pos;
                msg.m_velocity.Zero();
                Player_Base* player = PlayerOf(owner);
                msg.m_player = player;
                msg.m_58 = 0.0f;
                msg.m_5c = 0.0f;
                msg.m_spin.Zero();
                msg.m_flag = proj ? (proj->m_thingFlags >> 27) & 1 : 0;
                int team = TeamOf(owner);
                msg.m_team = team;
                msg.m_4 = 0;
                float d = DotProduct(dir, *(Vector*)xf->m[2]);
                Quaternion q;
                Vector axis;
                if (d < -0.985f) {
                    Vector up(0.0f, 1.0f, 0.0f, 1.0f);
                    q(up, 3.1415925f);
                    x4 = *xf;
                    msg.m_rotation.Multiply(q, x4);
                } else {
                    float a = SafeAcos(d);
                    axis.Cross(*(Vector*)xf->m[2], dir);
                    if (d > 0.99f)
                        axis = *(Vector*)xf->m[0];
                    else
                        axis.Normalize();
                    q(axis, a);
                    x5 = *xf;
                    msg.m_rotation.Multiply(q, x5);
                }
                things->CreateThing(owner, 0x129960A0, &msg);
            }
        }
        if (!info->m_b.Get() && info->m_pSurface && script->m_bulletHoles) {
            switch (surface->m_bulletHoleMode) {
            case 0:
            case 2: {
                float d = DotProduct(dir, *(Vector*)xf->m[2]);
                Quaternion r;
                Quaternion q;
                Vector axis;
                if (d < -0.985f) {
                    Vector up(0.0f, 1.0f, 0.0f, 1.0f);
                    q(up, 3.1415925f);
                    x6 = *xf;
                    r.Multiply(q, x6);
                } else {
                    float a = SafeAcos(d);
                    axis.Cross(*(Vector*)xf->m[2], dir);
                    if (d > 0.99f)
                        axis = *(Vector*)xf->m[0];
                    else
                        axis.Normalize();
                    q(axis, a);
                    x7 = *xf;
                    r.Multiply(q, x7);
                }
                Matrix hole;
                hole.FromQuaternion_(r, 1.0f);
                *(Vector*)hole.m[3] = info->m_pos;
                Vector t;
                t = info->m_plane;
                ((Vector*)hole.m[3])->ScaleAdd(t, 0.05f);
                if (things->m_pBulletHoles) {
                    if (surface->m_bulletHoleMode == 0) {
                        float size = RandomAdd(script->m_hole->m_size, script->m_hole->m_sizeRange);
                        float life = (float)RandomAdd_s32(script->m_hole->m_life, script->m_hole->m_lifeRange);
                        Script_ProjectileHole*& h = script->m_hole;
                        things->m_pBulletHoles->AddBulletHole(&hole, size, h->m_texture, h->m_mode, *script->m_hole->m_color,
                                                              (int)life, script->m_hole->m_flip);
                    } else {
                        float size = RandomAdd(surface->m_hole->m_size, surface->m_hole->m_sizeRange);
                        float life = (float)RandomAdd_s32(surface->m_hole->m_life, surface->m_hole->m_lifeRange);
                        Script_BulletHole* h = surface->m_hole;
                        things->m_pBulletHoles->AddBulletHole(&hole, size, surface->m_holeTexture, h->m_mode, *h->m_color,
                                                              (int)life, script->m_hole->m_flip);
                    }
                }
                break;
            }
            }
        }
        if (proj) {
            proj->Release();
            proj->m_flag12 = 1;
        }
        break;
    }
    }
}

// FUNCTION: PMR 0x0048B340 // PSP: static Thing_Projectile::CreateNewProjectile(Thing_Base*, NewProjectileData&)
Thing_Base* Thing_Projectile::CreateNewProjectile(Thing_Base* owner, NewProjectileData& data)
{
    NewProjectileData* f = &data;
    if (f->m_script->m_aim == 1)
    {
        Matrix m(f->m_rotation);
        *(Vector*)m.m[3] = f->m_pos;
        CollisionLib::CollisionQuery query;
        query.Init(f->m_script->m_collision, &m, (Vector*)m.m[2], f->m_script->m_shot->m_range, 0, 0, 0);
        Engine()->m_pThingManager->m_pCollisions->m_collisionManager.AddActorToExclusionList(owner, 1, 0);
        CollisionLib::CollisionInfo hit;
        if (CollisionsOf(Engine()->m_pThingManager)->m_collisionManager.ActorCollides(query, &hit, 0))
        {
            Matrix xf;
            xf = m;
            *(Vector*)xf.m[3] = hit.m_pos;
            int damage;
            DynamicCollisionCorrection(Engine()->m_pThingManager, 0, f->m_script, owner, xf, &hit, damage);
            if (hit.m_b.Get())
            {
                hit.m_a.m_pThing = owner;
                hit.m_a.m_invalid = 0;
                hit.m_b.Get()->DynamicCollideImpact(&hit, 0, damage);
            }
        }
        if (f->m_script->m_shot->m_trail)
        {
            Tracer_InitData s;
            s.m_script = f->m_script->m_shot->m_trail->m_script;
            s.m_4c = 0.0f;
            s.m_48 = 0;
            s.m_rotation = m;
            s.m_owner = owner;
            Thing_Tracer* trail = (Thing_Tracer*)Things()->CreateThing(owner, 0x129BAA2D, &s);
            if (trail)
            {
                Vector from;
                from = *(Vector*)m.m[3];
                from.ScaleAdd(*(Vector*)m.m[2], f->m_script->m_shot->m_trail->m_offset);
                Vector to;
                if (IsValid(hit.m_b))
                {
                    to = hit.m_pos;
                    Vector d;
                    d.Sub(to, from);
                    if (d.Magnitude() > f->m_script->m_shot->m_trail->m_range)
                    {
                        to = from;
                        to.ScaleAdd(*(Vector*)m.m[2], f->m_script->m_shot->m_trail->m_range);
                    }
                }
                else
                {
                    to = from;
                    to.ScaleAdd(*(Vector*)m.m[2], f->m_script->m_shot->m_trail->m_range);
                }
                trail->SetExtents(from, to);
            }
        }
        return 0;
    }
    Thing_Base* p = Engine()->m_pThingManager->CreateThing(owner, 0x129A6FB6, f);
    if (p && f->m_script->m_aim == 2 && owner)
    {
        Thing_Base* t = owner->GetProjectileTarget(f->m_target);
        p->SetTarget(t, 0);
    }
    return p;
}

// FUNCTION: PMR 0x0048B650 // PSP: Thing_Projectile::Move_Internal(char)
void Thing_Projectile::Move_Internal(char a)
{
    if (!a)
    {
        MoveBase();
        CollideWithForceBoxes();
    }
}

// FUNCTION: PMR 0x0048B670 // PSP: Thing_Projectile::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_Projectile::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float speed, int damage)
{
    if (!TestFlag(this, 22)) {
        Thing_Base* other = info->m_a.Get() == this ? info->m_b.Get() : info->m_a.Get();
        SetHitPoints(GetHitPoints() - damage, other);
    }
    if (info) {
        if (m_script->m_kind != 1) {
            Vector n;
            n = info->m_plane;
            GetVelocity()->ScaleAdd(n, speed / m_script->m_mass);
        }
        int fx;
        Thing_Base* parent = m_pParent;
        DynamicCollisionCorrection(m_pThingManager, this, m_script, parent, *GetMatrix(), info, fx);
        SetDamagePoints(fx);
    }
}
