#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Vector.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

#define PMR_V1(n) virtual void n();
#define PMR_V2(n) PMR_V1(n##0) PMR_V1(n##1)
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V8(n) PMR_V4(n##0) PMR_V4(n##1)

#if defined(_MSC_VER)
class Matrix { public: Vector m_x, m_y, m_z, m_pos; };
#else
class alignas(16) Matrix { public: Vector m_x, m_y, m_z, m_pos; };
#endif
class Player_Base;
class PlayerCamera;
class PMRKartCamera { public: static PMRKartCamera* GetInactiveObject(); };
class Script_Slave_ARRAY;
class Script_SurfaceScript;
namespace CollisionLib { class CollisionNode { public: u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; u8 m_enabled; }; class CollisionInfo; }
enum CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT { KARTEFFECT_NONE };
struct ThingType { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_typeHash; };

class Motion
{
public:
    void SetPlayer(Player_Base* player);
    void InitAllSlavesByValue(class Thing_Base* thing, Script_Slave_ARRAY* slaves, u8 mode, float value);
};

class Thing_Base
{
public:
#if defined(_MSC_VER)
    virtual u32 GetDOMMask();
    PMR_V1(GetDOMPosRadius)
    virtual Matrix* GetMatrix();
    PMR_V2(s3)
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** matrix);
    PMR_V1(ShouldCollide)
    virtual Matrix* GetBoneMatrix(u32 bone);
    PMR_V2(s8) PMR_V4(s10)
    virtual void SetPlayer(Player_Base* player);
    PMR_V4(s15) PMR_V1(s19)
#if defined(_WIN64)
    virtual void InvalidateRange(long long from, long long to);
#else
    virtual void InvalidateRange(long from, long to);
#endif
    PMR_V1(s21)
    virtual short GetThingShape(Thing_Base* other);
    PMR_V4(s23) PMR_V2(s27) PMR_V1(s29)
    virtual int GetHitPoints();
    virtual void SetHitPoints(int hitPoints, Thing_Base* from);
    PMR_V4(s32)
    virtual float GetMass();
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    PMR_V2(s38)
    virtual Script_SurfaceScript* GetSurfaceScript();
    PMR_V8(s41) PMR_V4(s49) PMR_V2(s53) PMR_V1(s55)
    virtual void DamagePerch(Thing_Base* from, u32 perchType, u32 damage);
    PMR_V4(s57) PMR_V1(s61)
    virtual void* GetStartingPlayerCamera();
    PMR_V8(s63) PMR_V2(s71)
    virtual u32 GetSlaveArrays_Internal(Thing_Base** slaves, u32 max);
    PMR_V8(s74)
    virtual void SetKartEffect(Thing_Base* from, CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT effect, void* data);
    virtual char GetMassClassification();
    PMR_V2(s84) PMR_V1(s86)
    virtual bool IsOriginalKart();
    PMR_V2(s88)
    virtual void GetTargetPosition(Vector* out);
#else
    virtual u32 GetDOMMask();
    PMR_V1(GetDOMPosRadius)
    virtual Matrix* GetMatrix();
    PMR_V2(s3)
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** matrix);
    PMR_V1(ShouldCollide)
    virtual Matrix* GetBoneMatrix(u32 bone);
    PMR_V1(s8)
    virtual ~Thing_Base();
    PMR_V4(s10) PMR_V1(s13)
    virtual void SetPlayer(Player_Base* player);
    PMR_V2(s15) PMR_V1(s17)
    virtual u32 GetWorldTileType();
    PMR_V1(s19)
#if defined(_WIN64)
    virtual void InvalidateRange(long long from, long long to);
#else
    virtual void InvalidateRange(long from, long to);
#endif
    PMR_V1(s21)
    virtual short GetThingShape(Thing_Base* other);
    PMR_V4(s23) PMR_V2(s27) PMR_V1(s29)
    virtual int GetHitPoints();
    virtual void SetHitPoints(int hitPoints, Thing_Base* from);
    PMR_V4(s32)
    virtual float GetMass();
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    PMR_V2(s38)
    virtual Script_SurfaceScript* GetSurfaceScript();
    PMR_V8(s41) PMR_V4(s49) PMR_V2(s53) PMR_V1(s55)
    virtual void DamagePerch(Thing_Base* from, u32 perchType, u32 damage);
    PMR_V4(s57) PMR_V1(s61)
    virtual void* GetStartingPlayerCamera();
    PMR_V8(s63) PMR_V2(s71)
    virtual u32 GetSlaveArrays_Internal(Thing_Base** slaves, u32 max);
    PMR_V4(s74) PMR_V2(s78) PMR_V1(s80)
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    PMR_V1(s81)
    virtual void SetKartEffect(Thing_Base* from, CRITTER_ACTION_DAMAGE_TARGET_PMR_KARTEFFECT effect, void* data);
    virtual char GetMassClassification();
    PMR_V2(s84) PMR_V1(s86)
    virtual bool IsOriginalKart();
    PMR_V2(s88)
    virtual void GetTargetPosition(Vector* out);
