#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/d3v_things.h"
#include "pmr/NetTrace.h"
#include "pmr/Thing_SoundSequence.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/Player.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "pmr/TypeRegistrationObject.h"
#include "pmr/NetworkProcessView.h"   // PMR_NETPROC_CONNECTION
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

namespace sbi {
class DistributedInterval
{
public:
    void DeleteObject(u32 id);
};
namespace net {
// a client mask a message goes to (by value, as in NetCritterEvent::Event::Send)
struct ClientSet { u32 m_0; u32 m_4; };
class Connection
{
public:
    virtual ~Connection();
    virtual u32 GetTime();
};
} }

class Network_Process
{
public:
    NetInstance* GetInstance(int key);
    u8 pad0[PMR_NETPROC_CONNECTION];
    sbi::net::Connection* m_connection;
};

// A navigation point (NavPoints_Process::GetNavPoint's record): its position, the points it links to (each with a
// weight for the random pick), the radius within which a follower moves on.
class AINavPoint
{
public:
    u8 pad0[0x20];
    Vector m_pos;
    u32 m_30[PMR_VIEW_SIZE(3, 6)];
    u32 m_linkCount;
    int* m_links;
    float m_radius;
    u32 m_48;
    u8 m_weight;
};
class NavPoints_Process
{
public:
    AINavPoint* GetNavPoint(int id);
    u8 DetermineTrackPosition(Vector* pos, int* id, float* dist, char* exact);
};

class ThingTargetData
{
public:
    void* m_pThing;
    Vector* m_pPos;
    float m_rangeOffset;
    float m_lead;
    bool m_10;
    u32 m_14;
    char m_18[8];
};

class DataPack_PTR
{
public:
    DataPack_PTR() {}
    DataPack_PTR(const void* data);
    void* GetPtr();
    u8 m_pack;
    u8 m_file;
    int m_index;
};

class Script_TargetType;
class Script_TargetSelection
{
public:
    u32 m_count;
    Script_TargetType* m_types;
    float m_minRange;
    float m_maxRange;
    float m_angle;
    float m_angleRange;
    u8 m_18[8];
    u8 m_usePerch;
    u8 m_kind;
    u8 m_mode;
    u8 m_percent;
};
struct Script_TargetRule { u8 m_team; u8 m_target; u8 m_targetKind; };
struct Script_TargetTypeData { u32 m_0; const Script_TargetRule* m_rule; };
class Script_TargetType { public: u32 m_type; Script_TargetTypeData* m_data; };

extern Script_TargetSelection g_NavPointTargetScript;

struct TACVariable { u32 m_id; const char* m_name; u8 pad8[PMR_VIEW_SIZE(0x20 - 0x8, 0x20)]; float m_value; };   // TACScript_Variable
struct TACVariableList { u32 m_count; TACVariable** m_items; };
struct TACScript { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; TACVariableList* m_variables; };   // WorldData (m_tac)
class World_Process
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)];
    TACScript* m_script;
    u8 pad30[PMR_VIEW_SIZE(0xD4 - 0x30, 0xFC - 0x48)];
    u32 m_critterMask;
};
struct Script_CritterVariable_TacVariable { u8 m_by; float m_id; const char* m_name; int m_index; };
struct Script_CritterVariable
{
    u8 m_type;
    u8 m_wrap;
    void* m_source;
    u32 m_8, m_c;
    float m_min;
    float m_max;
};

extern "C" u32 TimeGetTime();
void DebugPrintf(const char* fmt, ...);

struct Script_Slave_ARRAY { u32 m_count; void* m_data; u32 m_8; };

struct Script_Cr_Action;
struct Script_Cr_Action_ARRAY { u32 m_count; Script_Cr_Action* m_actions; };

struct Script_Critter
{
    u8 m_0;
    u8 m_1;
    u8 m_blendMotions;
    u8 m_collides;
    __w64 unsigned int m_hasSkeleton;
    u8 pad8[PMR_VIEW_SIZE(0x18 - 0x8, 0x18)];
    struct Script_CritterVariable* m_variables;
    u8 pad1c[PMR_VIEW_SIZE(0x24 - 0x1C, 0x10)];
    const Script_TargetInfo* m_targetInfo;
    u8 pad28[0x38 - 0x28];
    int m_maxHitPoints;
    u8 pad3c[PMR_VIEW_SIZE(0x44 - 0x3C, 0xC)];
    Script_SurfaceScript* m_surfaceScript;
    u8 pad48[PMR_VIEW_SIZE(0x70 - 0x48, 0x30)];
    u32 m_collisionCount;
    u8 pad74[PMR_VIEW_SIZE(0x7A - 0x74, 0xE)];
    u8 m_hasCollisionProperties;
    u8 pad7b[PMR_VIEW_SIZE(0x84 - 0x7B, 0x11)];
    float m_mass;
    u8 pad88[0x8C - 0x88];
    int m_nodeCount;
    struct Script_CritterNode* m_nodes;
    void* m_collisionProperties;
    u8 pad98[0x9A - 0x98];
    u8 m_endEventByVariable;
    u8 m_endEventVariable;
    u32 m_damageTriggerCount;
    struct Script_CritterDamageTrigger* m_damageTriggers;
    u8 pada4[PMR_VIEW_SIZE(0xB4 - 0xA4, 0x20)];
    union
    {
        u32 m_slaveCount;
        u8 m_teamSlaveType;
    };
    Script_Slave_ARRAY* m_slaves;
    u8 padbc[PMR_VIEW_SIZE(0xC4 - 0xBC, 0x10)];
    u32 m_teamCount;
    Script_Slave_ARRAY* m_teamSlaves;
    float m_drawDistance;
    u32 m_endEventCount;
    Script_EventSequence** m_endEvents;
    Script_Cr_Action_ARRAY m_endActions;
    u32 m_fuseEventCount;
    Script_EventSequence** m_fuseEvents;
    u8 m_fuseEventByVariable;
    u8 pade9[PMR_VIEW_SIZE(0xEC - 0xE9, 0x7)];
    Script_Cr_Action_ARRAY m_fuseActions;
    u32 m_stateCount;
    Script_Cr_State* m_states;
    int m_users;
};
struct Script_Cr_Step
{
    u8 pad0[PMR_VIEW_SIZE(0x4, 0x8)];
    u32 m_motionCount;
    Script_Motion** m_motions;
    u8 m_pick;
    u8 padd[PMR_VIEW_SIZE(0x10 - 0xD, 0x7)];
    struct { int m_base, m_range; }* m_delay;
    int m_variable;
    u8 pad18[PMR_VIEW_SIZE(0x2A - 0x18, 0x1E)];
    u8 m_rotationType;
    u8 pad2b[PMR_VIEW_SIZE(0x3D - 0x2B, 0x1A)];
    u8 m_end;
};
struct Script_Cr_State
{
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];
    Script_Sound_Sequence* m_sound;
    u8 pad18[0x1C - 0x18];
    u32 m_holdCount;
    Script_Cr_Step* m_steps;
};
struct Script_CritterNode
{
    u8 pad0[0x4];
    u16 m_bone;
    u8 pad6[PMR_VIEW_SIZE(0xC - 0x6, 0xA)];
    __w64 unsigned int m_id;
    Vector m_offset;
    Script_Cr_Action_ARRAY m_actions;
    u32 m_28[2];
};
struct Script_CritterDamageTrigger
{
    u8 m_kind;
    u8 m_mode;
    int m_count;
    int m_value;
    Script_Cr_Action_ARRAY m_actions;
};

struct Script_MotionBounds { u8 pad0[0x20]; float m_radius; };

struct Script_Code_Variable_Args { u8 m_aIsVariable; u8 m_bIsVariable; int m_a; int m_b; };
struct Script_Code_Variable { int m_code; Script_Code_Variable_Args* m_args; };
struct Script_CritterVariable_Operator { u8 m_op; u8 m_isVariable; float m_value; };
struct Script_CritterVariable_Operator_ARRAY { u32 m_count; Script_CritterVariable_Operator* m_ops; };
struct Script_Critter_ValueCompare { u8 m_aIsVariable; u8 m_op; u8 m_bIsVariable; float m_a; float m_b; };
struct Script_CritterTrigger_SlavesChildrenRemaining { u32 m_type; u8 m_op; u8 m_isVariable; int m_value; };
struct Script_CritterTrigger { u8 m_kind; void* m_data; };
struct Script_CritterTriggers
{
    u8 m_kind;
    void* m_data;
    u32 m_count;
    Script_CritterTrigger* m_conditions;
    Script_Cr_Action_ARRAY m_actions;
};

struct EventSequence_InitData
{
    EventSequence_InitData() {}
    int m_team;
    float m_4;
    u32 m_8, m_c;
    Vector m_pos;
    Quaternion m_rotation;
    Vector m_velocity;
    QuaternionIdentity m_spin;
    Script_EventSequence* m_script;
    Player_Base* m_player;
    float m_58;
    float m_5c;
    u32 m_60;
    u8 m_flag;
};

struct Script_BlastDamage { int m_amount; float m_force; };
struct Script_BlastRange { float m_inner; float m_outer; };
class Script_Blast
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x4, 0x8)];
    Script_BlastDamage* m_damage;
    u8 pad8[PMR_VIEW_SIZE(0x24 - 0x8, 0x38)];
    Script_BlastRange* m_range;
};
struct __declspec(align(16)) BlastRange16 { u32 m_0; float m_inner, m_outer; float m_c[4]; };

class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius) = 0;
    virtual void MoveObject(u32 id, const Vector* pos) = 0;
    virtual void SetRadius(u32 id, float radius) = 0;
};

