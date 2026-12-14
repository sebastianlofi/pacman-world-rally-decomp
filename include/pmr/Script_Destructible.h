#ifndef PMR_SCRIPT_DESTRUCTIBLE_H
#define PMR_SCRIPT_DESTRUCTIBLE_H
#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Plane.h"
#include "pmr/Matrix.h"
#include "pmr/Process_Base.h"
#include "pmr/Thing_Base.h"
#include "pmr/ViewSize.h"

class Script_TargetInfo;
namespace Gfx { struct AnimationData; }
class Script_CollisionProperties;
class ConvexHull;
namespace sbi { namespace Shape { struct Header; } }

class AABB;
class AABB_Base
{
public:
    Vector a;
    Vector b;
    void operator=(const AABB& o);
};
class AABB : public AABB_Base
{
public:
    AABB& operator=(const AABB& o) { AABB_Base::operator=(o); return *this; }
};
struct BoundingBox : public AABB
{
    float m_radius;
};

class Script_Slave
{
public:
    u8 m_type;
    u8 pad1[3];
    u8* m_pData;
    u8 pad8[sizeof(void*) == 8 ? 0x40 : 0x40 - 0x8];
};
class Script_Slave_ARRAY
{
public:
    u32 m_count;
    Script_Slave* m_pData;
};
struct Script_VectorKey { u8 pad0[0x14]; float m_time; u8 pad18[0x20 - 0x18]; };
class Script_VectorKey_ARRAY
{
public:
    u32 m_count;
    Script_VectorKey* m_pData;
};

// Friction and restitution of a material.
class Script_SurfaceScript
{
public:
    u32 m_0;
    float m_friction;
    float m_restitution;
};

class Script_Physical_Properties
{
public:
    int m_hitPoints;
    int m_armour;
    int m_lifeTime;
    u8 m_collisionType;
    u8 m_destructible;
    u8 padE[2];
    BoundingBox* m_pBoundingBox;
    void* m_pShapeData;
    float m_radius;
    Script_CollisionProperties* m_pCollisionProperties;
    float m_mass;
    float m_gravity;
    float m_angularDrag;
    Script_SurfaceScript* m_pSurfaceScript;
    float m_inertia[3];
    u8 pad3c[PMR_VIEW_SIZE(0x48 - 0x3C, 0x68 - 0x54)];
    u32 m_debrisCount;
    u32* m_pDebris;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Script_Physical_Properties, m_inertia) == 0x48 && __builtin_offsetof(Script_Physical_Properties, m_debrisCount) == 0x68 && __builtin_offsetof(Script_Physical_Properties, m_pDebris) == 0x70), "Script_Physical_Properties natively");
#endif

struct Script_DestructibleAnimation
{
    u8 m_relative;
    u8 pad1[3];
    Script_VectorKey_ARRAY m_position;
    Script_VectorKey_ARRAY m_rotation;
    const Script_TargetInfo* m_pTargetInfo;
    Script_Slave_ARRAY m_slaves;
};
struct Script_DestructibleTeam
{
    Script_Slave_ARRAY m_slaves;
    u32 m_8;
};
struct Script_DestructibleStage
{
    int m_mode;
    float m_threshold;
    Script_Slave_ARRAY m_slaves;
};
class Script_Destructible
{
public:
    u8 m_type;
    u8 m_animated;
    u8 pad2[2];
    sbi::Shape::Header* m_pShape;
    u32 m_8;
    Script_Physical_Properties* m_pPhysicalProperties;
    u32 m_animationCount;
    Script_DestructibleAnimation* m_pAnimations;
    float m_drawDistance;
    Script_Slave_ARRAY m_slaves;
    u32 m_teamCount;
    Script_DestructibleTeam* m_pTeams;
    u32 m_stageCount;
    Script_DestructibleStage* m_pStages;
    const Script_TargetInfo* m_pTargetInfo;
    Script_Destructible* m_pDestroyed;
    u32 m_count;
    u32 m_maxCount;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (sizeof(Script_DestructibleAnimation) == 0x40 && __builtin_offsetof(Script_DestructibleAnimation, m_rotation) == 0x18
              && __builtin_offsetof(Script_DestructibleAnimation, m_slaves) == 0x30 && __builtin_offsetof(Script_Destructible, m_slaves) == 0x38
              && __builtin_offsetof(Script_Destructible, m_teamCount) == 0x48 && __builtin_offsetof(Script_Destructible, m_maxCount) == 0x7C),
              "Script_Destructible's view natively");
