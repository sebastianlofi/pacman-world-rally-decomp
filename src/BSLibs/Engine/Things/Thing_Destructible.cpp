#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <math.h>
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Set.h"
#include "pmr/GFX_Base.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Player.h"
#include "pmr/Thing_Destructible.h"
#include "pmr/Script_Destructible.h"
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

struct WGX_TileBase
{
    u32 m_id;
    u16 m_type;
    u8 pad6[2];
    Thing_Base* m_thing;
    u8 padc[PMR_VIEW_SIZE(0x44 - 0xC, 0x50 - 0x10)];
    float m_drawDistance;
    u8 m_hasDrawDistance;
    u8 pad49[2];
    u8 m_generation;
    u8 m_animationIndex;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(WGX_TileBase, m_drawDistance) == 0x50 && __builtin_offsetof(WGX_TileBase, m_hasDrawDistance) == 0x54
              && __builtin_offsetof(WGX_TileBase, m_generation) == 0x57 && __builtin_offsetof(WGX_TileBase, m_animationIndex) == 0x58), "WGX_TileBase: the type-13 tile natively");
#endif
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };
class ThingLights_Process
{
public:
    bool AddThing(Thing_Base* thing, u32 period);
    bool RemoveThing(Thing_Base* thing);
    void LightThing(Thing_Base* thing);
};
class Players_Process { public: void RemovePlayer(Player_Base* player); };
class World_Process { public: void World_ThingKilled(Thing_Base* thing); };
class Triggers_Process { public: u8 pad0[PMR_TRIGGERS_PAUSED]; u8 m_missionOver; };
class ViewManager_Process { public: u8 pad0[PMR_VIEWMANAGER_PLAYERMODE]; int m_cameraMode; };                                 // > 1: split screen
namespace sbi {
class DistributedInterval
{
public:
    bool DoInterval(u32 id);
    void CreateObjectRandom(u32* id, int type, u32 ms);
    void DeleteObject(u32 id);
};
}
class Thing_RadarBlip : public Thing_Base { public: void SetHealthRatio(float ratio); };
class Motion { public: float GuessRadius(); };
class Thing_Motion : public Thing_Base { public: Motion m_motion; };
// The motion script a type-1 destructible's slave plays: its bounds.
struct Script_MotionBounds { u8 pad0[0x20]; float m_radius; };
struct Script_Motion { u8 pad0[PMR_VIEW_SIZE(0x40, 0x80)]; Script_MotionBounds* m_pBounds; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(Script_Motion, m_pBounds) == 0x80, "Script_Motion::m_40 natively (the translated record)");
#endif
namespace sbi { namespace Shape { struct Header { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x2C)]; float m_radius; Vector m_min; Vector m_max; }; } }
// Collision parts of a type-7 destructible (Thing_Base::GetLocalCollision): sphere radius and centre per part.
struct LocalCollisionPart { float m_radius; u32 m_4, m_8, m_c; Vector m_centre; };
struct LocalCollision { u32 m_count; LocalCollisionPart* m_pParts; };
class PosDataCache { public: Matrix m_matrix; Quaternion m_rotation; Vector m_velocity; };
struct Thing_Motion_InitData
{
    u32 m_team;
    Thing_Base* m_pOwner;
#if !(defined(__LP64__) || defined(_WIN64))
    u32 m_8, m_c;
#endif
    Vector m_position;
    Vector m_velocity;
    Quaternion m_rotation;
    Script_Motion* m_pScript;
    Script_Slave_ARRAY* m_pSlaves;
    __w64 unsigned int m_48;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Thing_Motion_InitData, m_velocity) == 0x20 && __builtin_offsetof(Thing_Motion_InitData, m_rotation) == 0x30
              && __builtin_offsetof(Thing_Motion_InitData, m_pScript) == 0x40 && __builtin_offsetof(Thing_Motion_InitData, m_pSlaves) == 0x48
              && __builtin_offsetof(Thing_Motion_InitData, m_48) == 0x50), "Thing_Motion_InitData natively");
#endif
struct Destructible_DebrisInitData
{
    u32 m_team;
    u32 m_4;
    u32 m_8, m_c;
    Vector m_position;
    Quaternion m_rotation;
    Vector m_velocity;
    Vector m_angularVelocity;
    __w64 unsigned int m_pScript;
    __w64 unsigned int m_54;
    float m_58;
    float m_5c;
    u32 m_60;
    u8 m_noGravity;
};

extern "C" int RandomAdd_s32(int base, int range);
void ExtractScaleKey(Script_VectorKey_ARRAY* keys, ScaleFrame* frame, float dt);
void ExtractScaleKeyDelta(Script_VectorKey_ARRAY* keys, ScaleFrame* frame, Vector& out);
float Destructible_GetBoundingBoxRadius(BoundingBox* box, const Vector* offset);

static inline bool ThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }
static inline void SetRotation(Matrix* m, const Quaternion& q) { m->FromQuaternion_(q, 1.0f); }
static inline void SetVector(Vector& v, float x, float y, float z, float w) { v(x, y, z, w); }

// DYNINIT: PMR 0x004F6F40
TypeRegistrationObject Thing_Destructible::m_TypeID(1, "Thing_Destructible");

// FUNCTION: PMR 0x00482F30 // PSP: Thing_Destructible::GetCollisionProperties(Matrix*)
void* Thing_Destructible::GetCollisionProperties(Matrix* m)
{
    if (!m_pScript || m_pScript->m_pPhysicalProperties->m_collisionType != 12)
        return 0;
    if (m && ThingFlag(this, 2))
        *m = m_slaveMatrix;
    return m_pScript->m_pPhysicalProperties->m_pCollisionProperties;
}