namespace CollisionLib {
class CollisionNode { public: u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; bool m_enabled; };
struct CollisionInfoActor
{
    u32 m_type;
    Thing_Base* m_pThing;
    Thing_Base* GetThing() { return m_type == 0 ? m_pThing : 0; }
};
class CollisionInfo
{
public:
    CollisionInfoActor m_a;
    u32 m_8[3];
    CollisionInfoActor m_b;
    int m_node;
    u32 m_20[(0x40 - 0x20) / 4];
    Vector m_normal;
    u32 m_50[(0x60 - 0x50) / 4];
    __w64 unsigned int m_60;
    u32 m_64[PMR_VIEW_SIZE((0x80 - 0x64) / 4, 6)];
    float m_t;
    u32 m_84[3];
};
class CollisionManager
{
public:
    struct Sphere { Vector m_c; };     // centre, w = radius
    void AddActorToExclusionList(void* actor, int a, int b);
    bool SphereCollides(const Sphere& s, const Vector& to, float t, CollisionInfo* info, int a, u32 mask);
};
}

class Collisions_Process
{
public:
    u8 pad0[PMR_COLLISIONS_MANAGER];
    CollisionLib::CollisionManager m_manager;
    bool SphereHitsTerrain(const Vector* pos, const Vector* vel, float radius, float* t,
                           CollisionLib::CollisionInfo* info);
    float SphereHitsSphere(Vector* a, float ra, Vector* av, Vector* b, float rb, Vector* bv, float t,
                           CollisionLib::CollisionInfo* info);
};

struct EngineProcesses_Head { void* pad0[0x20 / 4]; };
struct EngineProcesses_Collisions { Collisions_Process* m_pCollisions; };
struct EngineProcesses_Pad24 { void* pad24[(0x2C - 0x24) / 4]; };
struct EngineProcesses_NavPoints { NavPoints_Process* m_pNavPoints; };
struct EngineProcesses_Pad30 { void* pad30[(0x74 - 0x30) / 4]; };
struct EngineProcesses_Network
{
    Network_Process* m_pNetwork;
    Network_Process* GetNetwork() { return m_pNetwork; }
};
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Collisions, public EngineProcesses_Pad24,
                         public EngineProcesses_NavPoints, public EngineProcesses_Pad30, public EngineProcesses_Network {};

// What CritterPositionExtrapolator::Get sweeps against: the collision process and the critter's radius.
struct CritterExtrapolatorCollision
{
    Collisions_Process* m_collisions;
    float m_radius;
};

namespace {
// GLOBAL: PMR 0x00818D48
int selectedExtrapolator;
}

namespace sbi { namespace net {
class NetObjectUpdateSignal
{
public:
    virtual ~NetObjectUpdateSignal();
    virtual void Connect(NetSignalConnection* connection, NetObjectUpdateSlot* slot);
};
class NetObject
{
public:
    virtual ~NetObject();
    virtual int GetID() const;
    virtual void* GetCreator() const;
    virtual void* GetOwner() const;
    virtual const void* GetData() const;
    virtual void* GetWriteData();
    virtual void* GetLastUpdate() const;
    virtual u32 GetLastUpdateTime() const;
    virtual int GetWriteStatus(int a) const;
    virtual void* CreateLock(void* token);
    virtual void Free(void* lock);
    virtual int GetType() const;
    virtual void SetUserData(void* data);
    virtual void* GetUserData() const;
    virtual NetObjectUpdateSignal* GetUpdateSignal();
};
} }

// A network instance's key (-1 without one) and the message its source sends with.
static inline int NetKey(NetInstance*& instance)
{
    int key;
    if (instance)
        key = instance->m_key;
    else
        key = -1;
    return key;
}
static inline sbi::net::Message* NetMessage(NetInstance*& instance)
{
    if (instance)
    {
        NetSourceBase* source = instance->m_source;
        if (source)
            return source->GetNetMessage();
    }
    return 0;
}
static __forceinline void SendNetEvent(NetInstance*& instance, u8 type, int key)
{
    NetCritterEvent::Event e;
    e.m_type = type;
    e.m_key = key;
    sbi::net::ClientSet to;
    to.m_0 = 0;
    to.m_4 = 0;
    e.Send(NetMessage(instance), to);
}

static inline u32 TeamOf(Thing_Base* t) { return t->m_team; }

static inline bool TestThingFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

static inline bool ThingFlag18(const Thing_Base* t) { return t->m_flag18; }
static inline bool ThingFlag27(const Thing_Base* t) { return t->m_flag27; }

// DYNINIT: PMR 0x004F7080
TypeRegistrationObject Thing_Critter::m_TypeID(1, "Thing_Critter");

// FUNCTION: PMR 0x0049C6D0 // STANDIN: emitted through a dead if (0) reference in Thing_Critter::GetSurfaceScript
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00491B70 // PSP: Thing_Critter::GetSurfaceScript()
Script_SurfaceScript* Thing_Critter::GetSurfaceScript()
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    if (m_script->m_surfaceScript)
        return m_script->m_surfaceScript;
    return Thing_Base::GetSurfaceScript();
}