#endif

struct Thing_Destructible_InitData
{
    u32 m_team;
    u32 m_4;
    u32 m_8;
    u32 m_c;
    Vector m_position;
    Vector m_velocity;
    Vector m_angularVelocity;
    Quaternion m_rotation;
    Script_Destructible* m_pScript;
    u32 m_54;
    float m_drawDistance;
    u32 m_5c;
    u32 m_collides;
    float m_trackSpeed;
    const Gfx::AnimationData* m_pTrack;
    u32 m_animationIndex;
    u8 m_70[0x10];
};

// The outer box of a type-8 destructible (the box with its margin) and the oriented box linked to it.
namespace CollisionLib { class OBox; }
struct Script_OuterBox : public AABB
{
    float m_radius;
    u32 m_24;
    CollisionLib::OBox* m_pOBox;
};
namespace CollisionLib {
class OBox
{
public:
    OBox() { m_flags[1] = 1; }
    Vector m_centre;
    Vector m_corners[8];
    u32 m_90, m_94, m_98;
    char m_flags[4];
    Vector* m_pAxisZ;
    Matrix* m_pMatrix;
    Vector* m_pAxisY;
    Script_OuterBox* m_pOuterBox;
    u32 m_b0, m_b4, m_b8, m_bc, m_c0, m_c4, m_c8;
    u32 m_cc;
    float m_min[3];
    u32 m_dc;
    float m_max[3];
    u32 m_ec;
    OBox& operator=(const OBox& o);
};
}
class ConvexHull { public: u32 m_0, m_4, m_8; u32 m_pointCount; };
struct OConvexHull
{
    Vector m_points[60];
    u32 m_3c0, m_3c4, m_3c8;
    u8 m_3cc;
    u8 pad3cd[0x3E0 - 0x3CD];
};
// One party of a collision: a thing when the kind is 0.
struct CollisionInfoActor
{
    u32 m_kind;
    Thing_Base* m_pThing;
    u32 m_8, m_c, m_10;
    Thing_Base* GetThing() { return m_kind == 0 ? m_pThing : 0; }
};
namespace CollisionLib {
class CollisionInfo
{
public:
    CollisionInfoActor m_a;
    CollisionInfoActor m_b;
    u32 m_28, m_2c;
    Vector m_point;
    Plane m_normal;
    u32 m_50, m_54, m_58, m_5c;
    Script_SurfaceScript* m_pSurface;
    u32 m_64, m_68;
#if !defined(__LP64__)
    u32 m_6c;
#endif
    Vector m_velocity;
    u32 m_80, m_84, m_88, m_8c;
};
}
class Script_ActorDOMSelection;
namespace CollisionLib {
class CollisionActor_Base;
class CollisionProcess_Base
{
public:
    virtual u32 GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection* sel) = 0;
    virtual u32 GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection* sel) = 0;
    virtual u32 GetDOMMaskDefault_ActorsWeCollideWith() = 0;
    virtual u32 GetStaticMeshDOMMask() = 0;
    virtual Script_SurfaceScript* ResolveSurfaceScript(int id) = 0;
    virtual void BuildOOB(const BoundingBox& box, const Matrix& m, OBox& out) = 0;
};
}
class Collisions_Process : public Process_Base, public CollisionLib::CollisionProcess_Base
{
public:
#if !defined(_MSC_VER)
    virtual u32 GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection* sel);
    virtual u32 GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection* sel);
    virtual u32 GetDOMMaskDefault_ActorsWeCollideWith();
    virtual u32 GetStaticMeshDOMMask();
    virtual Script_SurfaceScript* ResolveSurfaceScript(int id);
#endif
    virtual void BuildOOB(const BoundingBox& box, const Matrix& m, CollisionLib::OBox& out);
    float PhysicalProperties_CollideWithRay(Script_Physical_Properties* props, Matrix* m, Vector* from, Vector* dir,
                                            float maxDist, CollisionLib::CollisionInfo* info);
    float PhysicalProperties_CollideWithSphere(Script_Physical_Properties* props, Matrix* m, Vector* from,
                                               float radius, Vector* dir, float maxDist,
                                               CollisionLib::CollisionInfo* info);
    bool RayHitsTerrain_Aux3(const Vector* pos, const Vector* vel, float* t, CollisionLib::CollisionInfo* info);
};
#endif
