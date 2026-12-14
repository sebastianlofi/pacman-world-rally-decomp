#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/Thing_Base.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/math_util.h"
#include "pmr/ViewManager_Process.h"
#include "pmr/NetworkProcessView.h"   // PMR_NETPROC_CONNECTION (GetClientIndex)
#include <string.h>

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)

class DynamicObjectManager_Process
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c)
    virtual void MoveEntry(int id, Vector* pos);
    virtual void V13();
    virtual void RemoveEntry(int id);
};
class NetClientInfo { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual int GetClientIndex(); };
struct NetClient { u8 pad0[PMR_NETPROC_CONNECTION]; NetClientInfo* m_info; };
struct NetClientPtr
{
    NetClient* m_ptr;
    NetClient* operator->() const { return m_ptr; }
    operator bool() const { return m_ptr != 0; }
};
struct NetClientHolder { NetClientPtr m_client; NetClientPtr GetClient() { return m_client; } };
struct GameProcessHead { void* pad0[0x74 / 4]; };
class GameProcess : public GameProcessHead, public NetClientHolder {};
class ThingTargetData;
class Script_TargetSelection { public: u8 pad0[PMR_VIEW_SIZE(0x22, 0x2A)]; u8 m_mode; u8 m_percent; };
class World_Process;
class Script_Physical_Properties
{
public:
    u8 pad0[0xC];
    u8 m_collisionType;
    u8 padd[3];
    void* m_10;
    void* m_14;
    float m_radius;
    void* m_1c;
    float m_mass;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(Script_Physical_Properties, m_mass) == 0x30, "the translated Script_Physical_Properties natively");
#endif
namespace CollisionLib { class OBox; }
class Collisions_Process
{
public:
    bool RayHitsTerrain_Aux3(const Vector* pos, const Vector* vel, float* t, CollisionLib::CollisionInfo* info);
    bool SphereHitsTerrain(const Vector* pos, const Vector* vel, float radius, float* t, CollisionLib::CollisionInfo* info);
    bool OBoxHitsTerrain(CollisionLib::OBox* box, const Vector* vel, float* t, CollisionLib::CollisionInfo* info);
};
class WGX_TileVolume { public: u8 pad0[PMR_VOLUME_PARAMS]; void* m_data; };
class Volumes_Process
{
public:
    WGX_TileVolume* IsPointWithinForceBox(Vector* pos);
    WGX_TileVolume* IsPointWithinTeleporter(Vector* pos);
};
struct WorldData;
class World_Process
{
public:
    struct WorldGameHeader* World_GetWorldData();
    void World_ThingKilled(Thing_Base* thing);
    u8 pad0[PMR_WORLD_DATA];
    WorldData* m_pWorldData;
};
struct TargetAttachment { u8 m_onBone; u8 pad1[3]; int m_bone; u8 pad8[8]; Vector m_offset; };
class Script_TargetInfo { public: u8 m_valid; u8 pad1[3]; TargetAttachment* m_pAttachment; };

namespace CollisionLib {
class CollisionInfo
{
public:
    u32 m_fromId;
    Thing_Base* m_pFrom;
    u8 pad8[PMR_VIEW_SIZE(0xC, 0x10)];
    u32 m_toId;
    Thing_Base* m_pTo;
};
}
static inline bool TestFlag(const Thing_Base* t, int bit) { return (t->m_thingFlags >> bit) & 1; }

// The transform in use: the slave matrix of a slave, else the thing's own (shift-and-test of bit 2).
static inline Matrix* Xform(Thing_Base* t)
{
    return TestFlag(t, 2) ? &t->m_slaveMatrix : t->GetMatrix();
}

class PerchData { public: u8 m_data[0x10]; };
struct TargetCondition { u32 m_kind; u8 m_op; u8 m_skip; u8 pad6[2]; float m_value; };
struct TargetConditions { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; u32 m_count; TargetCondition* m_items; };
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(TargetConditions, m_count) == 0x10 && __builtin_offsetof(TargetConditions, m_items) == 0x18, "TargetConditions natively");
#endif
class Script_TargetType { public: u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; TargetConditions* m_pConditions; u8 pad8[0x20 - 8]; u8 m_perchMode; u8 m_perchIndex; };
// A target being tracked: the script entry, the target thing, its perch (or the thing's position row).
class ThingTarget
{
public:
    u8 m_active;
    u8 pad1[3];
    Script_TargetType* m_pType;
    Thing_Base* m_pThing;
    PerchData* m_pPerch;
    u8 pad10[0x10];
    PerchData m_perch;
    Matrix* m_pMatrix;
    u16 m_34;
    u8 m_36;
    u8 m_37;
};
class ThingInterfaceInfo
{
public:
    Thing_Base* m_pThing;
    u32 m_4;
    void* m_8;
    u32 m_c[2];
    u32 m_healthPercent;
    u32 m_speed;
    u32 m_1c[5];
    void* m_30;
};
#if !defined(_MSC_VER)
static_assert(sizeof(ThingInterfaceInfo) == 0x48 && __builtin_offsetof(ThingInterfaceInfo, m_speed) == 0x24, "ThingInterfaceInfo natively");
#endif

