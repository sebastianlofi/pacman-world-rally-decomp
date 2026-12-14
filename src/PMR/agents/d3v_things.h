#ifndef D3V_THINGS_H
#define D3V_THINGS_H
#include "d2c_things.h"
#include "pmr/KartLayout.h"

enum CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT { KARTEFFECT_NONE };
struct Script_PMR_Kart;
struct Script_Cr_Action;

#include "pmr/NetSource.h"
#include "pmr/NetCritterEvent.h"
#include "pmr/CircularBuffer.h"

#include "pmr/ThingSource_Base.h"

class __declspec(align(16)) QuaternionIdentity : public Quaternion
{
public:
    QuaternionIdentity() { Identity(); }
};

class ThingSource_Item : public ThingSource_Base, public sbi::net::MessageSlot
{
public:
    virtual void Destroy();
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
    void Init(struct EngineProcesses* processes);
    void NetInit();
    void NetDestroy();
    NetSignalConnection m_connection;
};

class BoneController
{
public:
    virtual bool Apply(Matrix& m) = 0;
    virtual char EffectsBone(u32 bone);
    u32 m_4;
    u32 m_bone;
};
class SuspensionBoneController : public BoneController
{
public:
    SuspensionBoneController() { m_axis = 0; m_amount = 0; }
    virtual bool Apply(Matrix& m);
    const Vector* m_axis;
    int m_amount;
    u8 pad14[0x28 - 0x14];
    void* m_28;
    u8 pad2c[0x44 - 0x2C];
};
namespace Gfx { struct AnimNode; struct AnimNodeEx; }
class LocalBoneController
{
public:
#if defined(_MSC_VER)
    virtual void Apply(Gfx::AnimNode& node) = 0;
    virtual void Apply(Gfx::AnimNodeEx& node) = 0;
#else
    virtual void Apply(Gfx::AnimNodeEx& node) = 0;
    virtual void Apply(Gfx::AnimNode& node) = 0;
#endif
    u32 m_4;
    u32 m_bone;
};
class WheelBoneController : public LocalBoneController
{
public:
    WheelBoneController() { m_14 = 0; m_18 = 0; }
#if defined(_MSC_VER)
    virtual void Apply(Gfx::AnimNode& node);
    virtual void Apply(Gfx::AnimNodeEx& node);
#else
    virtual void Apply(Gfx::AnimNodeEx& node);
    virtual void Apply(Gfx::AnimNode& node);
#endif
    u8 padc[0x14 - 0xC];
    int m_14;
    int m_18;
};
class AimingNodeController : public BoneController
{
public:
    virtual bool Apply(Matrix& m);
#if defined(_MSC_VER)
    u8 padc[0x50 - 0xC];
#else
    u8 padc[0x30 - 0xC];
    Vector m_target;
    void* m_range;
    u8 pad44[0x50 - 0x44];
#endif
};
struct WheelState
{
    WheelBoneController m_wheel;
    SuspensionBoneController m_suspension;
};

#if defined(_MSC_VER)
struct KartRecord { int m_0; int m_4; int m_8; int m_c; KartRecord() : m_0(0), m_4(0), m_c(0) {} };
#else
struct KartRecord { void* m_0; void* m_4; int m_8; int m_c; KartRecord() : m_0(0), m_4(0), m_c(0) {} };
#endif
struct ThingXform { int m_0; QuaternionIdentity m_10; QuaternionIdentity m_20; ThingXform() : m_0(0) {} };
struct ThingXformPair { QuaternionIdentity m_0; QuaternionIdentity m_10; int m_20; int m_24; int m_28; ThingXformPair() : m_20(0), m_24(0), m_28(0) {} };
struct ThingXform3
{
    int m_0; int m_4; u8 pad8[0x18]; QuaternionIdentity m_20; QuaternionIdentity m_30; QuaternionIdentity m_40; u8 pad50[0x30];
    ThingXform3() : m_0(0), m_4(1) {}
    // a cubic Bezier segment between two timed points (position and velocity each)
    void Set(const Vector* p0, const Vector* v0, u32 t0, const Vector* p1, const Vector* v1, u32 t1);
};
class ThingTransform
{
public:
    ThingTransform() { Reset(); }
    void Reset();
    void Start(const Quaternion& from, u32 start, const Quaternion& to, u32 end);
    int m_0;
    int m_4;
    u32 m_8[2];
    Vector_Base m_rotation;
    u32 m_20[4];
    Vector m_position;
};