// FUNCTION: PMR 0x00491B90 // PSP: Thing_Critter::Draw_Internal()
char Thing_Critter::Draw_Internal()
{
    if (TestFlag(17))
    {
        if (m_state && m_anim.m_motion.m_script && !m_407)
        {
            float range = m_script->m_drawDistance;
            Gfx::GFX_Base* gfx = Singleton<Gfx::GFX_Base>::pSingleton;
            if (gfx->FindMinCameraDistSquared(*(Vector*)GetMatrix()->m[3]) <= range * range)
            {
                if (m_pThingManager->m_pThingLights)
                    m_pThingManager->m_pThingLights->LightThing(this);
                m_anim.m_motion.Draw(0);
            }
        }
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00491C30 // PSP: Thing_Critter::ChangeTeam(unsigned char)
void Thing_Critter::ChangeTeam(u8 team)
{
    if (!ThingFlag27(this))
    {
        Script_Critter* script = m_script;
        if (script->m_teamCount && (u32)m_team < script->m_teamCount)
        {
            if (script->m_hasSkeleton)
                m_anim.m_motion.ReleaseSlavesByType(script->m_teamSlaveType + 1);
            else
                m_slaves.ReleaseSlavesBySlaveType((u8)(script->m_teamSlaveType + 1));
        }
        ChangeTeam(team);   // Original bug: calls itself (the PSP build too), not Thing_Base::ChangeTeam
        Motion* motion = &m_anim.m_motion;
        motion->ChangeTeam(team);
        if (!TestFlag(12))
        {
            if (m_script->m_teamCount && (u32)m_team < m_script->m_teamCount)
            {
                if (m_script->m_hasSkeleton)
                    motion->InitAllSlavesNow(this, &m_script->m_teamSlaves[m_team], m_script->m_teamSlaveType + 1, 0);
                else
                    InitAllSlavesNow(&m_script->m_teamSlaves[m_team], m_script->m_teamSlaveType + 1);
            }
        }
    }
}

// FUNCTION: PMR 0x00491D10 // PSP: Thing_Critter::GetIsInAir() // STANDIN: u8 bit-field view of the u32 flags word
char Thing_Critter::GetIsInAir()
{
    return m_inAir;
}

// FUNCTION: PMR 0x00491D20 // PSP: Thing_Critter::GetMass()
float Thing_Critter::GetMass()
{
    float mass = 1.0f;
    if (m_script)
        mass = m_script->m_mass;
    return mass;
}

// FUNCTION: PMR 0x00491D40 // PSP: Thing_Critter::GetGravity()
float Thing_Critter::GetGravity() { return m_gravity; }
// FUNCTION: PMR 0x00491D50 // PSP: Thing_Critter::SetGravity(float)
void Thing_Critter::SetGravity(float g) { m_gravity = g; }
// FUNCTION: PMR 0x00491D60 // PSP: Thing_Critter::GetSpeed()
float Thing_Critter::GetSpeed() { return m_speed; }
// FUNCTION: PMR 0x00491D70 // PSP: Thing_Critter::GetRotationMax()
float Thing_Critter::GetRotationMax() { return m_rotationMax; }
// FUNCTION: PMR 0x00491D80 // PSP: Thing_Critter::GetRotationSpeed()
float Thing_Critter::GetRotationSpeed() { return m_rotationSpeed; }
// FUNCTION: PMR 0x00491D90 // PSP: Thing_Critter::GetArmor()
int Thing_Critter::GetArmor() { return m_armor; }
// FUNCTION: PMR 0x00491DA0 // PSP: Thing_Critter::GetWorldCollisionRadius()
float Thing_Critter::GetWorldCollisionRadius() { return m_worldCollisionRadius; }
// FUNCTION: PMR 0x00491DB0 // PSP: Thing_Critter::GetScale()
Vector* Thing_Critter::GetScale() { return &m_scale; }
// FUNCTION: PMR 0x00491DC0 // PSP: Thing_Critter::GetSpeedAcceleration()
float Thing_Critter::GetSpeedAcceleration() { return m_speedAcceleration; }
// FUNCTION: PMR 0x00491DD0 // PSP: Thing_Critter::GetSpeedMax()
float Thing_Critter::GetSpeedMax() { return m_speedMax; }

// FUNCTION: PMR 0x00491DE0 // PSP: Thing_Critter::GetRotationType()
int Thing_Critter::GetRotationType()
{
    int type = m_rotationType;
    if (m_step && m_step->m_rotationType != 6)
        type = m_step->m_rotationType;
    return type;
}

// FUNCTION: PMR 0x00491E00 // PSP: Thing_Critter::GetRotationSpeedAcceleration()
float Thing_Critter::GetRotationSpeedAcceleration() { return m_rotationSpeedAcceleration; }
// FUNCTION: PMR 0x00491E10 // PSP: Thing_Critter::GetLastAttacker()
Thing_Base* Thing_Critter::GetLastAttacker() { return m_lastAttacker; }
// FUNCTION: PMR 0x00491E20 // PSP: Thing_Critter::GetCodeAssignedTarget()
Thing_Base* Thing_Critter::GetCodeAssignedTarget() { return m_codeAssignedTarget; }
// FUNCTION: PMR 0x00491E30 // PSP: Thing_Critter::GetRotationSpeedMax()
float Thing_Critter::GetRotationSpeedMax() { return m_rotationSpeedMax; }
// FUNCTION: PMR 0x00491E40 // PSP: Thing_Critter::GetFuse()
int Thing_Critter::GetFuse() { return m_fuse; }
// FUNCTION: PMR 0x00491E50 // PSP: Thing_Critter::GetMotionFPS()
float Thing_Critter::GetMotionFPS() { return m_motionFPS; }
// FUNCTION: PMR 0x00491E60 // PSP: Thing_Critter::GetInAirDuration()
int Thing_Critter::GetInAirDuration() { return m_inAirDuration; }
// FUNCTION: PMR 0x00491E70 // PSP: Thing_Critter::GetOnGroundDuration()
int Thing_Critter::GetOnGroundDuration() { return m_onGroundDuration; }
// FUNCTION: PMR 0x00491E80 // PSP: Thing_Critter::GetStuckDuration()
int Thing_Critter::GetStuckDuration() { return m_stuckDuration; }

#if defined(_WIN64)
void Thing_Critter::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x00491E90 // PSP: Thing_Critter::InvalidateRange(long, long)
void Thing_Critter::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x00491EB0 // PSP: Thing_Critter::GetVariable(unsigned int)
float Thing_Critter::GetVariable(u32 index) { return m_variables[index]; }
// FUNCTION: PMR 0x00491EC0 // PSP: Thing_Critter::GetPhysicalAlignmentType()
u8 Thing_Critter::GetPhysicalAlignmentType() { return m_physicalAlignmentType; }

// FUNCTION: PMR 0x00491ED0 // PSP: Thing_Critter::CollideWithSphere(Vector*, float, Vector*, float, CollisionLib::CollisionInfo*)
float Thing_Critter::CollideWithSphere(Vector* a, float ra, Vector* av, float t, CollisionLib::CollisionInfo* info)
{
    float r = m_worldCollisionRadius;
    if (r == 0.0f)
        return t;
    Vector p0;
    Vector p1;
    switch (m_physicalAlignmentType)
    {
    case 0:
    case 1:
        p0.x = GetMatrix()->m[3][0];
        p0.y = GetMatrix()->m[3][1] + m_worldCollisionRadius;
        p0.z = GetMatrix()->m[3][2];
        p1.x = p0.x;
        p1.y = p0.y + m_height;
        p1.z = p0.z;
        break;
    case 2:
        p0.x = GetMatrix()->m[1][0] * m_worldCollisionRadius + GetMatrix()->m[3][0];
        p0.y = GetMatrix()->m[1][1] * m_worldCollisionRadius + GetMatrix()->m[3][1];
        p0.z = GetMatrix()->m[1][2] * m_worldCollisionRadius + GetMatrix()->m[3][2];
        p1.x = GetMatrix()->m[1][0] * m_height + p0.x;
        p1.y = GetMatrix()->m[1][1] * m_height + p0.y;
        p1.z = GetMatrix()->m[1][2] * m_height + p0.z;
        break;
    case 3:
    case 5:
    case 6:
        p0 = *(Vector*)GetMatrix()->m[3];
        p1 = *(Vector*)GetMatrix()->m[3];
        break;
    }
    Collisions_Process* collisions = m_pThingManager->m_pCollisions;
    return collisions->SphereHitsSphere(a, ra, av, (Vector*)GetMatrix()->m[3], r, GetVelocity(), t, info);
}

// FUNCTION: PMR 0x004920B0 // PSP: Thing_Critter::UpdateExtrapolator(const Vector&, const Vector&, unsigned int)
void Thing_Critter::UpdateExtrapolator(const Vector& pos, const Vector& vel, u32 time)
{
    Vector p;
    p = pos;
    p.y = GetWorldCollisionRadius() + m_height + p.y;
    switch (selectedExtrapolator)
    {
    case 1:
        m_linearExtrapolator.m_time = time;
        m_linearExtrapolator.m_vel = vel;
        m_linearExtrapolator.m_pos = p;
        break;
    case 0:
        m_positionExtrapolator.m_time = time;
        m_positionExtrapolator.m_vel = vel;
        m_positionExtrapolator.m_accel.Zero();
        m_positionExtrapolator.m_pos = p;
        break;
    }
}

// FUNCTION: PMR 0x00492160 // PSP: Thing_Critter::OnUpdate(int, int)
void Thing_Critter::OnUpdate(int a, int b)
{
    m_netUpdated = true;
}

// FUNCTION: PMR 0x00492170 // PSP: Thing_Critter::OnNetDataChange()
void Thing_Critter::OnNetDataChange()
{
    sbi::net::NetObject* remote;
    if (m_netInstance && (remote = m_netInstance->m_remote) != 0)
        remote->GetUpdateSignal()->Connect(&m_connection, static_cast<sbi::net::NetObjectUpdateSlot*>(this));
}

// FUNCTION: PMR 0x004921B0 // PSP: Thing_Critter::LaunchEndEvent()
void Thing_Critter::LaunchEndEvent()
{
    if (!TestFlag(13))
    {
        m_flags |= 0x2000;
        Script_Critter* script = m_script;
        u32 n = script->m_endEventCount;
        if (n > 0)
        {
            u32 index;
            if (!script->m_endEventByVariable)
            {
                index = RandomAdd_s32(0, n);
                script = m_script;
                n = script->m_endEventCount;
                if (index >= n)
                    index = 0;
            }
            else
                index = (int)m_variables[script->m_endEventVariable];
            if (index < n && script->m_endEvents[index])
            {
                EventSequence_InitData data;
                data.m_rotation = m_rotation;
                data.m_pos = *(Vector*)GetMatrix()->m[3];
                data.m_script = m_script->m_endEvents[index];
                data.m_player = m_pPlayer;
                data.m_58 = 0.0f;
                data.m_5c = 0.0f;
                data.m_velocity = *GetVelocity();
                data.m_flag = (m_thingFlags >> 27) & 1;
                data.m_team = m_team;
                data.m_4 = 0.0f;
                m_pThingManager->CreateThing(this, 0x129960A0, &data);
            }
        }
        ExecuteActions(&m_script->m_endActions);
    }
}

// FUNCTION: PMR 0x00492310 // PSP: Thing_Critter::MotionStateInit(Script_Motion*)
void Thing_Critter::MotionStateInit(Script_Motion* motion)
{
    if (!TestFlag(12) && motion && m_pThingManager->m_pMotions) {
        if (m_script->m_blendMotions && m_anim.m_motion.m_script)
            m_anim.m_motion.BlendAnimationInit(motion, 0.0f);
        m_407 = true;
        m_motionFPS = motion->m_24;
        m_anim.m_motion.Init(motion, 0);
        Script_MotionBounds* bounds = motion->m_bounds;
        float radius = m_minRadius;
        if (bounds->m_radius > m_minRadius)
            radius = bounds->m_radius;
        DynamicObjectManager_Process* dom = m_pThingManager->m_pDynamicObjectManager;
        if (dom)
            dom->SetRadius(m_domId, radius);
        SetRadius(radius);
        m_548 = 0;
    }
}

// FUNCTION: PMR 0x004923E0 // PSP: Thing_Critter::GetStartingPoint()
Vector* Thing_Critter::GetStartingPoint()
{
    return &m_startingPoint;
}

// FUNCTION: PMR 0x004923F0 // PSP: Thing_Critter::TestConditionStat(float, float, unsigned char)
u8 Thing_Critter::TestConditionStat(float a, float b, u8 op)
{
    u8 r = 0;
    switch (op)
    {
    case 2: r = a == b; break;
    case 0: r = a > b; break;
    case 6: break;
    case 1: r = a < b; break;
    case 3: r = a >= b; break;
    case 4: r = a <= b; break;
    case 5: r = a != b; break;
    case 7: r = (int)a; break;
    case 8: r = a == 0.0f; break;
    }
    return r;
}

static __forceinline bool CheckTargetRule(Thing_Critter* critter, const Script_TargetRule* rule)
{
    u8 condition = rule->m_target;
    if (!condition)
        return true;
    if (condition == 3 && (!critter->m_anim.m_target.m_found || !critter->m_anim.m_target.m_pSelection->m_usePerch))
        return true;
    if (critter->m_anim.m_target.m_found != 1 || !critter->m_anim.m_target.m_pSelection->m_usePerch)
        return false;
    if (condition == 1)
        return true;
    if (condition == 2 && critter->m_anim.m_target.m_pSelection->m_kind == rule->m_targetKind)
        return true;
    return false;
}
static __forceinline bool VerifyTarget(Thing_Critter* critter, ThingTargetData* data, const Vector* pos,
                                       Script_TargetSelection* selection, ThingTarget* target, const Vector* from,
                                       float* range, float* angle)
{
    if (critter->m_pThingManager->VerifyTargetRangeAndAngle(data, (Vector*)pos, critter->GetMatrix(), selection, range,
                                                            angle))
        return critter->m_pThingManager->VerifyTargetSelection(data, target, selection->m_mode, selection->m_percent,
                                                               (Vector*)from, critter, *range, *angle);
    return false;
}

// FUNCTION: PMR 0x004924B0 // PSP: Thing_Critter::ValidateTarget(Script_TargetType*, ThingTargetData*, Script_TargetSelection*, ThingTarget*, float*, float*)
bool Thing_Critter::ValidateTarget(Script_TargetType* type, ThingTargetData* data, Script_TargetSelection* selection,
                                   ThingTarget* target, float* range, float* angle)
{
    bool r = false;
    Vector* from = (Vector*)GetMatrix()->m[3];
    const Script_TargetRule* rule = type->m_data->m_rule;
    Thing_Base* master = m_pMaster;
    Vector pos;
    if (this == master)
        pos = *(Vector*)GetMatrix()->m[3];
    else if (master)
        pos = *(Vector*)master->GetMatrix()->m[3];
    else
        pos = *(Vector*)GetMatrix()->m[3];
    if ((!rule->m_team || rule->m_team == m_808) && CheckTargetRule(this, rule))
        r = VerifyTarget(this, data, &pos, selection, target, from, range, angle);
    return r;
}

// FUNCTION: PMR 0x004925D0 // PSP: Thing_Critter::ChangeVariableStat(unsigned int, float, float, unsigned char)
void Thing_Critter::ChangeVariableStat(u32 index, float base, float range, u8 op)
{
    Script_CritterVariable* def = &m_script->m_variables[index];
    float r = RandomAdd(base, range);
    float v = m_variables[index];
    u8 n = 0;
    switch (def->m_type)
    {
    case 4:
    {
        Script_Code_Variable* code = (Script_Code_Variable*)def->m_source;
        u32 a = code->m_args->m_a;
        u32 b = code->m_args->m_b;
        if (code->m_args->m_aIsVariable)
            a = (int)m_variables[code->m_args->m_a];
        if (code->m_args->m_bIsVariable)
            b = (int)m_variables[code->m_args->m_b];
        if (m_pThingManager && m_pThingManager->m_pGameSettings)
            v = (float)m_pThingManager->m_pGameSettings->GetCodeVariable(code->m_code, a, b, 0, 0);
        break;
    }
    case 6:
        if (m_pThingManager->m_pWorld && m_pThingManager->m_pWorld->m_script && m_pThingManager->m_pWorld->m_script->m_variables)
        {
            TACVariableList* list = m_pThingManager->m_pWorld->m_script->m_variables;
            Script_CritterVariable_TacVariable* tac = (Script_CritterVariable_TacVariable*)def->m_source;
            if (tac->m_index >= 0)
                v = list->m_items[tac->m_index]->m_value;
            else
                v = 0.0f;
        }
        break;
    }
    switch (op)
    {
    case 0: v += r; break;
    case 1: v -= r; break;
    case 2: v *= r; break;
    case 3: if (r != 0.0f) v /= r; break;
    case 4: v = r; break;
    case 6: v = 1.0f; break;
    case 7: v = 0.0f; break;
    }
    Script_CritterVariable* e = &m_script->m_variables[index];
    for (;;)
    {
        if (++n > 3)
            v = (v < e->m_min) ? e->m_min : e->m_max;
        if (v > e->m_max)
        {
            if (!e->m_wrap) { v = e->m_max; break; }
            v = v - m_script->m_variables[index].m_max + m_script->m_variables[index].m_min - 1.0f;
        }
        else if (v < e->m_min)
        {
            if (!e->m_wrap) { v = e->m_min; break; }
            v = m_script->m_variables[index].m_max - (m_script->m_variables[index].m_min - v) + 1.0f;
        }
        else
            break;
    }
    switch (def->m_type)
    {
    case 4:
    {
        u32 team = m_team;
        Script_Code_Variable* code = (Script_Code_Variable*)def->m_source;
        int a = code->m_args->m_a;
        int b = code->m_args->m_b;
        if (code->m_args->m_aIsVariable)
            a = (int)m_variables[code->m_args->m_a];
        if (code->m_args->m_bIsVariable)
            b = (int)m_variables[code->m_args->m_b];
        if (m_pThingManager && m_pThingManager->m_pGameSettings)
            m_pThingManager->m_pGameSettings->SetCodeVariable(code->m_code, a, (int)v, team, b, 0);
        break;
    }
    case 6:
        if (m_pThingManager->m_pWorld && m_pThingManager->m_pWorld->m_script && m_pThingManager->m_pWorld->m_script->m_variables)
        {
            TACVariableList* list = m_pThingManager->m_pWorld->m_script->m_variables;
            Script_CritterVariable_TacVariable* tac = (Script_CritterVariable_TacVariable*)def->m_source;
            if (tac->m_index >= 0)
                list->m_items[tac->m_index]->m_value = v;
        }
        break;
    case 0x34E:
        break;
    default:
        m_variables[index] = v;
        break;
    }
}

// FUNCTION: PMR 0x00492960 // PSP: Thing_Critter::ChangeConditionStat(float*, float, float, unsigned char)
void Thing_Critter::ChangeConditionStat(float* stat, float base, float range, u8 op)
{
    float r = RandomAdd(base, range);
    switch (op)
    {
    case 0:
        *stat += r;
        break;
    case 1:
        *stat -= r;
        break;
    case 2:
        *stat *= r;
        break;
    case 3:
        if (r != 0.0f)
            *stat /= r;
        break;
    case 4:
        *stat = r;
        break;
    case 6:
        *stat = 1.0f;
        break;
    case 7:
        *stat = 0.0f;
        break;
    }
}

// FUNCTION: PMR 0x00492A20 // PSP: Thing_Critter::SetCritterOffscreenState(char)
void Thing_Critter::SetCritterOffscreenState(char offscreen)
{
    if (m_netInstance == 0 && !TestFlag(11) && CanSlavesBeRemovedForPerformanceOptimization()) {
        u32 flags = m_flags;
        if (offscreen) {
            if (!TestFlag(12)) {
                m_flags = flags | 0x1000;
                m_anim.m_motion.Release();
                m_slaves.ReleaseAndRemoveAll();
            }
        } else if (TestFlag(12)) {
            m_flags = flags & ~0x1000;
            if (m_step) {
                Script_Motion* motion = m_step->m_motions[m_motionIndex];
                if (motion && motion != m_anim.m_motion.m_script) {
                    MotionStateInit(motion);
                    if (m_script->m_hasSkeleton) {
                        if (m_pThingManager->m_pMotions) {
                            for (u16 i = 0; i < m_script->m_slaveCount; i++)
                                m_anim.m_motion.InitAllSlavesNow(this, &m_script->m_slaves[i], (u8)i, 0);
                            if (m_script->m_teamCount && (u32)m_team < m_script->m_teamCount)
                                m_anim.m_motion.InitAllSlavesNow(this, &m_script->m_teamSlaves[m_team],
                                                                 m_script->m_slaveCount + 1, 0);
                        }
                    } else {
                        for (u16 i = 0; i < m_script->m_slaveCount; i++)
                            InitAllSlavesNow(&m_script->m_slaves[i], (u8)i);
                        if (m_script->m_teamCount && (u32)m_team < m_script->m_teamCount)
                            InitAllSlavesNow(&m_script->m_teamSlaves[m_team], m_script->m_slaveCount + 1);
                    }
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00492C10 // PSP: Thing_Critter::HitsTerrainAndObjects(Vector*, Vector*, float*, CollisionLib::CollisionInfo*, char*) // STANDIN: volatile bool r local
bool Thing_Critter::HitsTerrainAndObjects(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* info, char* slide)
{
    Vector dir;
    dir = *to;
    *slide = 0;
    Vector p0;
    Vector p1;
    switch (m_physicalAlignmentType) {
    case 0:
    case 1:
        p0 = *from;
        p0.y += m_worldCollisionRadius;
        p1 = p0;
        p1.y += m_height;
        break;
    case 2:
        p0 = *from;
        p0.ScaleAdd(*(Vector*)GetMatrix()->m[1], m_worldCollisionRadius);
        p1 = p0;
        p1.ScaleAdd(*(Vector*)GetMatrix()->m[1], m_height);
        break;
    case 3:
    case 5:
    case 6:
        p0 = *from;
        p1 = *from;
        break;
    }
    u32 mask = 0;
    if (m_script->m_collides && (!m_anim.m_target.m_found || !m_anim.m_target.m_pSelection || !m_anim.m_target.m_pSelection->m_usePerch))
        mask = m_pThingManager->m_pWorld->m_critterMask;
    if (!TestFlag(2) && m_script->m_collisionCount > 0)
        mask |= m_collisionMask;
    if (!mask)
        return false;
    volatile bool r;
    bool ok;
    m_pThingManager->m_pCollisions->m_manager.AddActorToExclusionList(this, 1, 0);
    {
        float radius = m_worldCollisionRadius;
        CollisionLib::CollisionManager::Sphere sphere;
        sphere.m_c = p1;
        sphere.m_c.w = radius;
        Collisions_Process* collisions = m_pThingManager->m_pCollisions;
        ok = collisions->m_manager.SphereCollides(sphere, *to, *t, info, 0, mask);
    }
    r = ok;
    if (ok)
    {
        *t = info->m_t;
        if (info->m_t == 0.0f)
        {
            if (info->m_b.m_type == 1)
            {
                if (dir.MagnitudeSquared() > 0.0f)
                    dir.Normalize();
                else
                    dir = *(Vector*)GetMatrix()->m[2];
                if (DotProduct(info->m_normal, dir) >= 0.5f)
                {
                    Vector v;
                    v = *to;
                    if (v.MagnitudeSquared() > 0.0f)
                        v.Normalize();
                    else
                        v = *(Vector*)GetMatrix()->m[2];
                    Vector end;
                    end = p1;
                    end.ScaleAdd(v, m_worldCollisionRadius);
                }
            }
            else
                *slide = 1;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00492EE0 // PSP: Thing_Critter::CritterVariable_GetCodeVariable(Script_Code_Variable*)
float Thing_Critter::CritterVariable_GetCodeVariable(Script_Code_Variable* variable)
{
    int a = variable->m_args->m_a;
    int b = variable->m_args->m_b;
    if (variable->m_args->m_aIsVariable && variable->m_args->m_a < 10)
        a = (int)m_variables[variable->m_args->m_a];
    if (variable->m_args->m_bIsVariable && variable->m_args->m_b < 10)
        b = (int)m_variables[variable->m_args->m_b];
    GameSettings_Process* settings = m_pThingManager->m_pGameSettings;
    return (float)settings->GetCodeVariable(variable->m_code, a, 0, b, 0);
}

// FUNCTION: PMR 0x00492F90 // PSP: Thing_Critter::CritterVariable_GetOperatorControlledValue(Script_CritterVariable_Operator_ARRAY*)
float Thing_Critter::CritterVariable_GetOperatorControlledValue(Script_CritterVariable_Operator_ARRAY* ops)
{
    float r = 0.0f;
    u32 n = ops->m_count;
    for (u32 i = 0; i < n; i++)
    {
        Script_CritterVariable_Operator* terms = ops->m_ops;
        float v = terms[i].m_value;
        if (terms[i].m_isVariable)
        {
            if (!(terms[i].m_value < 10.0f))
                break;
            v = m_variables[(int)terms[i].m_value];
        }
        switch (terms[i].m_op)
        {
        case 4:
            r = v;
            break;
        case 0:
            r += v;
            break;
        case 1:
            r -= v;
            break;
        case 2:
            r *= v;
            break;
        case 3:
            r /= v;
            break;
        }
    }
    return r;
}

static inline TACVariableList* TACVariables(Thing_Critter* critter)
{
    return critter->m_pThingManager->m_pWorld->m_script->m_variables;
}

// FUNCTION: PMR 0x00493060 // PSP: Thing_Critter::CritterVariable_GetTacVariable(Script_CritterVariable_TacVariable*)
float Thing_Critter::CritterVariable_GetTacVariable(Script_CritterVariable_TacVariable* variable)
{
    char buf[64];
    float r = 0.0f;
    World_Process* world = m_pThingManager->m_pWorld;
    TACVariableList* list;
    if (world && world->m_script && (list = world->m_script->m_variables) != 0)
    {
        for (u32 i = 0; i < list->m_count; i++)
        {
            if (variable->m_index != -1)
                break;
            TACVariable* e = list->m_items[i];
            if (variable->m_by == 2)
            {
                if (variable->m_name && e && e->m_name && !stricmp(variable->m_name, e->m_name))
                    variable->m_index = i;
            }
            else if (variable->m_by == 1 && e)
            {
                if (variable->m_id == (float)e->m_id)
                    variable->m_index = i;
            }
            list = TACVariables(this);
        }
        if (variable->m_index > -1)
            r = TACVariables(this)->m_items[variable->m_index]->m_value;
        else
        {
            if (variable->m_by == 2)
                sprintf(buf, "Unable to find TAC Variable named: %s", variable->m_name);
            else if (variable->m_by == 1)
                sprintf(buf, "Unable to find TAC Variable ID: %i", (int)variable->m_id);
            if (TACVariables(this)->m_count > 0)
                variable->m_index = 0;
        }
    }
    return r;
}

// FUNCTION: PMR 0x004931F0 // PSP: Thing_Critter::SetTarget(Thing_Base*, TACScript_A_SetTargetElement_Array_ARRAY*)
void Thing_Critter::SetTarget(Thing_Base* target, TACScript_A_SetTargetElement_Array_ARRAY* list)
{
    m_targetMode = 3;
    m_codeAssignedTarget = 0;
    if (target)
        m_codeAssignedTarget = target;
}

// FUNCTION: PMR 0x00493220 // PSP: Thing_Critter::GetProjectileTarget(unsigned int)
Thing_Base* Thing_Critter::GetProjectileTarget(u32 index)
{
    return m_anim.m_target.m_pThing;
}

// FUNCTION: PMR 0x00493230 // PSP: Thing_Critter::FindSlaveByType(unsigned int)
Thing_Base* Thing_Critter::FindSlaveByType(u32 type)
{
    Thing_Base* slave = m_slaves.GetByType(type);
    if (!slave && m_script && m_script->m_hasSkeleton != 0)
    {
        Thing_Base* motionSlave = m_anim.m_motion.GetSlaveByType(type);
        if (motionSlave)
            slave = motionSlave;
    }
    return slave;
}

// FUNCTION: PMR 0x00493270 // PSP: Thing_Critter::SlaveChangeMode_RadarBlip(unsigned char, Script_Radar_Blip*)
void Thing_Critter::SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip)
{
    if (m_script && m_script->m_hasSkeleton)
    {
        for (Thing_Base* slave = m_anim.m_motion.m_slaves.m_pLast; slave; slave = slave->m_pPrev)
            slave->SlaveChangeMode_RadarBlip(mode, blip);
    }
    Thing_Base::SlaveChangeMode_RadarBlip(mode, blip);
}

// Original bug: no return value when a motion slave refuses (the PC game then returns the slave's 0).
// FUNCTION: PMR 0x004932C0 // PSP: Thing_Critter::CanSlavesBeRemovedForPerformanceOptimization()
char Thing_Critter::CanSlavesBeRemovedForPerformanceOptimization()
{
    char ok = true;
    if (m_script && m_script->m_hasSkeleton)
    {
        for (Thing_Base* slave = m_anim.m_motion.m_slaves.m_pLast; slave; slave = slave->m_pPrev)
        {
            if (!ok)
                break;
            ok = slave->CanSlavesBeRemovedForPerformanceOptimization();
        }
    }
    if (ok)
        return Thing_Base::CanSlavesBeRemovedForPerformanceOptimization();
#if !defined(_MSC_VER)
    return false;
#endif
}

// FUNCTION: PMR 0x00493310 // PSP: Thing_Critter::Evaluate_ValueCompare(Script_Critter_ValueCompare*)
u8 Thing_Critter::Evaluate_ValueCompare(Script_Critter_ValueCompare* compare)
{
    u8 r = 0;
    if (compare)
    {
        float a = compare->m_aIsVariable ? m_variables[(int)compare->m_a] : compare->m_a;
        float b = compare->m_bIsVariable ? m_variables[(int)compare->m_b] : compare->m_b;
        r = TestConditionStat(a, b, compare->m_op);
    }
    return r;
}

// FUNCTION: PMR 0x004933B0 // PSP: Thing_Critter::Evaluate_SlavesChildrenRemaining(Script_CritterTrigger_SlavesChildrenRemaining*)
u8 Thing_Critter::Evaluate_SlavesChildrenRemaining(Script_CritterTrigger_SlavesChildrenRemaining* trigger)
{
    u8 r = 0;
    Thing_Base* slave = m_slaves.m_pLast;
    int count = 0;
    if (m_script && m_script->m_hasSkeleton)
        slave = m_anim.m_motion.m_slaves.m_pLast;
    for (; slave; slave = slave->m_pPrev) {
        if (slave->m_slaveType == trigger->m_type)
            count++;
    }
    int v = trigger->m_value;
    if (trigger->m_isVariable)
        v = (int)m_variables[v];
    switch (trigger->m_op) {
    case 0: r = count > v; break;
    case 1: r = count < v; break;
    case 2: r = count == v; break;
    case 3: r = count >= v; break;
    case 4: r = count <= v; break;
    case 5: r = count != v; break;
    case 7: r = count; break;
    case 8: r = count == 0; break;
    }
    return r;
}

// FUNCTION: PMR 0x004934C0 // PSP: Thing_Critter::GetCollisionProperties(Matrix*)
void* Thing_Critter::GetCollisionProperties(Matrix* m)
{
    if (m_script->m_hasCollisionProperties)
    {
        if (m && IsSlave())
            *m = m_slaveMatrix;
        return m_script->m_collisionProperties;
    }
    return 0;
}

// FUNCTION: PMR 0x00493510 // PSP: Thing_Critter::GetBoneMatrix(unsigned int)
Matrix* Thing_Critter::GetBoneMatrix(u32 bone)
{
    if (m_anim.m_motion.m_bones && bone < m_anim.m_motion.m_boneCount)
        return &m_anim.m_motion.m_bones->m_matrices[bone];
    return 0;
}

// FUNCTION: PMR 0x00493540 // PSP: Thing_Critter::GetCollisionNodeProperties(CollisionLib::CollisionNode*, unsigned int, const Matrix**)
void Thing_Critter::GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m)
{
    if (index < m_script->m_nodeCount && index < 16 && m_nodes[index].m_health == 0.0f)
        node->m_enabled = false;
}

// FUNCTION: PMR 0x00493580 // PSP: Thing_Critter::ResetTargetingScript()
void Thing_Critter::ResetTargetingScript()
{
    m_hasTargetInfo = false;
    m_targetInfo = 0;
}

// FUNCTION: PMR 0x00493590 // PSP: Thing_Critter::SetTargetingScript(const Script_TargetInfo*)
void Thing_Critter::SetTargetingScript(const Script_TargetInfo* info)
{
    m_hasTargetInfo = true;
    m_targetInfo = info;
}

// FUNCTION: PMR 0x004935B0 // PSP: Thing_Critter::GetTargetingScript() const
const Script_TargetInfo* Thing_Critter::GetTargetingScript() const
{
    if (m_hasTargetInfo)
        return m_targetInfo;
    return m_script ? m_script->m_targetInfo : 0;
}

// FUNCTION: PMR 0x004935E0
float Max_f32(float a, float b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x00493600 // PSP: Thing_Critter::SetState(unsigned int)
void Thing_Critter::SetState(u32 index)
{
    bool keep = false;
    Script_Cr_State* state = &m_script->m_states[index];
    if (m_state != state) {
        m_state = state;
        m_step = 0;
        m_stepIndex = 0;
        m_3ec = 0;
        m_3f0 = 0;
        m_3f8 = 0;
        m_3d0 = 0;
        m_3d2 = 0xFFFF;
        m_3f4 = 0;
        if (m_soundSequence) {
            Thing_SoundSequence_Stop(m_pThingManager, m_soundSequence);
            m_soundSequence = 0;
        }
        if (m_state->m_sound) {
            Player_Base* player = m_pPlayer;
            m_soundSequence = Thing_SoundSequence_Play(m_pThingManager, m_state->m_sound, (Vector*)GetMatrix()->m[3], 1,
                                                       player);
        }
        Script_Cr_Step* step = m_state->m_steps;
        if (step->m_motionCount) {
            switch (step->m_pick) {
            case 0:
                m_motionIndex = (u8)RandomArraySelection(step->m_motionCount);
                if (m_motionIndex >= m_state->m_steps->m_motionCount)
                    m_motionIndex = m_state->m_steps->m_motionCount - 1;
                m_motionDelay = RandomAdd_s32(m_state->m_steps->m_delay->m_base, m_state->m_steps->m_delay->m_range);
                break;
            case 3:
                m_motionIndex = (u8)RandomArraySelection(step->m_motionCount);
                if (m_motionIndex >= m_state->m_steps->m_motionCount)
                    m_motionIndex = m_state->m_steps->m_motionCount - 1;
                break;
            case 1:
                m_motionIndex = m_team;
                break;
            case 2:
                m_motionIndex = (int)m_variables[step->m_variable];
                break;
            }
            MotionStateInit(m_state->m_steps->m_motions[m_motionIndex]);
        }
    } else {
        if (m_step) {
            switch (m_step->m_end) {
            case 0:
                keep = true;
                break;
            case 1:
                keep = m_rotationMax != 0.0f;
                break;
            case 2:
                keep = m_3ec > 0;
                break;
            case 3:
                keep = !TestFlag(12) && m_400 > 0;
                break;
            }
        }
        if (!keep && m_stepIndex >= m_state->m_holdCount)
            m_stepIndex = 0;
    }
    m_stateIndex = (u8)index;
}

// FUNCTION: PMR 0x00494360 // PSP: Thing_Critter::EvaluateTarget(Script_TargetSelection*, ThingTarget*, ThingTarget*, char)
u8 Thing_Critter::EvaluateTarget(Script_TargetSelection* selection, ThingTarget* target, ThingTarget* out, char store)
{
    bool r = false;
    ThingTargetData data = {};
    data.m_14 = 0;
    data.m_10 = (m_flags >> 3) & 1;
    u8 alignment = m_physicalAlignmentType;
    if (alignment == 3 || (alignment > 4 && alignment <= 6))
        data.m_rangeOffset = m_worldCollisionRadius;
    else
        data.m_rangeOffset = 0;
    data.m_lead = m_worldCollisionRadius;
    data.m_pPos = &m_startingPoint;
    data.m_pThing = this;
    if (target)
    {
        Thing_Base* thing = target->m_pThing;
        if (!thing || !TestThingFlag(thing, 1))
        {
            Matrix* m = 0;
            if (thing)
            {
                if (TestThingFlag(thing, 2))
                    m = &thing->m_slaveMatrix;
                else
                    m = thing->GetMatrix();
            }
            r = m_pThingManager->VerifyTargetRangeAndAngle(&data, target->m_pPos, m, selection, &target->m_value,
                                                           &target->m_angle);
        }
        if (store)
            target->m_found = r;
        if (out)
        {
            *out = *target;
            out->m_found = r;
        }
    }
    else if (out)
    {
        m_pThingManager->AcquireTarget(&data, selection, out);
        return out->m_found;
    }
    return r;
}

// FUNCTION: PMR 0x004954D0 // PSP: Thing_Critter::EvaluateTrigger(Script_CritterTriggers*)
void Thing_Critter::EvaluateTrigger(Script_CritterTriggers* trigger)
{
    u8 ok = 1;
    switch (trigger->m_kind)
    {
    case 1:
        ok = Evaluate_ValueCompare((Script_Critter_ValueCompare*)trigger->m_data);
        break;
    case 0:
        ok = Evaluate_SlavesChildrenRemaining((Script_CritterTrigger_SlavesChildrenRemaining*)trigger->m_data);
        break;
    }
    if (ok)
    {
        u32 n = trigger->m_count;
        for (u32 i = 0; i < n; i++)
        {
            if (!ok)
                break;
            Script_CritterTrigger* c = &trigger->m_conditions[i];
            switch (c->m_kind)
            {
            case 1:
                ok = Evaluate_SlavesChildrenRemaining((Script_CritterTrigger_SlavesChildrenRemaining*)c->m_data);
                break;
            case 0:
                ok = Evaluate_ValueCompare((Script_Critter_ValueCompare*)c->m_data);
                break;
            }
        }
        if (ok)
            ExecuteActions(&trigger->m_actions);
    }
}

// FUNCTION: PMR 0x00495F40 // PSP: Thing_Critter::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_Critter::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float impulse, int amount)
{
    if (info->m_b.GetThing())
    {
        if (info->m_a.GetThing())
        {
            if (TeamOf(info->m_b.GetThing()) == TeamOf(info->m_a.GetThing()))
                return;
        }
    }
    GetVelocity()->Zero();
    if (!TestThingFlag(this, 22))
    {
        if (info->m_b.GetThing() == this && info->m_node != -1 && info->m_node < m_script->m_nodeCount)
        {
            int hp = m_nodes[info->m_node].m_hitPoints;
            if (hp > amount)
                m_nodes[info->m_node].m_hitPoints -= amount;
            else
            {
                if (hp > 0)
                    ExecuteActions(&m_script->m_nodes[info->m_node].m_actions);
                m_nodes[info->m_node].m_hitPoints = 0;
            }
        }
        if (amount > m_armor)
        {
            int damage = amount - m_armor;
            if (m_damageHits == 0)
                m_damageHits = 1;
            m_damageTotal += damage;
            for (u32 i = 0; i < m_script->m_damageTriggerCount; i++)
            {
                Script_CritterDamageTrigger* trigger = &m_script->m_damageTriggers[i];
                bool fire = false;
                float v = 0.0f;
                switch (trigger->m_mode)
                {
                case 1:
                    if (!trigger->m_kind)
                        v = (float)damage / (float)GetMaxHitPoints() * 100.0f;
                    else
                        v = (float)m_damageTotal / (float)GetMaxHitPoints() * 100.0f;
                    break;
                case 0:
                    if (!trigger->m_kind)
                        v = (float)damage;
                    else
                        v = (float)m_damageTotal;
                    break;
                }
                switch (trigger->m_kind)
                {
                case 1:
                    fire = false;
                    if (trigger->m_count >= m_damageHits && v >= (float)trigger->m_value)
                        fire = true;
                    if (fire)
                    {
                        m_damageHits = 0;
                        m_damageTotal = 0;
                        fire = true;
                    }
                    break;
                case 0:
                    fire = v >= (float)trigger->m_value;
                    break;
                case 2:
                {
                    float before = 0.0f;
                    float after = 0.0f;
                    switch (trigger->m_mode)
                    {
                    case 0:
                        before = (float)GetHitPoints();
                        after = (float)GetHitPoints() - damage;
                        break;
                    case 1:
                        before = (float)GetHitPoints() / m_script->m_maxHitPoints * 100.0f;
                        after = (float)(GetHitPoints() - damage) / m_script->m_maxHitPoints * 100.0f;
                        break;
                    }
                    if (before >= (float)trigger->m_value && after < (float)trigger->m_value)
                        fire = true;
                    break;
                }
                }
                if (fire)
                    ExecuteActions(&trigger->m_actions);
            }
            int hp = GetHitPoints() - damage;
            if (hp < 0)
                hp = 0;
            else if (hp > GetMaxHitPoints())
                hp = GetMaxHitPoints();
            SetHitPoints(hp, 0);
        }
    }
    m_flags |= 4;
    if (info)
    {
        m_lastAttacker = 0;
        if (info->m_a.GetThing())
        {
            Player_Base* player = info->m_a.GetThing()->m_pPlayer;
            if (player && player->m_thing)
                m_lastAttacker = player->m_thing;
        }
    }
}

// FUNCTION: PMR 0x004962B0 // PSP: Thing_Critter::ProcessBlast(Script_Blast*, Vector*, float, Thing_Base*) // STANDIN: volatile z / mv local views
bool Thing_Critter::ProcessBlast(Script_Blast* blast, Vector* pos, float radius, Thing_Base* from)
{
    Vector* center = pos;
    BlastRange16 r;
    r.m_inner = blast->m_range->m_inner;
    r.m_outer = blast->m_range->m_outer;
    float in2 = r.m_inner * r.m_inner;
    float out2 = r.m_outer * r.m_outer;
    for (u32 i = 0; i < m_script->m_nodeCount; i++)
    {
        if (m_nodes[i].m_health <= 0.0f)
            continue;
        Vector nodePos;
        Vector local;
        if (m_script->m_hasSkeleton && m_anim.m_motion.m_script)
        {
            Script_CritterNode* node0 = &m_script->m_nodes[i];
            Script_CritterNode* volatile node = node0;
            u32 bone = node0->m_bone;
            Matrix* volatile mv;
            if (m_anim.m_motion.m_bones && bone < m_anim.m_motion.m_boneCount)
                mv = &m_anim.m_motion.m_bones->m_matrices[bone];
            else
                mv = 0;
            local.TransformOrientation(node->m_offset, *mv);
            Matrix* m = mv;
            nodePos.x = local.x + m->m[3][0];
            nodePos.y = local.y + m->m[3][1];
            nodePos.z = local.z + m->m[3][2];
        }
        else
        {
            Vector* offset = &m_script->m_nodes[i].m_offset;
            local.TransformOrientation(*offset, *GetMatrix());
            nodePos.x = local.x + GetMatrix()->m[3][0];
            nodePos.y = local.y + GetMatrix()->m[3][1];
            nodePos.z = local.z + GetMatrix()->m[3][2];
        }
        float d = center->DistanceSquared(nodePos);
        if (d < out2)
        {
            float f = 1.0f;
            if (d > in2)
                f = (r.m_outer - sqrtf(d)) / (r.m_outer - r.m_inner);
            Script_BlastDamage* damage = blast->m_damage;
            float force = damage->m_force / (1.0f / GetMass());
            CollisionLib::CollisionInfo info;
            info.m_b.m_pThing = 0;
            info.m_normal.x = nodePos.x - center->x;
            info.m_normal.y = nodePos.y - center->y;
            info.m_normal.z = nodePos.z - center->z;
            info.m_a.m_pThing = from;
            info.m_60 = m_script->m_nodes[i].m_id;
            int hp = m_nodes[i].m_hitPoints;
            if (hp > GetDamagePoints())
                m_nodes[i].m_hitPoints -= GetDamagePoints();
            else
            {
                if (hp > 0)
                    ExecuteActions(&m_script->m_nodes[i].m_actions);
                m_nodes[i].m_hitPoints = 0;
            }
            DynamicCollideImpact(&info, force, (int)(blast->m_damage->m_amount * f));
            return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x00496580 // PSP: Thing_Critter::GetNetPosition()
void Thing_Critter::GetNetPosition()
{
    u32 now = TimeGetTime();
    sbi::net::NetObject* remote = m_netInstance ? m_netInstance->m_remote : 0;
    const NetCritterData* data = remote ? (const NetCritterData*)remote->GetData() : 0;
    if (!m_netUpdated || !data)
        return;
    if (m_netData.m_time != data->m_time)
    {
        EngineProcesses_Network* processes = m_pEngineProcesses;
        u32 time = processes->m_pNetwork->m_connection->GetTime();
        if (time > data->m_time)
            m_netLatency = time - data->m_time;
    }
    u32 end = TimeGetTime() + (300 - m_netLatency);
    if (end < now + 200)
        end = now + 200;
    if (data->m_pos != m_netData.m_pos || data->m_vel != m_netData.m_vel)
    {
        Vector pos;
        pos = *(Vector*)GetMatrix()->m[3];
        Vector vel;
        vel = *GetVelocity();
        vel *= 0.001f;
        Vector newVel = data->m_vel.operator Vector();
        Vector newPos = data->m_pos.operator Vector();
        m_netPath.Set(&pos, &vel, now, &newPos, &newVel, end);
    }
    if (data->m_rot != m_netData.m_rot)
    {
        Quaternion rot = data->m_rot.operator Quaternion();
        m_netRotation.Start(m_rotation, now, rot, end);
    }
}

// FUNCTION: PMR 0x00496700 // PSP: Thing_Critter::Extrapolate(Vector&, Vector&, unsigned int)
void Thing_Critter::Extrapolate(Vector& pos, Vector& vel, u32 time)
{
    switch (selectedExtrapolator)
    {
    case 1:
        m_linearExtrapolator.Get(pos, vel, time);
        pos.y -= GetWorldCollisionRadius() + m_height;
        break;
    case 0:
    {
        CritterExtrapolatorCollision collision;
        EngineProcesses_Collisions* processes = m_pEngineProcesses;
        collision.m_collisions = processes->m_pCollisions;
        collision.m_radius = GetWorldCollisionRadius();
        m_positionExtrapolator.Get(pos, vel, time, &collision);
        pos.y -= GetWorldCollisionRadius() + m_height;
        break;
    }
    }
}

// FUNCTION: PMR 0x004967C0 // PSP: Thing_Critter::LaunchFuseEndEvent()
void Thing_Critter::LaunchFuseEndEvent()
{
    if (!TestFlag(13))
    {
        m_flags |= 0x2000;
        Script_Critter* script = m_script;
        u32 n = script->m_fuseEventCount;
        if (n > 0)
        {
            u32 index;
            if (!script->m_fuseEventByVariable)
            {
                index = RandomAdd_s32(0, n);
                script = m_script;
                n = script->m_fuseEventCount;
                if (index >= n)
                    index = 0;
            }
            else
                index = (int)m_variables[script->m_endEventVariable];
            if (index < n && script->m_fuseEvents[index])
            {
                EventSequence_InitData data;
                data.m_rotation = m_rotation;
                data.m_pos = *(Vector*)GetMatrix()->m[3];
                data.m_script = m_script->m_fuseEvents[index];
                data.m_player = m_pPlayer;
                data.m_58 = 0.0f;
                data.m_5c = 0.0f;
                data.m_velocity = *GetVelocity();
                data.m_flag = (m_thingFlags >> 27) & 1;
                data.m_team = m_team;
                data.m_4 = 0.0f;
                m_pThingManager->CreateThing(this, 0x129960A0, &data);
            }
        }
        ExecuteActions(&m_script->m_fuseActions);
    }
}

// FUNCTION: PMR 0x00498BC0 // PSP: Thing_Critter::WriteNetPosition()
void Thing_Critter::WriteNetPosition()
{
    u32 now = TimeGetTime();
    if (m_netSendNow || now - m_netSendTime > 150)
    {
        m_netSendTime = now;
        m_netSendNow = false;
        Vector vel;
        vel = *GetVelocity();
        vel *= 0.001f;
        UpdateExtrapolator(*(Vector*)GetMatrix()->m[3], vel, now);
        Vector predictedVel;
        Vector predictedPos;
        Extrapolate(predictedPos, predictedVel, now + 300);
        sbi::net::NetObject* remote = m_netInstance ? m_netInstance->m_remote : 0;
        NetCritterData* data = remote ? (NetCritterData*)remote->GetWriteData() : 0;
        EngineProcesses_Network* processes = m_pEngineProcesses;
        data->m_time = processes->m_pNetwork->m_connection->GetTime();
        data->m_pos.Set(predictedPos);
        data->m_vel.x = (s16)(predictedVel.x * 256.0f);
        data->m_vel.y = (s16)(predictedVel.y * 256.0f);
        data->m_vel.z = (s16)(predictedVel.z * 256.0f);
    }
}

// FUNCTION: PMR 0x004988B0 // PSP: Thing_Critter::FindValidState()
void Thing_Critter::FindValidState()
{
    bool done = false;
    if (!TestThingFlag(this, 27))
    {
        u32 n = m_script->m_stateCount;
        for (u32 i = 0; i < n && !done; i++)
        {
            if (EvaluateState(&m_script->m_states[i], &m_anim))
            {
                SetState(i);
                done = true;
            }
        }
    }
    else if (!m_netStateSent || m_step)
    {
        const bool& notEmpty = m_netStates.Count() > 0;
        if (notEmpty)
        {
            NetCritterEvent::StateData* e = m_netStates.m_head;
            ThingTarget t;
            t.m_found = (e->m_flags & 3) != 0;
            t.m_pThing = 0;
            t.m_pSelection = 0;
            t.m_pPos = 0;
            t.m_angle = 0.0f;
            t.m_value = 0.0f;
            switch (e->m_flags & 3)
            {
            case 1:
            {
                NetTrace("Received target pack ptr %i, %i, %i\n", e->m_script.m_pack, e->m_script.m_file, e->m_script.m_index);
                DataPack_PTR script;
                script.m_pack = e->m_script.m_pack;
                script.m_file = e->m_script.m_file;
                script.m_index = e->m_script.m_index;
                t.m_pSelection = (Script_TargetSelection*)script.GetPtr();
                EngineProcesses* processes = m_pThingManager->m_pEngineProcesses;
                EngineProcesses_Network* network = processes;
                NetInstance* instance = network->GetNetwork()->GetInstance(e->m_target);
                t.m_pThing = instance ? instance->m_source->GetThing(instance) : 0;
                if (!t.m_pSelection)
                {
                    NetTrace("Thing_Critter: unable to look up a serialized script\n");
                    t.m_found = 0;
                }
                else if (t.m_pThing)
                {
                    t.m_pPos = (Vector*)t.m_pThing->GetTransform()->m[3];
                    t.m_angle = AngleToTarget(GetMatrix(), t.m_pPos);
                    t.m_value = ((Vector*)GetMatrix()->m[3])->DistanceSquared(*t.m_pPos);
                }
                else
                    EvaluateTarget(t.m_pSelection, 0, &t, true);
                if ((e->m_flags & 4) && t.m_pSelection && t.m_pSelection->m_usePerch)
                {
                    t.m_perch.m_index = e->m_14;
                    t.m_perch.m_16 = (e->m_flags >> 3) & 1;
                }
                else
                {
                    t.m_perch.m_index = 0;
                    t.m_perch.m_16 = 0;
                }
                break;
            }
            case 2:
            {
                int id = e->m_10;
                m_navPointId = id;
                EngineProcesses_NavPoints* processes = m_pEngineProcesses;
                AINavPoint* navPoint = processes->m_pNavPoints->GetNavPoint(id);
                m_navPoint = navPoint;
                if (!navPoint)
                {
                    NetTrace("Critter: unable to look up nav point to follow\n");
                    t.m_found = 0;
                }
                else
                {
                    NetTrace("Critter %i following navpoint %i\n");
                    ThingTarget s;
                    s.m_pPos = &navPoint->m_pos;
                    s.m_found = 1;
                    s.m_angle = 0.0f;
                    s.m_value = 0.0f;
                    s.m_pSelection = &g_NavPointTargetScript;
                    s.m_pThing = 0;
                    EvaluateTarget(&g_NavPointTargetScript, &s, &t, true);
                }
                break;
            }
            }
            m_netStates.Read(&m_netState, 1);
            NetTrace("Received critter %i state update to %i, target mode %i, target key %i, perch %i\n");
            if (!m_netStateSent)
                m_netStateSent = true;
            m_anim.m_target = t;
            SetState(m_netState.m_state);
        }
    }
}

// FUNCTION: PMR 0x00498CD0 // PSP: Thing_Critter::OnNetEvent(int, const void*)
void Thing_Critter::OnNetEvent(int event, const void* data)
{
    const NetCritterEvent::Event* e = (const NetCritterEvent::Event*)data;
    switch (e->m_type) {
    case NetCritterEvent::STATE:
        if (m_netStates.Count() == m_netStates.m_capacity - 1) {
            NetTrace("Critter state queue is full, discarding oldest state\n");
            NetCritterEvent::StateData dropped;
            m_netStates.Read(&dropped, 1);
        }
        m_netStates.Write(&e->m_state, 1);
        if (!m_netStateSent)
            FindValidState();
        break;
    case NetCritterEvent::RELEASE:
        NetTrace("Received critter release key %i\n");
        m_releaseTime = TimeGetTime() + 5000;
        break;
    default:
        DebugPrintf("Thing_Critter: unknown net event type %i\n", e->m_type);
        break;
    }
}

// FUNCTION: PMR 0x0049BC30 // PSP: Thing_Critter::WriteNetUpdate()
void Thing_Critter::WriteNetUpdate()
{
    bool send = false;
    NetCritterEvent::StateData state;
    memset(&state, 0, sizeof(state));
    state.m_state = m_stateIndex;
    if (m_anim.m_target.m_found)
    {
        if (m_anim.m_target.m_pSelection == &g_NavPointTargetScript)
        {
            if (m_navPoint)
            {
                state.m_flags |= 2;
                state.m_10 = m_navPointId;
            }
        }
        else
        {
            int key;
            if (m_anim.m_target.m_pThing)
                key = NetKey(m_anim.m_target.m_pThing->m_netInstance);
            else
                key = -1;
            DataPack_PTR selection(m_anim.m_target.m_pSelection);
            if (selection.m_index != -1)
            {
                NetScriptRef script;
                memset(&script, 0, sizeof(script));
                script.m_index = selection.m_index;
                script.m_pack = selection.m_pack;
                script.m_file = selection.m_file;
                state.m_target = key;
                state.m_flags |= 1;
                state.m_script = script;
            }
        }
        if (m_anim.m_target.m_pSelection->m_usePerch)
        {
            state.m_14 = m_anim.m_target.m_perch.m_index;
            state.m_flags |= 4;
            if (m_anim.m_target.m_perch.m_16)
                state.m_flags |= 8;
            else
                state.m_flags &= ~8;
        }
    }
    else
        send = true;
    if (!m_netStateSent || !(state == m_netState))
    {
        send = true;
        m_netSendNow = true;
        m_netState = state;
        NetCritterEvent::Event e;
        e.m_key = NetKey(m_netInstance);
        e.m_type = NetCritterEvent::STATE;
        e.m_state = state;
        sbi::net::ClientSet to;
        to.m_0 = 0;
        to.m_4 = 0;
        e.Send(NetMessage(m_netInstance), to);
    }
    m_netStateSent = true;
    if (send)
        WriteNetPosition();
}

// FUNCTION: PMR 0x0049BE20 // PSP: Thing_Critter::Release_Internal()
void Thing_Critter::Release_Internal()
{
    if (!ThingFlag27(this) && m_netInstance)
    {
        WriteNetUpdate();
        SendNetEvent(m_netInstance, NetCritterEvent::RELEASE, m_netInstance->m_key);
    }
    m_releaseTime = 0;
    if (m_script)
    {
        Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_124);
        Singleton<sbi::DistributedInterval>::pSingleton->DeleteObject(m_interval);
        m_script->m_users--;
        m_anim.m_motion.Release();
        if (m_soundSequence)
        {
            Thing_SoundSequence_Stop(m_pThingManager, m_soundSequence);
            m_soundSequence = 0;
        }
        m_script = 0;
    }
}

// FUNCTION: PMR 0x0049BEF0 // PSP: Thing_Critter::Move_Internal(char)
void Thing_Critter::Move_Internal(char first)
{
    if (ThingFlag27(this) && m_netInstance)
        GetNetPosition();
    if (!first && (!ThingFlag27(this) || m_state))
        DoMove_Internal();
    if (m_netInstance && !ThingFlag27(this))
        WriteNetUpdate();
    m_netUpdated = false;
}

// FUNCTION: PMR 0x0049BF50 // PSP: Thing_Critter::SlaveMove_Internal(Matrix*, Vector*, PosDataCache*)
void Thing_Critter::SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c)
{
    char paused = m_pThingManager->m_paused;
    if (ThingFlag27(this) && !m_state)
    {
    }
    else if (!ThingFlag18(this))
    {
        UpdateHeading();
        c->m_rotation = m_rotation;
        c->m_matrix = *GetMatrix();
        Vector* velocity = GetVelocity();
        c->m_velocity = *velocity;
        c->m_rotation = m_rotation;
        c->m_matrix = *GetMatrix();
        c->m_velocity = *GetVelocity();
        SlaveTransform(m);
        velocity = GetVelocity();
        *velocity = *v;
        if (!paused)
            DoMove_Internal();
        MoveSlaves();
        m_slaveMatrix = *GetMatrix();
        m_rotation = c->m_rotation;
        Matrix* matrix = GetMatrix();
        *matrix = c->m_matrix;
        velocity = GetVelocity();
        *velocity = c->m_velocity;
    }
    else if (!paused)
        DoMove_Internal();
    if (m_netInstance && !ThingFlag27(this))
        WriteNetUpdate();
    m_netUpdated = false;
}

// FUNCTION: PMR 0x0049C0A0
bool GhostKartRotation::operator!=(const GhostKartRotation& o) const
{
    return !(*this == o);
}

// FUNCTION: PMR 0x0049C0F0
bool NetCritterEvent::StateData::operator==(const StateData& o) const
{
    bool r = false;
    if (m_state == o.m_state)
    {
        u8 flags = m_flags;
        if ((u8)(flags | 8) == (u8)(o.m_flags | 8))
        {
            r = true;
            switch (flags & 3)
            {
            case 1:
                r = m_target == o.m_target && memcmp(&m_script, &o.m_script, sizeof(m_script)) == 0;
                break;
            case 2:
                r = m_10 == o.m_10;
                break;
            }
            if (r && (flags & 4))
                r = m_14 == o.m_14;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0049C170
void CritterLinearExtrapolator::Get(Vector& pos, Vector& vel, int time)
{
    vel.w = 1.0f;
    pos.w = 1.0f;
    vel = m_vel;
    pos = m_pos;
    pos.ScaleAdd(m_pos, m_vel, (float)(time - m_time));
}

// FUNCTION: PMR 0x0049C210
void CritterPositionExtrapolator::Get(Vector& pos, Vector& vel, u32 time, CritterExtrapolatorCollision* collision)
{
    vel.w = 1.0f;
    pos.w = 1.0f;
    vel = m_vel;
    pos = m_pos;
    Vector end;
    end = m_pos;
    float t = (float)(time - m_time);
    if (t > 1000.0f)
        t = 1000.0f;
    while (t > 30.0f) {
        vel.ScaleAdd(m_accel, 30.0f);
        end.ScaleAdd(vel, 30.0f);
        t -= 30.0f;
    }
    vel.ScaleAdd(m_accel, t);
    end.ScaleAdd(vel, t);
    Vector move;
    move.Sub(end, m_pos);
    u32 i = 0;
    float done = 0.0f;
    do {
        float step = 1.0f - done;
        CollisionLib::CollisionInfo info;
        bool hit = collision->m_collisions->SphereHitsTerrain(&pos, &move, collision->m_radius, &step, &info);
        pos.ScaleAdd(move, step);
        if (hit) {
            Vector normal;
            normal = info.m_normal;
            pos.ScaleAdd(normal, 0.01f);
            move.Flatten(normal);
        }
        if (i++ > 6)
            done = 1.0f;
        done += step;
    } while (done < 1.0f);
}

// FUNCTION: PMR 0x0049C1C0 sym=??$CircularBufferCopy@UStateData@NetCritterEvent@@@sbi@@YAXPAUStateData@NetCritterEvent@@0PBU12@@Z
// FUNCTION: PMR 0x0049C470 sym=?Read@?$CircularBuffer@UStateData@NetCritterEvent@@$04@sbi@@QAEIPAUStateData@NetCritterEvent@@I@Z
// FUNCTION: PMR 0x0049C560 sym=?Write@?$CircularBuffer@UStateData@NetCritterEvent@@$04@sbi@@QAEIPBUStateData@NetCritterEvent@@I@Z
// FUNCTION: PMR 0x0049C3E0 sym=??4ThingTarget@@QAEAAV0@ABV0@@Z