class Network_Process;
struct EngineProcesses_Head { void* pad0[0x74 / 4]; };
struct EngineProcesses_Network { Network_Process* m_pNetwork; };
struct EngineProcesses_Things { ThingManager_Process* m_pThingManager; };
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Network, public EngineProcesses_Things {};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(EngineProcesses, m_pNetwork) == 2 * 0x74 && __builtin_offsetof(EngineProcesses, m_pThingManager) == 2 * 0x78, "the process slots (pointer-sized)");
#endif
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Thing_Base, m_pThingTypeData) == PMR_THING_TYPEDATA && __builtin_offsetof(Thing_Base, m_d0) == PMR_THING_D0 && __builtin_offsetof(Thing_Base, m_pThingManager) == PMR_THING_MANAGER
              && __builtin_offsetof(Thing_Base, m_thingFlags) == PMR_THING_FLAGS && __builtin_offsetof(Thing_Base, m_slaveMatrix) == PMR_THING_SLAVEMATRIX
              && __builtin_offsetof(Thing_Base, m_pPlayer) == PMR_THING_PLAYER && __builtin_offsetof(Thing_Base, m_team) == PMR_THING_TEAM
              && sizeof(Thing_Base) == PMR_THING_END + 8, "pmr/VSlots.h PMR_THING_*");
#endif
class ThingLights_Process { public: void RemoveThing(Thing_Base* thing); };
struct ThingInitData { int m_team; Thing_Base* m_pMaster; };

// The state a slave move saves and restores (matrix, orientation, velocity).
class PosDataCache { public: Matrix m_matrix; Quaternion m_rotation; Vector m_velocity; };
namespace CollisionLib { class ExclusionActor { public: Thing_Base* m_pActor; u8 m_active; }; }
template <class T> class Array { public: u8 pad0[PMR_VIEW_SIZE(8, 0xC)]; u32 m_count; u8 padc[PMR_VIEW_SIZE(4, 8)]; T* m_data; };

class Player_Base
{
public:
    void DetachThingDeath();
    u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)];
    Thing_Base* m_pThing;
};
// The state is saved twice (the PC code repeats the copies).
static inline void SaveSlaveState(Thing_Base* t, PosDataCache* cache)
{
    cache->m_rotation = t->m_rotation;
    cache->m_matrix = *t->GetMatrix();
    cache->m_velocity = *t->GetVelocity();
}

struct CameraPoint { u8 m_data[8]; };
struct CameraPointList { u32 m_count; CameraPoint* m_points; };
struct WorldGameHeader { u8 pad0[PMR_VIEW_SIZE(0xAC, 0xE8)]; CameraPointList m_cameraPoints; CameraPointList m_cameraPoints2; };
class CameraOrientationInfo
{
public:
    u8 pad0[8];
    float m_8;
    float m_c;
    float m_10;
    float m_14;
    u8 pad18[8];
    Matrix m_matrix;
    Vector m_pos;
    u8 pad70[0x84 - 0x70];
    u32 m_84;
    CameraPoint* m_pTarget;
    u32 m_count;
    float m_90;
};

// FUNCTION: PMR 0x00438E90 // PSP: Thing_Base::DOM_RotationalMove()
void Thing_Base::DOM_RotationalMove()
{
    if (m_domId) {
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        if (dom)
            dom->MoveEntry(m_domId, (Vector*)GetMatrix()->m[3]);
    }
}

// FUNCTION: PMR 0x00438EC0 // PSP: Thing_Base::DOM_StaticMove()
void Thing_Base::DOM_StaticMove()
{
    if (m_domId) {
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        if (dom)
            dom->MoveEntry(m_domId, (Vector*)GetMatrix()->m[3]);
    }
}

// FUNCTION: PMR 0x00438EF0 // PSP: Thing_Base::DOM_DynamicMove()
void Thing_Base::DOM_DynamicMove()
{
    if (m_domId) {
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        if (dom)
            dom->MoveEntry(m_domId, (Vector*)GetMatrix()->m[3]);
    }
}

// FUNCTION: PMR 0x00438F20 // PSP: Thing_Base::GetSource()
Thing_Base* Thing_Base::GetSource()
{
    Thing_Base* source = 0;
    if (m_pPlayer)
        source = m_pPlayer->m_pThing;
    return source;
}