#endif

    void Release();
    u8 m_4[PMR_KPAD(0x4, 0x10)];
    ThingType* m_type;
    u8 m_14[PMR_KPAD(0x14, 0x28)];
    Player_Base* m_player;
    u8 m_2c[0x4A - 0x2C];
    short m_shape;
};

struct KartPhysics { u8 pad0[4]; float m_mass; };
struct KartPhysicsRef { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; KartPhysics* m_physics; };
struct KartSurfaceInfo { u8 pad0[0xC]; u8 m_useMatrix; u8 padd[PMR_VIEW_SIZE(0x2C - 0xD, 0x40 - 0xD)]; Script_SurfaceScript* m_surface; };
struct KartSurfaceRef { char m_massClass; u8 pad1[PMR_VIEW_SIZE(3, 0x7)]; KartSurfaceInfo** m_info; };
struct Script_PMR_Kart
{
    u8 pad0[8];
    short m_motionStates[0x2B];
    u8 pad_[PMR_KSCRIPT(0xB4) - PMR_KSCRIPT(0x5E)];
    KartPhysicsRef* m_b4;
    KartSurfaceRef* m_b8;
};
struct KartPerch { Thing_Base* m_thing; u32 m_type; };
struct KartBone { Matrix* m_matrices; };

class Thing_PMR_Kart_Base : public Thing_Base
{
public:
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id);
#endif
#if defined(_WIN64)
    virtual void InvalidateRange(long long from, long long to);
#else
    virtual void InvalidateRange(long from, long to);
#endif
    virtual void DamagePerch(Thing_Base* from, u32 perchType, u32 damage);
    void SetPlayer(Player_Base* player);
    u8 m_4c[PMR_KPAD(0x4C, 0x134)];
    struct { u32 lo : 29; u32 m_wheelOff : 1; u32 hi : 2; } m_flags;
    bool IsWheelCollisionOff() { return m_flags.m_wheelOff; }
    Script_PMR_Kart* m_script;
    u8 m_13c[PMR_KPAD(0x13C, 0x150)];
    Vector m_position;
    u8 m_160[PMR_KPAD(0x160, 0x248)];
    Script_PMR_Kart* m_originalScript;
    u8 m_24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_motion;
    u8 m_251[PMR_KPAD(0x251, 0x265)];
    u8 m_numBones;
    u8 m_266[PMR_KPAD(0x266, 0x268)];
    KartBone* m_bones;
    u8 m_26c[PMR_KPAD(0x26C, 0x270)];
    Thing_Base* m_slaves;
    u8 m_274[PMR_KPAD(0x274, 0x354)];
    u16 m_numPerches;
    u8 m_356[PMR_KPAD(0x356, 0x3D8)];
    KartPerch m_perches[8];
    u8 m_418[PMR_KPAD(0x418, 0x480)];
};

#if defined(_WIN64)
void Thing_PMR_Kart_Base::InvalidateRange(long long from, long long to)
#else
// FUNCTION: PMR 0x0042C060
void Thing_PMR_Kart_Base::InvalidateRange(long from, long to)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(from, to, m_script))
#else
    if ((long)m_script >= from && (long)m_script < to)
#endif
        Release();
}

// FUNCTION: PMR 0x0042C3C0 // STANDIN: emitted through a dead if (0) reference in DamagePerch
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0042C200
void Thing_PMR_Kart_Base::DamagePerch(Thing_Base* from, u32 perchType, u32 damage)
{
    for (u16 i = 0; i < m_numPerches; i++)
    {
        if (perchType == (u32)-1 || perchType == m_perches[i].m_type)
        {
            Thing_Base* perch = m_perches[i].m_thing;
            perch->SetHitPoints(perch->GetHitPoints() - damage, from);
        }
    }
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
}

namespace sbi { namespace net {
class NetObjectUpdateSlot
{
public:
    virtual ~NetObjectUpdateSlot();
    virtual void OnUpdate(int a, int b) = 0;
};
} }

class Thing_PMR_Kart : public Thing_PMR_Kart_Base, public sbi::net::NetObjectUpdateSlot
{
public:
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual void OnUpdate(int a, int b);
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** matrix);
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual void SetPlayer(Player_Base* player);
    virtual short GetThingShape(Thing_Base* other);
    virtual float GetMass();
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    virtual Script_SurfaceScript* GetSurfaceScript();
    virtual void* GetStartingPlayerCamera();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** slaves, u32 max);
    virtual char GetMassClassification();
    virtual bool IsOriginalKart();
    virtual void GetTargetPosition(Vector* out);
    short TranslateMotionState(short state);
    void GetAngularVelocity(Vector* out);
    void InitAllSlavesByValue(Script_Slave_ARRAY* slaves, u8 mode, float value);
    void ComputeAirDynamics();
    void SetSlavePlayers();
    void ProcessDamageSystem(CollisionLib::CollisionInfo* info, float f, int i);

    u8 m_484[PMR_KPAD(0x484, 0x4C0)];
    Matrix m_invInertia;
    Vector m_angularVelocity;
    u8 m_510[PMR_KPAD(0x510, 0xA08)];
    u32 m_a08;
    u8 m_a0c[PMR_KPAD(0xA0C, 0xA14)];
    u32 m_a14;
    u8 m_a18[0xA32 - 0xA18];
    u8 m_useBones;
    u8 m_a33[PMR_KPAD(0xA33, 0xD94)];
    u8 m_updated;
};