class Thing_PMR_Kart_Base : public Thing_Base
{
public:
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void SetPlayer(Player_Base* player);
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual char GetPerchPosition(Thing_Base* thing, PerchData* data, short a) { return false; }
    virtual char GetPerchPositionByIndex(Thing_Base* thing, PerchData* data, short a, short b);
    virtual void DamagePerch(Thing_Base* thing, u32 a, u32 b);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual void PreMove_Internal(char a);
    virtual void ChangeScript(Script_PMR_Kart* script) {}
    virtual void SetKartEffect(Thing_Base* from, CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT effect, void* data) {}
    virtual char GetMassClassification();
    virtual char GetIsInTurbo() { return false; }
    virtual char GetIsInvincible() { return false; }
    virtual short GetCurrentMotionState();
    virtual bool IsOriginalKart() = 0;
    virtual bool IsGhost() = 0;
    virtual bool IsPacMachine() = 0;
    u8 pad130[PMR_KPAD(0x130, 0x138)];
    Script_PMR_Kart* m_script;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_motion;
    s16 m_motionState;
    u8 pad352[PMR_KPAD(0x352, 0x480)];
};

class Thing_PMR_Kart : public Thing_PMR_Kart_Base, public sbi::net::NetObjectUpdateSlot
{
public:
#if defined(_MSC_VER)
    virtual void* GetCollisionProperties(Matrix* m);
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m);
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual void SetPlayer(Player_Base* player);
#else
    inline virtual void* GetCollisionProperties(Matrix* m);
    inline virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m);
    inline virtual Matrix* GetBoneMatrix(u32 bone);
    inline virtual void SetPlayer(Player_Base* player);
#endif
    virtual u32 GetWorldTileType();
    virtual short GetThingShape(Thing_Base* other);
    virtual void GetCameraOrientationInfo(u32 index, CameraOrientationInfo* info);
    virtual void SetHitPoints(int hp, Thing_Base* from);
    virtual float GetMass();
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    virtual Script_SurfaceScript* GetSurfaceScript();
    virtual void* GetOrientedCollision();
    virtual float CollideWithRay(Vector* a, Vector* b, float t, CollisionLib::CollisionInfo* info);
    virtual float CollideWithSphere(Vector* a, float ra, Vector* b, float rb, CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual bool ProcessBlast(Script_Blast* blast, Vector* pos, float r, Thing_Base* from);
    virtual char Process_ThingPickup(Thing_Base* thing);
    virtual AINavPoint* GetNearestNavPoint();
    virtual void DynamicRotation(float t);
    virtual char GetPerchPosition(Thing_Base* thing, PerchData* data, short a);
    virtual bool AccountForVelocityInDOM() { return true; }
    virtual bool ValidateTarget(Script_TargetType* t, ThingTargetData* d, Script_TargetSelection* s, ThingTarget* tt,
                                float* a, float* b);
    virtual void* GetStartingPlayerCamera();
    virtual bool DynamicMove(float t, u32 a, char b);
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max);
    virtual void GetInterfaceInfo_Internal(ThingInterfaceInfo* info);
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);
    virtual char Draw_Internal();
    virtual void ChangeScript(Script_PMR_Kart* script);
    virtual void SetKartEffect(Thing_Base* from, CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT effect, void* data);
    virtual char GetMassClassification();
    virtual char GetIsInTurbo();
    virtual char GetIsInvincible();
    virtual bool IsOriginalKart();
    virtual bool IsGhost();
    virtual bool IsPacMachine();
    virtual void GetTargetPosition(Vector* out);
    virtual void OnUpdate(int a, int b);                       // sbi::net::NetObjectUpdateSlot
    virtual void OnNetDataChange();                            // NetInstantiable
    virtual void OnNetEvent(int event, const void* data);
    virtual void OnNetInstanceDestroy(NetInstance* instance);
    u8 pad484[PMR_KPAD(0x484, 0x560)];
    KartRecord m_record560;
    KartRecord m_record570;
    KartRecord m_record580;
    KartRecord m_record590;
    u8 pad5a0[0x5C0 - 0x5A0];
    WheelState m_wheels[8];
    u8 pad8c0[0x8D8 - 0x8C0];
    int m_turboTimer;
    u8 pad8dc[PMR_KPAD(0x8DC, 0xA00)];
    u32 m_invincibleTimer;
    u8 pada04[PMR_KPAD(0xA04, 0xD98)];
    NetSignalConnection m_connection;
    u8 padda4[PMR_KPAD(0xDA4, 0xDB0)];
    ThingXform m_xformDB0;
    u8 padde0[0x10];
    ThingXform m_xformDF0;
    u8 pade20[PMR_KPAD(0xE20, 0xF30)];
    ThingXform3 m_xformF30;
    ThingTransform m_transform;
    u8 padff0[0x1090 - 0xFF0];
    ThingXformPair m_xform1090;
    u8 pad10c0[PMR_KPAD(0x10C0, 0x10F0)];
};