// FUNCTION: PMR 0x00438F30 // PSP: Thing_Base::HitsTerrain(float*, CollisionLib::CollisionInfo*)
bool Thing_Base::HitsTerrain(float* t, CollisionLib::CollisionInfo* info)
{
    bool hit = false;
    Collisions_Process* collisions = m_pThingManager->m_pCollisions;
    if (collisions)
    {
        switch (m_shape)
        {
        case 3:
            hit = collisions->RayHitsTerrain_Aux3((Vector*)GetMatrix()->m[3], &m_velocity, t, info);
            break;
        case 2:
            hit = collisions->SphereHitsTerrain((Vector*)GetMatrix()->m[3], &m_velocity, GetRadius(), t, info);
            break;
        case 1:
            collisions->SphereHitsTerrain((Vector*)GetMatrix()->m[3], &m_velocity, GetRadius(), t, info);
            hit = collisions->OBoxHitsTerrain((CollisionLib::OBox*)GetOrientedCollision(), &m_velocity, t, info);
            break;
        case 9:
            switch (GetThingShape(0))
            {
            case 3:
                return collisions->RayHitsTerrain_Aux3((Vector*)GetMatrix()->m[3], GetVelocity(), t, info);
            case 2:
                return collisions->SphereHitsTerrain((Vector*)GetMatrix()->m[3], GetVelocity(), GetRadius(), t, info);
            case 6:
                return false;
            case 1:
                return collisions->OBoxHitsTerrain((CollisionLib::OBox*)GetOrientedCollision(), GetVelocity(), t, info);
            }
            break;
        }
    }
    return hit;
}

// FUNCTION: PMR 0x00439690 // PSP: Thing_Base::InitAllSlavesNow(Script_Slave_ARRAY*, unsigned char)
void Thing_Base::InitAllSlavesNow(Script_Slave_ARRAY* slaves, u8 mode)
{
    m_slaves.InitAllSlavesNow(m_pThingManager, this, this, slaves, mode);
}

// FUNCTION: PMR 0x004396B0 // PSP: Thing_Base::SlaveTransform(const Matrix*)
void Thing_Base::SlaveTransform(const Matrix* m)
{
    const Matrix* bone;
    if (GetNode() < 0 || !m_pMaster || (bone = m_pMaster->GetBoneMatrix(GetNode())) == 0)
        bone = m;
    *GetMatrix() *= *bone;
    m_rotation = *GetMatrix();
}

// FUNCTION: PMR 0x00439710 // PSP: Thing_Base::SlaveTransformQuaternionOnly(const Matrix*)
void Thing_Base::SlaveTransformQuaternionOnly(const Matrix* m)
{
    Vector pos;
    Quaternion old;
    Quaternion q;
    Matrix rot;
    old = m_rotation;
    pos = (Vector&)GetMatrix()->m[3];
    Vector& p = (Vector&)GetMatrix()->m[3];
    p.Transform(pos, *m);
    rot = *m;
    ((Vector*)rot.m[0])->Normalize();
    ((Vector*)rot.m[2])->Normalize();
    ((Vector*)rot.m[1])->Normalize();
    q = rot;
    m_rotation.Multiply(q, old);
}

// FUNCTION: PMR 0x004397B0 // PSP: Thing_Base::GetSurfaceScript()
Script_SurfaceScript* Thing_Base::GetSurfaceScript()
{
    return (Script_SurfaceScript*)&m_pThingManager->m_30;
}

// FUNCTION: PMR 0x004397C0 // PSP: Thing_Base::CollideWithRay(Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Base::CollideWithRay(Vector* from, Vector* dir, float maxDist, CollisionLib::CollisionInfo* info)
{
    return maxDist;
}

// FUNCTION: PMR 0x004397D0 // PSP: Thing_Base::CollideWithSphere(Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Base::CollideWithSphere(Vector* from, float radius, Vector* dir, float maxDist, CollisionLib::CollisionInfo* info)
{
    return maxDist;
}

// FUNCTION: PMR 0x004397E0 // PSP: Thing_Base::GetLocalCollision()
void* Thing_Base::GetLocalCollision()
{
    void* collision = 0;
    Script_Physical_Properties* props = GetScriptPhysicalProperties();
    switch (props->m_collisionType) {
    case 0:
        collision = props->m_10;
        break;
    case 1:
        collision = props->m_14;
        break;
    case 7:
        collision = props->m_10;
        break;
    }
    return collision;
}

// FUNCTION: PMR 0x00439900 // PSP: Thing_Base::GetTargetingPosition(Vector&)
void Thing_Base::GetTargetingPosition(Vector& out)
{
    const Script_TargetInfo* info = GetTargetingScript();
    if (info)
    {
        Vector offset;
        offset.TransformOrientation(info->m_pAttachment->m_offset, *Xform(this));
        TargetAttachment* a = info->m_pAttachment;
        if (a->m_onBone)
            out.Add((Vector&)GetBoneMatrix(a->m_bone)->m[3], offset);
        else
            out.Add((Vector&)Xform(this)->m[3], offset);
    }
    else
        out = (Vector&)Xform(this)->m[3];
}