// FUNCTION: PMR 0x00482F80 // PSP: Thing_Destructible::GuessMotionSlaveRadius()
float Thing_Destructible::GuessMotionSlaveRadius()
{
    switch (m_pScript->m_type)
    {
    case 1:
    {
        Thing_Motion* slave = (Thing_Motion*)m_slaves.GetByType(0x1299609F);
        return slave->m_motion.GuessRadius();
    }
    default:
        return 0.0f;
    }
}

// FUNCTION: PMR 0x00482FB0 // PSP: Thing_Destructible::GetMass()
float Thing_Destructible::GetMass()
{
    return m_pScript->m_pPhysicalProperties->m_mass;
}

#if defined(_WIN64)
void Thing_Destructible::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x00482FC0 // PSP: Thing_Destructible::InvalidateRange(long, long)
void Thing_Destructible::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_pScript))
#else
    if ((long)m_pScript >= a && (long)m_pScript < b)
#endif
        Release();
}

// FUNCTION: PMR 0x00482FE0 // PSP: Thing_Destructible::GetScriptPhysicalProperties()
Script_Physical_Properties* Thing_Destructible::GetScriptPhysicalProperties()
{
    return m_pScript->m_pPhysicalProperties;
}

// FUNCTION: PMR 0x00482FF0 // PSP: Thing_Destructible::GetSurfaceScript()
Script_SurfaceScript* Thing_Destructible::GetSurfaceScript()
{
    return m_pScript->m_pPhysicalProperties->m_pSurfaceScript;
}

// FUNCTION: PMR 0x00483000 // PSP: Thing_Destructible::CollideWithRay(Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Destructible::CollideWithRay(Vector* from, Vector* dir, float maxDist, CollisionLib::CollisionInfo* info)
{
    Collisions_Process* coll = m_pThingManager->m_pCollisions;
    float d = coll->PhysicalProperties_CollideWithRay(m_pScript->m_pPhysicalProperties, GetMatrix(), from, dir, maxDist, info);
    if (info && d < maxDist)
    {
        info->m_velocity = *GetVelocity();
        if (m_pScript->m_animationCount > m_animationIndex && m_pScript->m_pAnimations[m_animationIndex].m_rotation.m_count)
        {
            Vector spin;
            ExtractScaleKeyDelta(&m_pScript->m_pAnimations[m_animationIndex].m_rotation, &m_rotationFrame, spin);
            spin.x *= 0.017453292f;
            spin.y *= 0.017453292f;
            spin.z *= 0.017453292f;
            Vector r;
            SetVector(r, info->m_point.x - GetMatrix()->m[3][0], info->m_point.y - GetMatrix()->m[3][1],
                info->m_point.z - GetMatrix()->m[3][2], 1.0f);
            Vector v;
            v.Cross(spin, r);
            info->m_velocity.x += v.x;
            info->m_velocity.y += v.y;
            info->m_velocity.z += v.z;
        }
    }
    return d;
}

// FUNCTION: PMR 0x00483170 // PSP: Thing_Destructible::GetAttachmentVelocity(const Vector&, Vector&)
void Thing_Destructible::GetAttachmentVelocity(const Vector& pos, Vector& out)
{
    out = *GetVelocity();
    if (m_pScript->m_animationCount > m_animationIndex && m_pScript->m_pAnimations[m_animationIndex].m_rotation.m_count)
    {
        Vector spin;
        ExtractScaleKeyDelta(&m_pScript->m_pAnimations[m_animationIndex].m_rotation, &m_rotationFrame, spin);
        spin.x *= 0.017453292f;
        spin.y *= 0.017453292f;
        spin.z *= 0.017453292f;
        Vector r;
        SetVector(r, pos.x - GetMatrix()->m[3][0], pos.y - GetMatrix()->m[3][1], pos.z - GetMatrix()->m[3][2], 1.0f);
        Vector v;
        v.Cross(spin, r);
        out += v;
    }
}

// FUNCTION: PMR 0x00483280 // PSP: Thing_Destructible::CollideWithSphere(Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Destructible::CollideWithSphere(Vector* from, float radius, Vector* dir, float maxDist,
                                            CollisionLib::CollisionInfo* info)
{
    Collisions_Process* coll = m_pThingManager->m_pCollisions;
    float t = coll->PhysicalProperties_CollideWithSphere(m_pScript->m_pPhysicalProperties, GetMatrix(), from, radius, dir,
                                                         maxDist, info);
    if (info && t < maxDist)
        info->m_velocity = *GetVelocity();
    return t;
}

// FUNCTION: PMR 0x004832F0 // PSP: Thing_Destructible::GetOrientedCollision()
void* Thing_Destructible::GetOrientedCollision()
{
    Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
    switch (props->m_collisionType)
    {
    case 0:
    case 3:
        if (ThingFlag(this, 14))
        {
            BoundingBox* box = props->m_pBoundingBox;
            Collisions_Process* coll = m_pThingManager->m_pCollisions;
            if (coll)
                coll->BuildOOB(*box, *GetMatrix(), *m_pOBox);
            m_thingFlags &= ~0x4000;
        }
        return m_pOBox;
    case 1:
    case 6:
        return m_pConvexHull;
    case 8:
        if (ThingFlag(this, 14))
        {
            BoundingBox* box = props->m_pBoundingBox;
            Collisions_Process* coll = m_pThingManager->m_pCollisions;
            coll->BuildOOB(*box, *GetMatrix(), *m_pOBox);
            m_thingFlags &= ~0x4000;
        }
        m_pOBox->m_pOuterBox = (Script_OuterBox*)m_pScript->m_pPhysicalProperties->m_pShapeData;
        ((Script_OuterBox*)m_pScript->m_pPhysicalProperties->m_pShapeData)->m_pOBox = m_pOBox;
        return m_pOBox;
    case 7:
        m_partsCollision.m_pMatrix = GetMatrix();
        m_partsCollision.m_pShape = m_pScript->m_pPhysicalProperties->m_pBoundingBox;
        return &m_partsCollision;
    default:
        return 0;
    }
}