class PerchData
{
public:
    Vector m_pos;
    __w64 unsigned int m_10;
    u16 m_index;
    u8 m_16;
    u8 m_17;
    u32 m_18;
    u32 m_1c;
};
class ThingTarget
{
public:
    u8 m_found;
    u8 m_1[3];
    Script_TargetSelection* m_pSelection;
    Thing_Base* m_pThing;
    Vector* m_pPos;
    float m_angle;
    float m_value;
    u32 m_18;
    u32 m_1c;
    PerchData m_perch;
};

struct Critter_StateData
{
    ThingTarget m_target;
    Motion m_motion;
    u8 pad140[0x150 - 0x140];
    AimingNodeController m_aiming[2];
};
struct Script_Critter;
struct Critter_StateData;
struct Script_Cr_State;
struct Script_Cr_Step;
struct Script_Cr_Action_ARRAY;
struct Script_Code_Variable;
struct Script_CritterVariable_Operator_ARRAY;
struct Script_Critter_ValueCompare;
struct Script_CritterTrigger_SlavesChildrenRemaining;
struct Script_CritterTriggers;
struct Script_CritterVariable_TacVariable;
struct CritterNode { int m_hitPoints; float m_health; };

struct CritterExtrapolatorCollision;
// The last update moved on in a straight line.
struct CritterLinearExtrapolator
{
    int m_time;
    Vector m_pos;
    Vector m_vel;
    CritterLinearExtrapolator() : m_time(0) { m_pos.Zero(); m_vel.Zero(); }
    void Get(Vector& pos, Vector& vel, int time);
};
// The last update moved on under an acceleration (30 ms steps, at most a second), then swept against the terrain.
struct CritterPositionExtrapolator
{
    u32 m_time;
    Vector m_pos;
    Vector m_vel;
    Vector m_accel;
    CritterPositionExtrapolator() : m_time(0) { m_pos.Zero(); m_vel.Zero(); }
    void Get(Vector& pos, Vector& vel, u32 time, CritterExtrapolatorCollision* collision);
};