// FUNCTION: PMR 0x004399F0 // PSP: Thing_Base::GetSlaveArrays(Thing_Base**, unsigned int)
u32 Thing_Base::GetSlaveArrays(Thing_Base** out, u32 max)
{
    u32 n = 0;
    if (max > 0)
    {
        out[0] = m_slaves.m_pLast;
        n = GetSlaveArrays_Internal(out + 1, max - 1) + 1;
    }
    return n;
}

// FUNCTION: PMR 0x00439A20 // PSP: Thing_Base::SetPlayer(Player_Base*)
void Thing_Base::SetPlayer(Player_Base* player)
{
    Thing_Base* lists[16];
    lists[0] = m_slaves.m_pLast;
    m_pPlayer = player;
    u32 n = GetSlaveArrays_Internal(&lists[1], 15) + 1;
    for (u32 i = 0; i < n; i++)
        for (Thing_Base* s = lists[i]; s; s = s->m_pPrev)
            s->SetPlayer(player);
}

// FUNCTION: PMR 0x00439A80 // PSP: Thing_Base::GetOrientedCollision()
void* Thing_Base::GetOrientedCollision()
{
    return 0;
}

// FUNCTION: PMR 0x00439A90 // PSP: Thing_Base::CollisionInfo_GetOther(CollisionLib::CollisionInfo*)
Thing_Base* Thing_Base::CollisionInfo_GetOther(CollisionLib::CollisionInfo* info)
{
    Thing_Base* from = info->m_fromId == 0 ? info->m_pFrom : 0;
    if (from == this) {
        if (info->m_toId == 0)
            return info->m_pTo;
    } else if (info->m_fromId == 0) {
        return info->m_pFrom;
    }
    return 0;
}

// FUNCTION: PMR 0x00439AD0 // PSP: Thing_Base::GetMass()
float Thing_Base::GetMass()
{
    float mass = 1.0f;
    Script_Physical_Properties* props = GetScriptPhysicalProperties();
    if (props)
        mass = props->m_mass;
    return mass;
}

// FUNCTION: PMR 0x00439AF0 // PSP: Thing_Base::GetCameraOrientationInfo(unsigned int, CameraOrientationInfo*)
void Thing_Base::GetCameraOrientationInfo(u32 seed, CameraOrientationInfo* info)
{
    if (m_pThingManager->m_pProcessManager)
    {
        World_Process* world = m_pThingManager->m_pWorld;
        if (world)
        {
            CameraPointList* points = &world->World_GetWorldData()->m_cameraPoints;
            info->m_count = points->m_count;
            if (m_pThingManager->m_pViewManager)
            {
                switch (m_pThingManager->m_pViewManager->m_playerMode)
                {
                case 2:
                    points = &world->World_GetWorldData()->m_cameraPoints2;
                    break;
                }
            }
            u32 n = points->m_count;
            if (n == 0)
            {
                info->m_84 = 0;
                info->m_pTarget = 0;
                info->m_matrix = *GetMatrix();
            }
            else
            {
                info->m_pTarget = &points->m_points[seed % n];
                info->m_90 = 1.0f;
                info->m_matrix.m[1][0] = 0.0f;
                info->m_matrix.m[1][1] = 1.0f;
                info->m_matrix.m[1][2] = 0.0f;
            }
            info->m_14 = 90.0f;
            info->m_pos = (Vector&)GetMatrix()->m[3];
            info->m_8 = 5.0f;
            info->m_c = 5.0f;
            info->m_10 = 90.0f;
            info->m_matrix = *GetMatrix();
        }
    }
}

// FUNCTION: PMR 0x00439BF0 // PSP: Thing_Base::CollideWithTeleporters()
void* Thing_Base::CollideWithTeleporters()
{
    void* teleporter = 0;
    ThingManager_Process* mgr = m_pThingManager;
    if (mgr->m_pWorld->m_pWorldData != 0) {
        Volumes_Process* volumes = mgr->m_pVolumes;
        WGX_TileVolume* v = volumes->IsPointWithinTeleporter((Vector*)GetMatrix()->m[3]);
        if (v)
            teleporter = v->m_data;
    }
    return teleporter;
}

// FUNCTION: PMR 0x00439F70 // PSP: Thing_Base::ChangeTeam(unsigned char)
void Thing_Base::ChangeTeam(u8 team)
{
    m_team = team;
    for (Thing_Base* s = m_slaves.m_pLast; s; s = s->m_pPrev)
        s->ChangeTeam(team);
}