// FUNCTION: PMR 0x00483430 // PSP: Thing_Destructible::ChangeTeam(unsigned char)
void Thing_Destructible::ChangeTeam(u8 team)
{
    Script_Destructible* script = m_pScript;
    if (script->m_teamCount && team < script->m_teamCount)
        m_slaves.ReleaseSlavesBySlaveType((u8)(script->m_slaves.m_count + 1));
    ChangeTeam(team);
    if (m_pScript->m_teamCount && team < m_pScript->m_teamCount)
        m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pTeams[m_team].m_slaves,
                                  m_pScript->m_slaves.m_count + 1);
}

// FUNCTION: PMR 0x004834B0 // PSP: Thing_Destructible::SetAnimationIndex(unsigned int)
void Thing_Destructible::SetAnimationIndex(u32 index)
{
    if (m_pScript->m_animationCount > index)
    {
        if (m_pScript->m_animationCount > m_animationIndex && m_pScript->m_pAnimations[m_animationIndex].m_slaves.m_count)
            m_slaves.ReleaseSlavesBySlaveType(0x65);
        m_positionFrame.m_dirty = true;
        m_rotationFrame.m_dirty = true;
        m_animationIndex = index;
        if (m_pScript->m_pAnimations[index].m_slaves.m_count)
            m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pAnimations[index].m_slaves, 0x65);
        if (m_d0 != -1 && m_pThingManager->m_pTiles)
            m_pThingManager->m_pTiles->GetTileByID(13, m_d0)->m_animationIndex = index;
    }
}

// FUNCTION: PMR 0x00483550 // PSP: Thing_Destructible::CacheAnimationIndex(unsigned int)
void Thing_Destructible::CacheAnimationIndex(u32 index)
{
    if (m_pScript->m_animationCount > index)
        m_cachedAnimationIndex = index;
}

// FUNCTION: PMR 0x00483570 // PSP: Destructible_GetBoundingBoxRadius(BoundingBox*, const Vector*)
float Destructible_GetBoundingBoxRadius(BoundingBox* box, const Vector* offset)
{
    float best = -99999.9f;
    Vector c[8];
    c[0].x = box->b.x; c[0].y = box->b.y; c[0].z = box->b.z;
    c[1].x = box->b.x; c[1].y = box->b.y; c[1].z = box->a.z;
    c[2].x = box->b.x; c[2].y = box->a.y; c[2].z = box->b.z;
    c[3].x = box->b.x; c[3].y = box->a.y; c[3].z = box->a.z;
    c[4].x = box->a.x; c[4].y = box->b.y; c[4].z = box->b.z;
    c[5].x = box->a.x; c[5].y = box->b.y; c[5].z = box->a.z;
    c[6].x = box->a.x; c[6].y = box->a.y; c[6].z = box->b.z;
    c[7].x = box->a.x; c[7].y = box->a.y; c[7].z = box->a.z;
    for (int i = 0; i < 8; i++)
    {
        c[i] += *offset;
        float d = c[i].Magnitude();
        if (d > best)
            best = d;
    }
    return best;
}

// FUNCTION: PMR 0x00483680 // PSP: Thing_Destructible::SetHitPoints(int, Thing_Base*)
void Thing_Destructible::SetHitPoints(int hp, Thing_Base* source)
{
    if (source && source->m_team == m_team)
        return;
    m_hitPoints = hp;
    if (!GetMaxHitPoints() || m_pScript->m_stageCount <= 0)
        return;
    Script_DestructibleStage* stages = m_pScript->m_pStages;
    int stage = 0;
    switch (stages->m_mode)
    {
    case 0:
    {
        int pct = m_hitPoints * 100 / GetMaxHitPoints();
        if (pct >= 100 && m_pScript->m_pStages->m_threshold == 100.0f)
            stage = 1;
        else
        {
            while (pct < (int)m_pScript->m_pStages[stage].m_threshold && stage < (int)m_pScript->m_stageCount)
                stage++;
        }
        break;
    }
    case 1:
        if ((float)GetHitPoints() <= stages->m_threshold)
            stage = 1;
        else
        {
            while ((float)GetHitPoints() < m_pScript->m_pStages[stage].m_threshold && stage < (int)m_pScript->m_stageCount)
                stage++;
        }
        break;
    }
    if (stage != m_stage)
    {
        m_stage = stage;
        m_slaves.ReleaseSlavesBySlaveType(0x9F);
        if (m_stage > 0 && m_pScript->m_pStages[m_stage - 1].m_slaves.m_count > 0)
        {
            m_pThingManager->m_pSlaveOwner = m_pPlayer;
            m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pStages[m_stage - 1].m_slaves, 0x9F);
            m_pThingManager->m_pSlaveOwner = 0;
        }
    }
}

// FUNCTION: PMR 0x004838A0 // PSP: Thing_Destructible::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Destructible::SlaveMove_Internal(Matrix* m, Vector* velocity, PosDataCache* cache)
{
    char paused = m_pThingManager->m_paused;
    cache->m_rotation = m_rotation;
    cache->m_matrix = *GetMatrix();
    cache->m_velocity = *GetVelocity();
    SlaveTransform(m);
    *GetVelocity() = *velocity;
    Move_Internal(paused);
    MoveSlaves();
    m_slaveMatrix = *GetMatrix();
    m_rotation = cache->m_rotation;
    *GetMatrix() = cache->m_matrix;
    *GetVelocity() = cache->m_velocity;
}