// FUNCTION: PMR 0x0041F2B0
short Thing_PMR_Kart::TranslateMotionState(short state)
{
    return m_script->m_motionStates[state * 2];
}

// FUNCTION: PMR 0x0041F9B0
void Thing_PMR_Kart::GetAngularVelocity(Vector* out)
{
    *out = m_angularVelocity;
}

// FUNCTION: PMR 0x0041F9D0
void Thing_PMR_Kart::InitAllSlavesByValue(Script_Slave_ARRAY* slaves, u8 mode, float value)
{
    m_motion.InitAllSlavesByValue(this, slaves, mode, value);
}

// FUNCTION: PMR 0x0041F9F0
void Thing_PMR_Kart::GetInverseLocalInertiaTensor(Vector* out)
{
    out->x = m_invInertia.m_x.x;
    out->y = m_invInertia.m_y.y;
    out->z = m_invInertia.m_z.z;
}

// FUNCTION: PMR 0x0041FFB0
void Thing_PMR_Kart::ComputeAirDynamics()
{
}

// FUNCTION: PMR 0x00420210
void Thing_PMR_Kart::SetSlavePlayers()
{
    m_motion.SetPlayer(m_player);
}

// FUNCTION: PMR 0x00420220
float Thing_PMR_Kart::GetMass()
{
    return m_script->m_b4->m_physics->m_mass;
}

// FUNCTION: PMR 0x004202C0
void Thing_PMR_Kart::ProcessDamageSystem(CollisionLib::CollisionInfo* info, float f, int i)
{
}

// FUNCTION: PMR 0x004202D0
void Thing_PMR_Kart::GetTargetPosition(Vector* out)
{
    if ((*m_script->m_b8->m_info)->m_useMatrix)
        *out = GetMatrix()->m_pos;
    else
        *out = m_position;
}

// FUNCTION: PMR 0x00420310
char Thing_PMR_Kart::GetMassClassification()
{
    char massClass = m_script->m_b8->m_massClass;
    if (m_a08 > 0)
        massClass = 2;
    return massClass;
}

// FUNCTION: PMR 0x004203C0
Script_SurfaceScript* Thing_PMR_Kart::GetSurfaceScript()
{
    return (*m_script->m_b8->m_info)->m_surface;
}

// FUNCTION: PMR 0x00421030
u32 Thing_PMR_Kart::GetSlaveArrays_Internal(Thing_Base** slaves, u32 max)
{
    *slaves = m_slaves;
    return 1;
}

// FUNCTION: PMR 0x00421050
short Thing_PMR_Kart::GetThingShape(Thing_Base* other)
{
    if (m_shape == 9)
        return (other && other->m_type->m_typeHash == 0x18721B16) ? 2 : 1;
    return m_shape;
}

// FUNCTION: PMR 0x00421370
void* Thing_PMR_Kart::GetStartingPlayerCamera()
{
    return PMRKartCamera::GetInactiveObject();
}

// FUNCTION: PMR 0x00422170
void Thing_PMR_Kart::SetPlayer(Player_Base* player)
{
    Thing_PMR_Kart_Base::SetPlayer(player);
    if (player)
    {
        m_a14 = 0;
        SetHitPoints(GetHitPoints(), 0);
    }
}

// FUNCTION: PMR 0x00422340
bool Thing_PMR_Kart::IsOriginalKart()
{
    return m_originalScript == m_script;
}

// FUNCTION: PMR 0x00422410
Matrix* Thing_PMR_Kart::GetBoneMatrix(u32 bone)
{
    if (m_useBones)
    {
        if (m_bones && bone < m_numBones)
            return &m_bones->m_matrices[bone];
        return 0;
    }
    return GetMatrix();
}

static void EmptyHelper();

// FUNCTION: PMR 0x004225F0
void Thing_PMR_Kart::GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** matrix)
{
    if (index == 0x14 && IsWheelCollisionOff())
        node->m_enabled = 0;
    if (0)
        EmptyHelper();
}

// FUNCTION: PMR 0x00422610 // STANDIN: emitted through a dead if (0) reference in GetCollisionNodeProperties; name unknown
static void EmptyHelper()
{
}

// FUNCTION: PMR 0x00422280
void Thing_PMR_Kart::OnUpdate(int a, int b)
{
    m_updated = 1;
}

PMR_KOFFSET(Thing_PMR_Kart_Base, m_flags, 0x134); PMR_KOFFSET(Thing_PMR_Kart_Base, m_numBones, 0x265); PMR_KOFFSET(Thing_PMR_Kart_Base, m_418, 0x418);
PMR_KOFFSET(Thing_PMR_Kart, m_484, 0x484); PMR_KOFFSET(Thing_PMR_Kart, m_a0c, 0xA0C); PMR_KOFFSET(Thing_PMR_Kart, m_updated, 0xD94);