// FUNCTION: PMR 0x0043A260 // PSP: Thing_Base::ValidateTarget(Script_TargetType*, ThingTargetData*, Script_TargetSelection*, ThingTarget*, float*, float*)
bool Thing_Base::ValidateTarget(Script_TargetType* type, ThingTargetData* data, Script_TargetSelection* selection,
                                ThingTarget* target, float* distance, float* angle)
{
    bool valid = false;
    bool pass = true;
    TargetConditions* c = type->m_pConditions;
    if (c && c->m_count > 0)
    {
        for (u32 i = 0; i < c->m_count; i++)
        {
            if (!pass)
                goto done;
            float v = 0.0f;
            switch (c->m_items[i].m_kind)
            {
            case 0:
                if (!c->m_items[i].m_skip)
                    v = (float)GetHitPoints();
                break;
            case 1:
                if (!c->m_items[i].m_skip)
                    v = (float)(GetHitPoints() * 100 / GetMaxHitPoints());
                break;
            }
            switch (c->m_items[i].m_op)
            {
            case 0: pass = v > c->m_items[i].m_value; break;
            case 1: pass = v < c->m_items[i].m_value; break;
            case 2: pass = v == c->m_items[i].m_value; break;
            case 3: pass = v >= c->m_items[i].m_value; break;
            case 4: pass = v <= c->m_items[i].m_value; break;
            case 5: pass = v != c->m_items[i].m_value; break;
            }
        }
        if (!pass)
            goto done;
    }
    {
        Thing_Base* saved = m_pThingManager->m_pDrawThing;
        Vector pos;
        GetTargetingPosition(pos);
        m_pThingManager->m_pDrawThing = this;
        if (m_pThingManager->VerifyTargetRangeAndAngle(data, &pos, GetMatrix(), selection, distance, angle))
            valid = m_pThingManager->VerifyTargetSelection(data, target, selection->m_mode, selection->m_percent,
                                                           (Vector*)GetMatrix()->m[3], this, *distance, *angle);
        m_pThingManager->m_pDrawThing = saved;
    }
done:
    return valid;
}

// FUNCTION: PMR 0x0043A480 // PSP: Thing_Base::GetInterfaceInfo(ThingInterfaceInfo*)
void Thing_Base::GetInterfaceInfo(ThingInterfaceInfo* info)
{
    if (info)
    {
        memset(info, 0, sizeof(*info));
        info->m_pThing = this;
        if (GetMaxHitPoints())
            info->m_healthPercent = (int)((float)GetHitPoints() / (float)GetMaxHitPoints() * 100.0f);
        else
            info->m_healthPercent = GetHitPoints();
        info->m_speed = (int)(GetVelocity()->Magnitude() * 0.681818f);
        GetInterfaceInfo_Internal(info);
    }
}

// FUNCTION: PMR 0x0043A550 // PSP: Thing_Base::Process_ThingPickup(Thing_Base*)
char Thing_Base::Process_ThingPickup(Thing_Base* thing)
{
    return 0;
}