// FUNCTION: PMR 0x00483970 // PSP: Thing_Destructible::SlaveTransform(const Matrix*)
void Thing_Destructible::SlaveTransform(const Matrix* m)
{
    SlaveTransformQuaternionOnly(m);
}

// FUNCTION: PMR 0x00483980 // PSP: Thing_Destructible::GetBoneMatrix(unsigned int)
Matrix* Thing_Destructible::GetBoneMatrix(u32 bone)
{
    if (m_pScript->m_type == 1)
    {
        Thing_Base* slave = m_slaves.GetByType(0x1299609F);
        if (slave)
            return slave->GetBoneMatrix(bone);
    }
    return GetMatrix();
}

// FUNCTION: PMR 0x004839C0 // PSP: Thing_Destructible::ResetTargetingScript()
void Thing_Destructible::ResetTargetingScript()
{
    m_hasTargetingScript = false;
    m_pTargetingScript = 0;
}

// FUNCTION: PMR 0x004839D0 // PSP: Thing_Destructible::SetTargetingScript(const Script_TargetInfo*)
void Thing_Destructible::SetTargetingScript(const Script_TargetInfo* info)
{
    m_hasTargetingScript = true;
    m_pTargetingScript = info;
}

// FUNCTION: PMR 0x004839F0 // PSP: Thing_Destructible::GetTargetingScript() const
const Script_TargetInfo* Thing_Destructible::GetTargetingScript() const
{
    if (m_hasTargetingScript)
        return m_pTargetingScript;
    if (m_animationIndex < m_pScript->m_animationCount && m_pScript->m_pAnimations[m_animationIndex].m_pTargetInfo)
        return m_pScript->m_pAnimations[m_animationIndex].m_pTargetInfo;
    return m_pScript->m_pTargetInfo;
}