class Thing_Critter : public Thing_Base, public sbi::net::NetObjectUpdateSlot
{
public:
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void* GetCollisionProperties(Matrix* m);
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m);
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual Thing_Base* FindSlaveByType(u32 type);
    virtual void SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip);
    virtual char CanSlavesBeRemovedForPerformanceOptimization();
    virtual u32 GetWorldTileType() { return 10; }
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() { return 0; }
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void ChangeTeam(u8 team);
    virtual char GetIsInAir();
    virtual float GetMass();
    virtual Script_SurfaceScript* GetSurfaceScript();
    virtual float CollideWithSphere(Vector* a, float ra, Vector* b, float rb, CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual bool ProcessBlast(Script_Blast* blast, Vector* pos, float r, Thing_Base* from);
    virtual bool AccountForVelocityInDOM() { return true; }
    virtual bool ValidateTarget(Script_TargetType* t, ThingTargetData* d, Script_TargetSelection* s, ThingTarget* tt,
                                float* a, float* b);
    virtual void SetTarget(Thing_Base* target, TACScript_A_SetTargetElement_Array_ARRAY* list);
    virtual Thing_Base* GetProjectileTarget(u32 index);
    virtual void ResetTargetingScript();
    virtual void SetTargetingScript(const Script_TargetInfo* info);
    virtual const Script_TargetInfo* GetTargetingScript() const;
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual char Draw_Internal();
    virtual float GetGravity();
    virtual void SetGravity(float g);
    virtual float GetSpeed();
    virtual float GetRotationMax();
    virtual float GetRotationSpeed();
    virtual int GetRotationType();
    virtual int GetArmor();
    virtual float GetWorldCollisionRadius();
    virtual Vector* GetScale();
    virtual float GetSpeedAcceleration();
    virtual float GetSpeedMax();
    virtual float GetRotationSpeedAcceleration();
    virtual float GetRotationSpeedMax();
    virtual Thing_Base* GetLastAttacker();
    virtual Thing_Base* GetCodeAssignedTarget();
    virtual int GetFuse();
    virtual float GetMotionFPS();
    virtual int GetInAirDuration();
    virtual int GetOnGroundDuration();
    virtual int GetStuckDuration();
    virtual float GetVariable(u32 index);
    virtual u8 GetPhysicalAlignmentType();
    virtual bool ExecuteAction_Internal(Script_Cr_Action* action) { return false; }
    virtual void OnUpdate(int a, int b);               // sbi::net::NetObjectUpdateSlot
    virtual void OnNetDataChange();                    // NetInstantiable
    virtual void OnNetEvent(int event, const void* data);
    Vector* GetStartingPoint();
    u8 TestConditionStat(float a, float b, u8 op);
    void UpdateExtrapolator(const Vector& pos, const Vector& vel, u32 time);
    void LaunchEndEvent();
    void MotionStateInit(Script_Motion* motion);
    void ChangeVariableStat(u32 index, float base, float range, u8 op);
    void ChangeConditionStat(float* stat, float base, float range, u8 op);
    void SetCritterOffscreenState(char offscreen);
    float CritterVariable_GetCodeVariable(Script_Code_Variable* variable);
    float CritterVariable_GetOperatorControlledValue(Script_CritterVariable_Operator_ARRAY* ops);
    float CritterVariable_GetTacVariable(Script_CritterVariable_TacVariable* variable);
    bool HitsTerrainAndObjects(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* info, char* slide);
    void SetState(u32 index);
    u8 EvaluateTarget(Script_TargetSelection* selection, ThingTarget* target, ThingTarget* out, char store);
    bool EvaluateState(Script_Cr_State* state, Critter_StateData* data);
    u8 Evaluate_ValueCompare(Script_Critter_ValueCompare* compare);
    u8 Evaluate_SlavesChildrenRemaining(Script_CritterTrigger_SlavesChildrenRemaining* trigger);
    void ExecuteActions(Script_Cr_Action_ARRAY* actions);
    void EvaluateTrigger(Script_CritterTriggers* trigger);
    void LaunchFuseEndEvent();
    void GetNetPosition();
    void FindValidState();
    void WriteNetPosition();
    void UpdateHeading();
    void Extrapolate(Vector& pos, Vector& vel, u32 time);
    void DoMove_Internal();
    void WriteNetUpdate();
    bool TestFlag(int bit) const { return ((m_flags >> bit) & 1) != 0; }

    u8 pad134[0x140 - 0x134];
    Vector m_startingPoint;
    u8 pad150[0x170 - 0x150];
    Critter_StateData m_anim;
    AINavPoint* m_path[28];
    u16 m_3d0;
    u16 m_3d2;
    u8 pad3d4[0x3E0 - 0x3D4];
    Script_Cr_State* m_state;
    Script_Cr_Step* m_step;
    u32 m_stepIndex;
    u32 m_3ec;
    u32 m_3f0;
    u32 m_3f4;
    u32 m_3f8;
    u32 m_3fc;
    int m_400;
    u8 m_404;
    u8 m_stateIndex;
    u8 m_406;
    u8 m_407;
    u32 m_motionIndex;
    int m_motionDelay;
    Thing_Base* m_soundSequence;
    u8 pad414[0x420 - 0x414];
    CritterNode m_nodes[16];
    float m_variables[10];
    Script_Critter* m_script;
    int m_armor;
    union
    {
        u32 m_flags;
        struct { u8 m_inAir : 1; };
    };
    int m_rotationType;
    int m_onGroundDuration;
    int m_inAirDuration;
    int m_stuckDuration;
    int m_fuse;
    u32 m_4e8;
    int m_damageHits;
    u32 m_damageTotal;
    float m_speedAcceleration;
    float m_speedMax;
    float m_rotationSpeedAcceleration;
    float m_rotationSpeedMax;
    float m_speed;
    u8 pad508[0x50C - 0x508];
    float m_rotationSpeed;
    u8 pad510[0x514 - 0x510];
    float m_rotationMax;
    Thing_Base* m_lastAttacker;
    u8 pad51c[0x520 - 0x51C];
    u8 m_physicalAlignmentType;
    float m_height;
    u8 pad528[0x540 - 0x528];
    float m_gravity;
    float m_worldCollisionRadius;
    u32 m_548;
    u32 m_collisionMask;
    u8 pad550[0x558 - 0x550];
    float m_motionFPS;
    u8 pad55c[0x560 - 0x55C];
    Vector m_scale;
    u8 pad570[0x58C - 0x570];
    float m_minRadius;
    s16 m_targetMode;
    Thing_Base* m_codeAssignedTarget;
    u8 pad598[0x5A0 - 0x598];
    AINavPoint* m_navPoint;
    int m_navPointId;
    u32 m_interval;
    bool m_netUpdated;
    NetSignalConnection m_connection;
    u8 pad5bc[0x5C0 - 0x5BC];
    CritterLinearExtrapolator m_linearExtrapolator;
    CritterPositionExtrapolator m_positionExtrapolator;
    ThingXformPair m_xform630;
    ThingXform3 m_netPath;
    ThingTransform m_netRotation;
    u32 m_netSendTime;
    u32 m_netLatency;
    bool m_netSendNow;
    NetCritterData m_netData;
    sbi::CircularBuffer<NetCritterEvent::StateData, 5> m_netStates;
    NetCritterEvent::StateData m_netState;
    bool m_netStateSent;
    u32 m_releaseTime;
    u8 m_808;
    bool m_hasTargetInfo;
    const Script_TargetInfo* m_targetInfo;
};

class Thing_PMR_Critter : public Thing_Critter
{
public:
    virtual bool ExecuteAction_Internal(Script_Cr_Action* action);
};

#if !defined(_MSC_VER)
#include "pmr/CritterLayout.h"
static_assert(sizeof(Thing_Critter) == PMR_SIZEOF_Thing_Critter, "Thing_Critter: size differs from pmr/CritterLayout.h");
PMR_COFFSET(Thing_Critter, m_anim, 0x170)
PMR_COFFSET(Thing_Critter, m_anim.m_motion, 0x1B0)
PMR_COFFSET(Thing_Critter, m_anim.m_aiming, 0x2C0)
PMR_COFFSET(Thing_Critter, m_path, 0x360)
PMR_COFFSET(Thing_Critter, m_state, 0x3E0)
PMR_COFFSET(Thing_Critter, m_script, 0x4C8)
PMR_COFFSET(Thing_Critter, m_codeAssignedTarget, 0x594)
PMR_COFFSET(Thing_Critter, m_navPoint, 0x5A0)
PMR_COFFSET(Thing_Critter, m_netStates, 0x748)
PMR_COFFSET(Thing_Critter, m_releaseTime, 0x804)
#endif

#endif