// FUNCTION: PMR 0x0043A560 // PSP: Thing_Base::UpdateTarget(ThingTarget*)
void Thing_Base::UpdateTarget(ThingTarget* target)
{
    if (target->m_active) {
        Script_TargetType* type = target->m_pType;
        target->m_pMatrix = 0;
        target->m_36 = 0;
        target->m_37 = 0;
        if (type) {
            Thing_Base* thing = target->m_pThing;
            if (thing && type->m_perchMode) {
                short index = -1;
                if (type->m_perchMode == 2)
                    index = type->m_perchIndex;
                target->m_pMatrix = thing->GetMatrix();
                if (thing->GetPerchPosition(this, &target->m_perch, index))
                    target->m_pPerch = &target->m_perch;
                else {
                    target->m_pPerch = (PerchData*)thing->GetMatrix()->m[3];
                    target->m_34 = 0;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x0043A5F0 // PSP: Thing_Base::PreMove(char)
void Thing_Base::PreMove(char first)
{
    PreMove_Internal(first);
}

// FUNCTION: PMR 0x0043A600 // PSP: Thing_Base::Move(char)
void Thing_Base::Move(char first)
{
    if (!TestFlag(this, 1))
        Move_Internal(first);
}

// FUNCTION: PMR 0x0043A620 // PSP: Thing_Base::SlaveMove_PreMove(char, Matrix*, Vector*, PosDataCache*)
void Thing_Base::SlaveMove_PreMove(char first, Matrix* m, Vector* v, PosDataCache* cache)
{
    SlaveMove_PreMove_Internal(first, m, v, cache);
}

// FUNCTION: PMR 0x0043A630 // PSP: Thing_Base::SlaveMove(Matrix*, Vector*, PosDataCache*)
void Thing_Base::SlaveMove(Matrix* m, Vector* v, PosDataCache* cache)
{
    SlaveMove_Internal(m, v, cache);
}

// FUNCTION: PMR 0x0043A640 // PSP: Thing_Base::Draw()
char Thing_Base::Draw()
{
    return Draw_Internal();
}

// FUNCTION: PMR 0x0043A650 // PSP: Thing_Base::DrawSlaves()
void Thing_Base::DrawSlaves()
{
    DrawSlaves_Internal();
}

// FUNCTION: PMR 0x0043A660 // PSP: Thing_Base::IsRelatedToActor(Thing_Base*)
char Thing_Base::IsRelatedToActor(Thing_Base* actor)
{
    char related = 0;
    for (Thing_Base* a = actor; a && !related; a = a->m_pParent)
    {
        for (Thing_Base* t = this; t && !related; t = t->m_pParent)
        {
            if (a == t)
                related = 1;
        }
    }
    return related;
}

// FUNCTION: PMR 0x0043A6B0 // PSP: Thing_Base::GetDOMMask()
u32 Thing_Base::GetDOMMask()
{
    return m_pThingTypeData->m_domMask;
}

// FUNCTION: PMR 0x0043A6C0 // PSP: Thing_Base::ActorsBeingReleased()
void Thing_Base::ActorsBeingReleased()
{
    if (m_pParent && (m_pParent->IsReleased() || TestFlag(m_pParent, 1)))
        m_pParent = 0;
}

// FUNCTION: PMR 0x0043A6F0 // PSP: Thing_Base::SetParent(Thing_Base*)
void Thing_Base::SetParent(Thing_Base* parent)
{
    m_pParent = parent;
    if (parent)
        m_thingFlags |= 0x40;
    else
        m_thingFlags &= ~0x40;
}

// FUNCTION: PMR 0x0043A710 // PSP: Thing_Base::SlaveChangeMode_RadarBlip(unsigned char, Script_Radar_Blip*)
void Thing_Base::SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip)
{
    for (Thing_Base* s = m_slaves.m_pLast; s; s = s->m_pPrev)
        s->SlaveChangeMode_RadarBlip(mode, blip);
}

// FUNCTION: PMR 0x0043A740 // PSP: Thing_Base::CanSlavesBeRemovedForPerformanceOptimization()
char Thing_Base::CanSlavesBeRemovedForPerformanceOptimization()
{
    char ok = 1;
    for (Thing_Base* s = m_slaves.m_pLast; s && ok; s = s->m_pPrev)
        ok = s->CanSlavesBeRemovedForPerformanceOptimization();
    return ok;
}

// FUNCTION: PMR 0x0043A770 // PSP: Thing_Base::GetDOMPosRadius(Vector&, float&)
bool Thing_Base::GetDOMPosRadius(Vector& pos, float& radius)
{
    if (!m_domId)
        return false;
    pos = (Vector&)GetMatrix()->m[3];
    radius = GetRadius();
    return true;
}

// FUNCTION: PMR 0x0043A7B0 // PSP: Thing_Base::VerifyTeamMode(const Thing_Base*, Thing_Base::TeamMode, unsigned int) const
bool Thing_Base::VerifyTeamMode(const Thing_Base* other, TeamMode mode, u32 team) const
{
    bool ok = other == 0;
    if (other)
    {
        switch (mode)
        {
        case 0:
            ok = true;
            break;
        case 1:
            ok = other->m_team == m_team;
            break;
        case 2:
            ok = other->m_team != m_team;
            break;
        case 3:
            ok = m_team == team;
            break;
        }
    }
    return ok;
}

// FUNCTION: PMR 0x0043A810 // PSP: Thing_Base::Init(Thing_Base*, void*)
char Thing_Base::Init(Thing_Base* parent, void* data)
{
    ThingInitData* init = (ThingInitData*)data;
    SetDamagePoints(0);
    GetVelocity()->x = 0.0f;
    GetVelocity()->y = 0.0f;
    GetVelocity()->z = 0.0f;
    SetRadius(0);
    m_rotation.w = 1.0f;
    m_rotation.x = 0.0f;
    m_rotation.y = 0.0f;
    m_rotation.z = 0.0f;
    GetMatrix()->Identity();
    m_44 = 0;
    m_thingFlags = 0;
    m_shape = 0;
    m_slaves.Init();
    m_slaves.m_pThingManager = m_pThingManager;
    SetPlayer(0);
    SetNode(-1);
    m_domId = 0;
    m_slaveType = 0;
    m_cc = -1;
    m_d0 = -1;
    SetParent(parent);
    if (init)
        m_team = init->m_team;
    else
        m_team = 0;
    if (init && init->m_pMaster)
        m_pMaster = init->m_pMaster;
    else
        m_pMaster = this;
    return Init_Internal(data);
}

// FUNCTION: PMR 0x0043B4D0 // PSP: Thing_Base::SlaveDraw(Matrix*)
void Thing_Base::SlaveDraw(Matrix* m)
{
    if ((m_thingFlags & 9) == 0)
    {
        struct { Quaternion m_rotation; Matrix m_matrix; } saved;
        saved.m_rotation = m_rotation;
        saved.m_matrix = *GetMatrix();
        SlaveTransform(m);
        Draw();
        DrawSlaves();
        m_slaveMatrix = *GetMatrix();
        m_rotation = saved.m_rotation;
        *GetMatrix() = saved.m_matrix;
    }
}

// FUNCTION: PMR 0x0043B560 // PSP: Thing_Base::MoveSlaves()
void Thing_Base::MoveSlaves()
{
    Thing_Base* s = m_slaves.m_pLast;
    while (s && !(m_thingFlags & 3))
    {
        Thing_Base* prev = s->m_pPrev;
        if (!(s->m_thingFlags & 3))
        {
            Matrix* m = GetMatrix();
            Matrix* target = m;
            if (s->GetNode() >= 0)
            {
                Matrix* bone = GetBoneMatrix(s->GetNode());
                target = bone ? bone : m;
            }
            PosDataCache cache;
            s->SlaveMove(target, GetVelocity(), &cache);
        }
        s = prev;
    }
    m_slaves.RemoveReleasedThings();
}

// FUNCTION: PMR 0x0043B5F0 // PSP: Thing_Base::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Base::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* cache)
{
    if (!TestFlag(this, 18))
    {
        SaveSlaveState(this, cache);
        SaveSlaveState(this, cache);
        SlaveTransform(m);
        *GetVelocity() = *v;
        Move_Internal(m_pThingManager->m_paused);
        MoveSlaves();
        m_slaveMatrix = *GetMatrix();
        m_rotation = cache->m_rotation;
        *GetMatrix() = cache->m_matrix;
        *GetVelocity() = cache->m_velocity;
    }
    else
        Move_Internal(m_pThingManager->m_paused);
}

// FUNCTION: PMR 0x0043B700 // PSP: Thing_Base::SlaveMove_PreMove_Internal(char, Matrix*, Vector*, PosDataCache*)
void Thing_Base::SlaveMove_PreMove_Internal(char first, Matrix* m, Vector* v, PosDataCache* cache)
{
    if (!TestFlag(this, 18))
    {
        PreMove_Internal(first);
        cache->m_rotation = m_rotation;
        cache->m_matrix = *GetMatrix();
        cache->m_velocity = *GetVelocity();
        SlaveTransform(m);
        *GetVelocity() = *v;
        Move_Internal(first);
        MoveSlaves();
        m_rotation = cache->m_rotation;
        *GetMatrix() = cache->m_matrix;
        *GetVelocity() = cache->m_velocity;
    }
    else
    {
        PreMove_Internal(first);
        Move_Internal(first);
    }
}

// FUNCTION: PMR 0x0043B7E0 // PSP: Thing_Base::SlaveMove_TransformQuaternionOnly(Matrix*, Vector*, PosDataCache*)
void Thing_Base::SlaveMove_TransformQuaternionOnly(Matrix* m, Vector* v, PosDataCache* cache)
{
    if (!TestFlag(this, 18))
    {
        cache->m_rotation = m_rotation;
        cache->m_matrix = *GetMatrix();
        cache->m_velocity = *GetVelocity();
        SlaveTransformQuaternionOnly(m);
        *GetVelocity() = *v;
        Move_Internal(m_pThingManager->m_paused);
        MoveSlaves();
        m_slaveMatrix = *GetMatrix();
        m_rotation = cache->m_rotation;
        *GetMatrix() = cache->m_matrix;
        *GetVelocity() = cache->m_velocity;
    }
    else
        Move_Internal(m_pThingManager->m_paused);
}

// FUNCTION: PMR 0x0043BE90 // PSP: Thing_Base::AngleToTarget(Matrix*, Vector*)
float Thing_Base::AngleToTarget(Matrix* m, Vector* target)
{
    Vector d;
    d.Sub(*target, (Vector&)m->m[3]);
    Vector v;
    v = d;
    d.Flatten(v, (Vector&)m->m[1]);
    d.Normalize();
    float c = DotProduct((Vector&)m->m[2], d);
    if (c > 1.0f)
        c = 1.0f;
    else if (c < -1.0f)
        c = -1.0f;
    float angle = SafeAcos(c);
    Vector n;
    n.Cross((Vector&)m->m[2], d);
    if (n.Distance((const Plane&)m->m[1]) < 0.0f)
        return -angle;
    return angle;
}

// FUNCTION: PMR 0x0043BF70 // PSP: Thing_Base::PitchAngleToTarget(Matrix*, Vector*)
float Thing_Base::PitchAngleToTarget(Matrix* m, Vector* target)
{
    Vector d;
    d.Sub(*target, (Vector&)m->m[3]);
    Vector v;
    v = d;
    d.Flatten(v, (Vector&)m->m[0]);
    d.Normalize();
    float c = DotProduct((Vector&)m->m[2], d);
    if (c > 1.0f)
        c = 1.0f;
    else if (c < -1.0f)
        c = -1.0f;
    float angle = SafeAcos(c);
    Vector n;
    n.Cross((Vector&)m->m[2], d);
    float deg = (n.Distance((const Plane&)m->m[0]) < 0.0f ? -angle : angle) * 57.295776f;
    if (deg > 90.0f)
        return deg - 180.0f;
    if (deg < -90.0f)
        return deg + 180.0f;
    return deg;
}

// FUNCTION: PMR 0x0043C880 // PSP: Thing_Base::ShouldCollide(CollisionLib::CollisionActor_Base*, unsigned int, Array<CollisionLib::ExclusionActor>*)
char Thing_Base::ShouldCollide(CollisionLib::CollisionActor_Base* actor, u32 flags, Array<CollisionLib::ExclusionActor>* ex)
{
    Thing_Base* other = (Thing_Base*)actor;
    if (m_thingFlags & 0x9000)
        return 0;
    if (IsRelatedToActor(other))
        return 0;
    if (ex)
    {
        for (u32 i = 0; i < ex->m_count; i++)
        {
            if (ex->m_data[i].m_active && IsRelatedToActor(ex->m_data[i].m_pActor))
                return 0;
        }
    }
    if (flags & 1)
    {
        if (m_thingFlags & 0x1001)
            return 0;
        if ((m_thingFlags & 0x10810) && other && (other->m_thingFlags & 0x10810))
            return 0;
    }
    return 1;
}

// FUNCTION: PMR 0x0043C920 // PSP: Thing_Base::IsAValidTarget(Thing_Base*, ETargetingType) const
bool Thing_Base::IsAValidTarget(Thing_Base* target, ETargetingType type) const
{
    const Script_TargetInfo* script = GetTargetingScript();
    bool ok = false;
    if (script && !(m_thingFlags & 3) && !type)
        ok = script->m_valid != 0 && VerifyTeamMode(target, (TeamMode)2, 0);
    return ok;
}

// FUNCTION: PMR 0x0043C970 // PSP: Thing_Base::Create(EngineProcesses*, ThingTypeData*)
char Thing_Base::Create(EngineProcesses* processes, ThingTypeData* type)
{
    m_netInstance = 0;
    m_pThingTypeData = type;
    m_pEngineProcesses = processes;
    EngineProcesses_Things* things = processes;
    m_pThingManager = things->m_pThingManager;
    m_pPrev = 0;
    m_pNext = 0;
    m_pMaster = 0;
    m_pPlayer = 0;
    m_124 = -1;
    m_thingFlags = 2;
    m_domId = 0;
    m_slaves.Init();
    if (m_pThingManager != 0)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x0043C9D0 // PSP: Thing_Base::Release()
void Thing_Base::Release()
{
    Release_Internal();
    EngineProcesses_Network* net = m_pEngineProcesses;
    NetInstantiable::Destroy(net->m_pNetwork);
    void* active = m_pThingManager->m_pProcessManager;
    ThingLights_Process* lights = m_pThingManager->m_pThingLights;
    if (lights && m_cc != -1)
        lights->RemoveThing(this);
    if (active && m_pThingManager->m_pWorld)
        m_pThingManager->m_pWorld->World_ThingKilled(this);
    m_thingFlags |= 0x1009;
    if (m_domId)
    {
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        if (dom)
            dom->RemoveEntry(m_domId);
        m_domId = 0;
    }
    m_slaves.EmancipateSlavesByType(GetMatrix(), 0xEF, 1);
    m_slaves.ReleaseAll();
    m_slaves.RemoveReleasedThings();
    if (m_pPlayer && m_pPlayer->m_pThing == this)
        m_pPlayer->DetachThingDeath();
}

// FUNCTION: PMR 0x0043CAA0 // PSP: Thing_Base::DrawSlaves_Internal()
void Thing_Base::DrawSlaves_Internal()
{
    for (Thing_Base* s = m_slaves.m_pLast; s; s = s->m_pPrev)
    {
        Matrix* m = GetMatrix();
        if (s->GetNode() >= 0)
        {
            Matrix* bone = GetBoneMatrix(s->GetNode());
            if (bone)
                m = bone;
        }
        s->SlaveDraw(m);
    }
}

// FUNCTION: PMR 0x0043D440 // PSP: Thing_Base::GetClientIndex()
int Thing_Base::GetClientIndex()
{
    if (((NetClientHolder*)(GameProcess*)m_pThingManager->m_pEngineProcesses)->GetClient())
    {
        NetClientInfo* info = ((NetClientHolder*)(GameProcess*)m_pThingManager->m_pEngineProcesses)->GetClient()->m_info;
        if (info)
            return info->GetClientIndex();
    }
    return -1;
}