// FUNCTION: PMR 0x00483A30 // PSP: Thing_Destructible::HandleCollision(CollisionLib::CollisionInfo*)
char Thing_Destructible::HandleCollision(CollisionLib::CollisionInfo* info)
{
    if (GetMaxHitPoints() == 0)
    {
        DynamicCollideImpact(info, 0, 10);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00483A60
static float Max(float a, float b)
{
    return a > b ? a : b;
}

struct Script_CollisionExtents { u8 pad0[0x10]; float x, y, z; };
class Script_CollisionProperties { public: float m_radius; Script_CollisionExtents* m_pExtents; };
// FUNCTION: PMR 0x00483A80 // PSP: Thing_Destructible::Init_Internal(void*) // STANDIN: volatile alias for the extents read
char Thing_Destructible::Init_Internal(void* data)
{
    Thing_Destructible_InitData* init = (Thing_Destructible_InitData*)data;
    bool ok = false;
    m_pScript = init->m_pScript;
    m_culled = 0;
    m_stage = 0;
    ResetTargetingScript();
    bool skip = m_pThingTypeData->m_type == 0x129A4A7E && init->m_pScript->m_count >= init->m_pScript->m_maxCount;
    if (!skip)
    {
    m_hitByHuman = 0;
    init->m_pScript->m_count++;
    m_rotation = init->m_rotation;
    *GetVelocity() = init->m_velocity;
    SetRotation(GetMatrix(), m_rotation);
    *(Vector*)GetMatrix()->m[3] = init->m_position;
    m_pOBox = 0;
    m_pConvexHull = 0;
    m_pTrack = 0;
    m_trackLoop = init->m_70[0];
    m_rampSpeed = init->m_trackSpeed;
    m_trackRamping = 0;
    {
        Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
        if (props->m_collisionType == 3)
        {
            sbi::Shape::Header* shape = m_pScript->m_pShape;
            BoundingBox* box = props->m_pBoundingBox;
            box->a = shape->m_min;
            box->b = shape->m_max;
            box->m_radius = Destructible_GetBoundingBoxRadius(box, &Vector_Base::m_zero);
            m_pScript->m_pPhysicalProperties->m_collisionType = 0;
        }
    }
    m_thingFlags |= 0x400;
    {
        float dur = 0.0f;
        u32 flags = m_thingFlags;
        Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
        switch (props->m_collisionType)
        {
        case 0:
        {
            m_shape = 1;
            m_thingFlags = flags | 0x4000;
            m_pOBox = m_pThingManager->m_oBoxes.Get();
            m_pOBox->m_cc = 0;
            CollisionLib::OBox* h = (CollisionLib::OBox*)GetOrientedCollision();
            h->m_min[2] = h->m_min[1] = h->m_min[0] = 99999.9f;
            h->m_max[2] = h->m_max[1] = h->m_max[0] = -99999.9f;
            for (int k = 0; k < 8; k++)
            {
                Vector c;
                c = h->m_corners[k];
                if (c.x < h->m_min[0])
                    h->m_min[0] = c.x;
                if (c.y < h->m_min[1])
                    h->m_min[1] = c.y;
                if (c.z < h->m_min[2])
                    h->m_min[2] = c.z;
                if (c.x > h->m_max[0])
                    h->m_max[0] = c.x;
                if (c.y > h->m_max[1])
                    h->m_max[1] = c.y;
                if (c.z > h->m_max[2])
                    h->m_max[2] = c.z;
            }
            BoundingBox* box = m_pScript->m_pPhysicalProperties->m_pBoundingBox;
            dur = box->m_radius = Destructible_GetBoundingBoxRadius(box, &Vector_Base::m_zero);
            break;
        }
        case 1:
            m_shape = 4;
            m_pConvexHull = m_pThingManager->m_convexHulls.Get((ConvexHull*)m_pScript->m_pPhysicalProperties->m_pShapeData);
            m_pConvexHull->m_3cc = 0;
            dur = 30.0f;
            break;
        case 2:
            m_shape = 2;
            dur = m_pScript->m_pPhysicalProperties->m_radius;
            break;
        case 4:
            m_thingFlags = flags | 0x9000;
            m_shape = 0;
            break;
        case 7:
        {
            m_shape = 6;
            LocalCollision* parts = (LocalCollision*)GetLocalCollision();
            SetRadius(0.0f);
            for (u32 i = 0; i < parts->m_count; i++)
            {
                float d = parts->m_pParts[i].m_centre.Magnitude() + parts->m_pParts[i].m_radius;
                if (GetRadius() < d)
                    dur = d;
            }
            break;
        }
        case 8:
        {
            BoundingBox* box = m_pScript->m_pPhysicalProperties->m_pBoundingBox;
            BoundingBox* outer = (BoundingBox*)m_pScript->m_pPhysicalProperties->m_pShapeData;
            m_shape = 7;
            if (box->m_radius == 0.0f)
            {
                outer->b.x += 1.0f;
                outer->b.y += 1.0f;
                outer->b.z += 1.0f;
                outer->a.x -= 1.0f;
                outer->a.y -= 1.0f;
                outer->a.z -= 1.0f;
                *(AABB*)box = *(AABB*)outer;
                outer->b.x += 19.0f;
                outer->b.y += 19.0f;
                outer->b.z += 19.0f;
                outer->a.x -= 19.0f;
                outer->a.y -= 19.0f;
                outer->a.z -= 19.0f;
                box->m_radius = Destructible_GetBoundingBoxRadius(box, &Vector_Base::m_zero);
            }
            dur = box->m_radius;
            m_thingFlags |= 0x4000;
            m_pOBox = m_pThingManager->m_oBoxes.Get();
            m_pOBox->m_cc = 0;
            CollisionLib::OBox* h = (CollisionLib::OBox*)GetOrientedCollision();
            h->m_min[2] = h->m_min[1] = h->m_min[0] = 99999.9f;
            h->m_max[2] = h->m_max[1] = h->m_max[0] = -99999.9f;
            for (int k = 0; k < 8; k++)
            {
                Vector c;
                c = h->m_corners[k];
                if (c.x < h->m_min[0])
                    h->m_min[0] = c.x;
                if (c.y < h->m_min[1])
                    h->m_min[1] = c.y;
                if (c.z < h->m_min[2])
                    h->m_min[2] = c.z;
                if (c.x > h->m_max[0])
                    h->m_max[0] = c.x;
                if (c.y > h->m_max[1])
                    h->m_max[1] = c.y;
                if (c.z > h->m_max[2])
                    h->m_max[2] = c.z;
            }
            break;
        }
        case 12:
        {
            Script_CollisionExtents* e = ((Script_Physical_Properties* volatile&)m_pScript->m_pPhysicalProperties)
                                             ->m_pCollisionProperties->m_pExtents;
            dur = Max(Max(fabsf(e->x), fabsf(e->y)), fabsf(props->m_pCollisionProperties->m_pExtents->z))
                + props->m_pCollisionProperties->m_radius;
            break;
        }
        default:
            m_thingFlags = (flags & ~0x400) | 0xB000;
            m_shape = 0;
            break;
        }
        m_thingFlags |= 0x2000;
        if (!init->m_collides)
        {
            m_pTrack = 0;
            m_thingFlags = (m_thingFlags & ~0x400) | 0x20010;
        }
        int life = m_pScript->m_pPhysicalProperties->m_lifeTime;
        if (life < 0)
            m_thingFlags |= 0x100000;
        else
            m_lifeTime = life;
        if (m_pScript->m_pPhysicalProperties->m_destructible)
            SetHitPoints(m_pScript->m_pPhysicalProperties->m_hitPoints, 0);
        else
            SetHitPoints(1, 0);
        m_drawDistance = init->m_drawDistance;
        if (init->m_drawDistance == 0.0f)
            m_drawDistance = init->m_pScript->m_drawDistance;
        if (!init->m_pScript->m_animated)
            m_thingFlags |= 8;
        float t = 0.0f;
        switch (m_pScript->m_type)
        {
        case 0:
            m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_slaves, 0xFF);
            t = m_pScript->m_pShape->m_radius;
            break;
        case 1:
        {
            Thing_Motion_InitData sm;
            sm.m_position.Zero();
            sm.m_velocity.Zero();
            sm.m_rotation = Quaternion_Base::m_identity;
            sm.m_pScript = (Script_Motion*)m_pScript->m_pShape;
            sm.m_team = m_team;
            sm.m_pSlaves = &m_pScript->m_slaves;
            sm.m_pOwner = m_pMaster;
            sm.m_48 = 0;
            m_pThingManager->CreateSlave(this, this, &m_slaves, 0x1299609F, &sm, 0, 0xFF);
            t = sm.m_pScript->m_pBounds->m_radius;
            break;
        }
        }
        float r = t > dur ? t : dur;
        SetRadius(r);
    }
    {
        Script_Slave_ARRAY* slaves = &m_pScript->m_slaves;
        for (u32 i = 0; i < slaves->m_count; i++)
        {
            Script_Slave* slave = &slaves->m_pData[i];
            if (slave->m_type == 6 && slave->m_pData[PMR_VIEW_SIZE(0x1A, 0x26)])
                m_thingFlags |= 0x800000;
        }
    }
    SetDamagePoints(0);
    m_pThingManager->AddToDOM(this);
    if (m_pThingManager->m_pThingLights)
        m_pThingManager->m_pThingLights->AddThing(this, -1);
    if ((u8)(m_thingFlags >> 12) & 1)
        m_thingFlags &= ~0x400;
    m_animationIndex = init->m_animationIndex;
    m_positionFrame.m_dirty = 1;
    m_rotationFrame.m_dirty = 1;
    m_basePosition = *(Vector*)GetMatrix()->m[3];
    m_baseRotation = m_rotation;
    m_cachedAnimationIndex = -1;
    if (m_pScript->m_animationCount > m_animationIndex && m_pScript->m_pAnimations[m_animationIndex].m_slaves.m_count)
        m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pAnimations[m_animationIndex].m_slaves, 0x65);
    if (m_pScript->m_teamCount && (u32)m_team < m_pScript->m_teamCount)
        m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pTeams[m_team].m_slaves,
                                  (u8)m_pScript->m_slaves.m_count + 1);
    if (m_pScript->m_stageCount > 0)
    {
        Script_DestructibleStage* s = m_pScript->m_pStages;
        if ((s->m_mode == 0 && s->m_threshold == 100.0f) || (s->m_mode == 1 && (float)GetHitPoints() <= s->m_threshold))
        {
            m_stage = 1;
            if (m_pScript->m_pStages->m_slaves.m_count > 0)
            {
                m_pThingManager->m_pSlaveOwner = m_pPlayer;
                m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pStages[m_stage - 1].m_slaves, 0x9F);
                m_pThingManager->m_pSlaveOwner = 0;
            }
        }
    }
    ok = true;
    }
    else
        m_pScript = 0;
    Singleton<sbi::DistributedInterval>::pSingleton->CreateObjectRandom((u32*)&m_124, 2, 300);
    return ok;
}

// FUNCTION: PMR 0x004843E0 // PSP: Thing_Destructible::Release_Internal()
void Thing_Destructible::Release_Internal()
{
    Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_124);
    if (m_pScript)
    {
        WGX_TileBase* tile = 0;
        Player_Base* player = m_pPlayer;
        Thing_Destructible* t = 0;
        if (m_pScript->m_count > 0)
            m_pScript->m_count--;
        if (!ThingFlag(this, 2) && m_pScript->m_pDestroyed && m_pThingManager->m_pTriggers &&
            !m_pThingManager->m_pTriggers->m_missionOver)
        {
            Thing_Destructible_InitData init;
            init.m_pScript = m_pScript->m_pDestroyed;
            init.m_5c = 0;
            init.m_collides = 0;
            init.m_position = *(Vector*)GetMatrix()->m[3];
            init.m_rotation = m_rotation;
            init.m_velocity.Zero();
            init.m_angularVelocity.Zero();
            init.m_pTrack = 0;
            init.m_animationIndex = 0;
            init.m_drawDistance = m_pScript->m_drawDistance;
            init.m_4 = 0;
            init.m_team = m_team;
            Thing_Base* from = m_pParent;
            t = (Thing_Destructible*)m_pThingManager->CreateThing(from, 0x129A4A7E, &init);
            if (m_pThingManager->m_pTiles)
            {
                u32 id = m_d0;
                tile = m_pThingManager->m_pTiles->GetTileByID(13, id);
            }
        }
        m_pThingManager->m_oBoxes.Free(m_pOBox);
        m_pOBox = 0;
        m_pThingManager->m_convexHulls.Release(m_pConvexHull);
        m_pConvexHull = 0;
        if (m_pThingManager->m_pThingLights)
            m_pThingManager->m_pThingLights->RemoveThing(this);
        if (t && tile)
        {
            u32 id = m_d0;
            m_pThingManager->m_pWorld->World_ThingKilled(this);
            if (tile->m_hasDrawDistance)
                t->m_drawDistance = tile->m_drawDistance;
            t->m_d0 = id;
            tile->m_generation++;
            tile->m_thing = t;
            tile->m_animationIndex = 0;
            m_d0 = -1;
        }
        if (player)
            m_pThingManager->m_pPlayers->RemovePlayer(player);
    }
}

static inline GameSettings_Process* Settings(ThingManager_Process* mgr) { return mgr->m_pGameSettings; }
// FUNCTION: PMR 0x004845E0 // PSP: Thing_Destructible::Move_Internal(char)
void Thing_Destructible::Move_Internal(char paused)
{
    if (paused)
        return;
    if (!(*(u8*)&m_thingFlags & 1))
    {
        if (!((u8)(m_thingFlags >> 20) & 1))
        {
            if (m_lifeTime < 0)
            {
                Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
                if (props && props->m_debrisCount)
                {
                    u32 debris = props->m_pDebris[RandomAdd_s32(0, props->m_debrisCount)];
                    if (debris)
                    {
                        Destructible_DebrisInitData init;
                        init.m_pScript = debris;
                        init.m_position = *(Vector*)GetMatrix()->m[3];
                        init.m_rotation = m_rotation;
                        init.m_velocity = *GetVelocity();
                        init.m_54 = 0;
                        init.m_58 = 0.0f;
                        init.m_5c = 0.0f;
                        init.m_angularVelocity.Zero();
                        init.m_noGravity = (m_thingFlags >> 27) & 1;
                        init.m_team = m_team;
                        init.m_4 = 0;
                        m_pThingManager->CreateThing(this, 0x129960A0, &init);
                    }
                }
                Release();
            }
            m_lifeTime -= g_iDeltaTimeMS;
        }
        if (Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(m_124))
        {
            Thing_RadarBlip* meter = (Thing_RadarBlip*)m_slaves.GetByType(0x129A4AB6);
            if (m_pScript->m_pPhysicalProperties->m_hitPoints)
            {
                if (meter)
                    meter->SetHealthRatio((float)GetHitPoints() / m_pScript->m_pPhysicalProperties->m_hitPoints);
            }
            else if (meter)
                meter->SetHealthRatio(1.0f);
        }
        if (!((u8)(m_thingFlags >> 3) & 1) && m_pScript->m_animationCount > m_animationIndex)
        {
            float dt = g_fDeltaTimeMS;
            if (m_pScript->m_pAnimations[m_animationIndex].m_rotation.m_count)
            {
                Vector pos;
                pos = *(Vector*)GetMatrix()->m[3];
                ExtractScaleKey(&m_pScript->m_pAnimations[m_animationIndex].m_rotation, &m_rotationFrame, dt);
                Vector e;
                e.x = m_rotationFrame.x * 0.017453292f;
                e.y = m_rotationFrame.y * 0.017453292f;
                e.z = m_rotationFrame.z * 0.017453292f;
                Quaternion q;
                q = e;
                m_rotation.Multiply(m_baseRotation, q);
                SetRotation(GetMatrix(), m_rotation);
                *(Vector*)GetMatrix()->m[3] = pos;
                m_thingFlags |= 0x4000;
            }
            if (m_pScript->m_pAnimations[m_animationIndex].m_position.m_count)
            {
                if (m_pScript->m_pAnimations[m_animationIndex].m_relative)
                {
                    Matrix m;
                    m = *GetMatrix();
                    ExtractScaleKey(&m_pScript->m_pAnimations[m_animationIndex].m_position, &m_positionFrame, dt);
                    SetRotation(GetMatrix(), m_baseRotation);
                    ((Vector_Base*)GetMatrix()->m[3])->Zero();
                    Vector p;
                    p.Transform(m_positionFrame.Value(), *GetMatrix());
                    *GetMatrix() = m;
                    GetMatrix()->m[3][0] = p.x + m_basePosition.x;
                    GetMatrix()->m[3][1] = p.y + m_basePosition.y;
                    GetMatrix()->m[3][2] = p.z + m_basePosition.z;
                }
                else
                {
                    ExtractScaleKey(&m_pScript->m_pAnimations[m_animationIndex].m_position, &m_positionFrame, dt);
                    Vector pos;
                    pos = *(Vector*)GetMatrix()->m[3];
                    ((Vector_Base*)GetMatrix()->m[3])->Zero();
                    Vector v;
                    if (m_positionFrame.m_time < m_pScript->m_pAnimations[m_animationIndex].m_position.m_pData[m_positionFrame.m_key].m_time)
                    {
                        v.x = dt * m_positionFrame.m_rateX;
                        v.y = dt * m_positionFrame.m_rateY;
                        v.z = dt * m_positionFrame.m_rateZ;
                    }
                    else
                        v.Zero();
                    Vector d;
                    d.Transform(v, *GetMatrix());
                    *(Vector*)GetMatrix()->m[3] = pos;
                    GetMatrix()->m[3][0] += d.x;
                    GetMatrix()->m[3][1] += d.y;
                    GetMatrix()->m[3][2] += d.z;
                    GetVelocity()->x = d.x;
                    GetVelocity()->y = d.y;
                    GetVelocity()->z = d.z;
                }
                if (m_cachedAnimationIndex != -1 && m_positionFrame.m_ended)
                {
                    SetAnimationIndex(m_cachedAnimationIndex);
                    m_cachedAnimationIndex = -1;
                }
                m_thingFlags |= 0x4000;
                DOM_RotationalMove();
                m_thingFlags &= ~0x10;
            }
        }
    }
    if (m_drawDistance != 0.0f)
    {
        Gfx::GFX_Base* gfx = Singleton<Gfx::GFX_Base>::pSingleton;
        float d = gfx->FindMinCameraDistSquared(*(Vector*)GetMatrix()->m[3]);
        if (m_pThingManager->m_pViewManager && m_pThingManager->m_pViewManager->m_cameraMode > 1)
            d *= 4.0f;
        if (Settings(m_pThingManager)->GetCodeVariable(0x68, 0, 0, 0, 0) && d > m_drawDistance * m_drawDistance)
        {
            if (m_culled == 0)
            {
                m_culled = 2;
                if (CanSlavesBeRemovedForPerformanceOptimization())
                {
                    m_culled = 1;
                    m_slaves.ReleaseSlavesBySlaveType(0xFF);
                    m_slaves.ReleaseSlavesBySlaveType(0x65);
                    m_slaves.ReleaseSlavesBySlaveType((u8)(m_pScript->m_slaves.m_count + 1));
                    return;
                }
            }
        }
        else
        {
            if (m_culled == 1)
            {
                if (!m_pScript->m_type)
                    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_slaves, 0xFF);
                if (m_pScript->m_animationCount > m_animationIndex && m_pScript->m_pAnimations[m_animationIndex].m_slaves.m_count)
                    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pAnimations[m_animationIndex].m_slaves, 0x65);
                if (m_pScript->m_teamCount && (u32)m_team < m_pScript->m_teamCount)
                    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_pScript->m_pTeams[m_team].m_slaves,
                                              m_pScript->m_slaves.m_count + 1);
            }
            m_culled = 0;
        }
    }
}

static inline Gfx::GFX_Base* GfxBase() { return Singleton<Gfx::GFX_Base>::pSingleton; }

// FUNCTION: PMR 0x00484C60 // PSP: Thing_Destructible::Draw_Internal()
char Thing_Destructible::Draw_Internal()
{
    if (m_culled)
        return false;
    Matrix* m = GetMatrix();
    m->FromQuaternion_(m_rotation, 1.0f);
    if (!m_pScript->m_type)
    {
        sbi::Shape::Header* shape = m_pScript->m_pShape;
        if (m_pThingManager->m_pThingLights)
            m_pThingManager->m_pThingLights->LightThing(this);
        if (shape)
        {
            if (ThingFlag(this, 2))
                GfxBase()->DrawShape(*shape, *GetMatrix(), Set<Gfx::ViewIndex>(0xFFFFFFFF));
            else
                GfxBase()->DrawShape_MatrixNotCached(*shape, *GetMatrix(), Set<Gfx::ViewIndex>(0xFFFFFFFF), 0);
        }
    }
    m_pThingManager->SharedSlaveHolder_DrawSharedSlaves(this, &m_pScript->m_slaves);
    DrawStatelessSlaves(&m_pScript->m_slaves);
    return true;
}

// FUNCTION: PMR 0x00484D30 // PSP: Thing_Destructible::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_Destructible::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float impulse, int damage)
{
    int dmg = damage;
    if (damage >= 0)
        dmg = damage - m_pScript->m_pPhysicalProperties->m_armour;
    Thing_Base* other = info->m_a.GetThing() == this ? info->m_b.GetThing() : info->m_a.GetThing();
    if (IsReleased())
        return;
    if (m_pScript->m_pPhysicalProperties->m_destructible && (damage < 0 || dmg > 0) && !ThingFlag(this, 22))
    {
        int hp = GetHitPoints() - dmg;
        if (hp < 0)
            hp = 0;
        else if (hp > GetMaxHitPoints())
            hp = GetMaxHitPoints();
        SetHitPoints(hp, other);
    }
    if (GetMaxHitPoints() != 0 && GetHitPoints() > 0)
        return;

    float k = impulse / m_pScript->m_pPhysicalProperties->m_mass;
    GetVelocity()->x += k * info->m_normal.x;
    GetVelocity()->y += k * info->m_normal.y;
    GetVelocity()->z += k * info->m_normal.z;

    Vector invI(0.0f, 0.0f, 0.0f, 0.0f);
    Vector arm;
    arm.Sub(info->m_point, *(Vector*)GetMatrix()->m[3]);
    Vector imp;
    imp.x = impulse * info->m_normal.x;
    imp.y = impulse * info->m_normal.y;
    imp.z = impulse * info->m_normal.z;
    Vector torque;
    torque.Cross(arm, imp);

    Script_Physical_Properties* props = m_pScript->m_pPhysicalProperties;
    switch (props->m_collisionType)
    {
    case 0:
    case 8:
    {
        BoundingBox box;
        box = *props->m_pBoundingBox;
        Script_Destructible* s = m_pScript;
        invI.x = 1.0f / ((box.b.y * box.b.y + box.b.z * box.b.z) * s->m_pPhysicalProperties->m_inertia[0] * s->m_pPhysicalProperties->m_mass);
        invI.y = 1.0f / ((box.b.x * box.b.x + box.b.z * box.b.z) * s->m_pPhysicalProperties->m_inertia[1] * s->m_pPhysicalProperties->m_mass);
        invI.z = 1.0f / ((box.b.x * box.b.x + box.b.y * box.b.y) * s->m_pPhysicalProperties->m_inertia[2] * s->m_pPhysicalProperties->m_mass);
        break;
    }
    case 2:
        invI.x = 1.0f / ((2.0f * (GetRadius() * GetRadius())) * m_pScript->m_pPhysicalProperties->m_inertia[0] * m_pScript->m_pPhysicalProperties->m_mass);
        invI.y = 1.0f / ((2.0f * (GetRadius() * GetRadius())) * m_pScript->m_pPhysicalProperties->m_inertia[1] * m_pScript->m_pPhysicalProperties->m_mass);
        invI.z = 1.0f / ((2.0f * (GetRadius() * GetRadius())) * m_pScript->m_pPhysicalProperties->m_inertia[2] * m_pScript->m_pPhysicalProperties->m_mass);
        break;
    case 7:
    {
        BoundingBox* src = m_pScript->m_pPhysicalProperties->m_pBoundingBox;
        float i = GetRadius() * GetRadius() * m_pScript->m_pPhysicalProperties->m_mass * 2.0f;
        BoundingBox box;
        box = *src;
        Script_Destructible* s = m_pScript;
        invI.x = 1.0f / (i * s->m_pPhysicalProperties->m_inertia[0]);
        invI.y = 1.0f / (i * s->m_pPhysicalProperties->m_inertia[1]);
        invI.z = 1.0f / (i * s->m_pPhysicalProperties->m_inertia[2]);
        break;
    }
    }

    Vector local;
    local.InvTransformOrientation(torque, *GetMatrix());
    Vector dw;
    dw.x = local.x * invI.x;
    dw.y = local.y * invI.y;
    dw.z = local.z * invI.z;
    Vector w;
    w.TransformOrientation(dw, *GetMatrix());
    ProcessEndEvent(m_pScript->m_pPhysicalProperties, info, &w);
    Thing_Base* o = CollisionInfo_GetOther(info);
    if (o)
    {
        Player_Base* player = o->m_pPlayer;
        if (player && player->GetPlayerHuman())
            m_hitByHuman = 1;
    }
    Release();
}

// FUNCTION: PMR 0x00485150 sym=??4BoundingBox@@QAEAAU0@ABU0@@Z

#if !defined(_MSC_VER)
CollisionLib::OBox& CollisionLib::OBox::operator=(const OBox& o) { __builtin_memcpy((void*)this, &o, sizeof(*this)); return *this; }
static_assert(sizeof(CollisionLib::OBox) == PMR_VIEW_SIZE(0xF0, 0x100), "OBox (pmr/KartLayout.h)");
#endif
