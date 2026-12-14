#ifndef PMR_THING_DESTRUCTIBLE_H
#define PMR_THING_DESTRUCTIBLE_H

#include "pmr/Thing_Base.h"
#include "pmr/ScaleFrame.h"

class Script_Destructible;
struct OConvexHull;
struct BoundingBox;
namespace CollisionLib { class OBox; }
namespace Gfx { struct AnimationData; }

// The oriented collision GetOrientedCollision hands out for a parts-type destructible: its matrix and the physical
// properties' shape.
struct Destructible_PartsCollision
{
    Matrix* m_pMatrix;
    BoundingBox* m_pShape;
};

class Thing_Destructible : public Thing_Base
{
public:
    Thing_Destructible() {}
    virtual bool IsOfType(u32 id);
    virtual u32 GetTypeID();
    static TypeRegistrationObject m_TypeID;
    virtual void* GetCollisionProperties(Matrix* m);
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual char HandleCollision(CollisionLib::CollisionInfo* info);
    virtual u32 GetWorldTileType();
    virtual Script_Physical_Properties* GetScriptPhysicalProperties();
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b);
#else
    virtual void InvalidateRange(long a, long b);
#endif
    virtual void ChangeTeam(u8 team);
    virtual void SetHitPoints(int hp, Thing_Base* from);
    virtual float GetMass();
    virtual Script_SurfaceScript* GetSurfaceScript();
    virtual void GetAttachmentVelocity(const Vector& pos, Vector& out);
    virtual void* GetOrientedCollision();
    virtual float CollideWithRay(Vector* a, Vector* b, float t, CollisionLib::CollisionInfo* info);
    virtual float CollideWithSphere(Vector* a, float ra, Vector* b, float rb, CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual void SlaveTransform(const Matrix* m);
    virtual void ResetTargetingScript();
    virtual void SetTargetingScript(const Script_TargetInfo* info);
    virtual const Script_TargetInfo* GetTargetingScript() const;
    virtual char Init_Internal(void* data);
    virtual void Release_Internal();
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max) { return 0; }
    virtual void Move_Internal(char a);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* c);
    virtual char Draw_Internal();

    float GuessMotionSlaveRadius();
    void CacheAnimationIndex(u32 index);
    void SetAnimationIndex(u32 index);

    Script_Destructible* m_pScript;
    float m_drawDistance;
    int m_lifeTime;
    OConvexHull* m_pConvexHull;
    CollisionLib::OBox* m_pOBox;
    const Gfx::AnimationData* m_pTrack;
    float m_trackSpeed;
    float m_trackTime;
    Quaternion m_trackRotation;
    u8 m_trackLoop;
    u8 m_trackRamping;
    u8 pad162[2];
    float m_rampSpeed;
    u32 m_rampTime;
    float m_rampRate;
    u8 pad170[4];
    u32 m_animationIndex;
    int m_cachedAnimationIndex;
    u8 pad17c[4];
    ScaleFrame m_positionFrame;
    ScaleFrame m_rotationFrame;
    Vector m_basePosition;
    Quaternion m_baseRotation;
    Destructible_PartsCollision m_partsCollision;
    int m_stage;
    u8 m_hitByHuman;
    u8 m_culled;
    char m_hasTargetingScript;
    const Script_TargetInfo* m_pTargetingScript;
    u8 pad214[0x220 - 0x214];
};

class Thing_Destructible_PhysicalObject : public Thing_Destructible
{
public:
    Thing_Destructible_PhysicalObject() {}
    virtual u32 GetWorldTileType();
    virtual void ChangeTeam(u8 team);
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    virtual void GetAttachmentVelocity(const Vector& pos, Vector& out);
    virtual float CollideWithRay(Vector* a, Vector* b, float t, CollisionLib::CollisionInfo* info);
    virtual float CollideWithSphere(Vector* a, float ra, Vector* b, float rb, CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual void DynamicRotation(float t);
    virtual char Init_Internal(void* data);
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);

    void GetAngularVelocity(Vector* out);
    void RefreshAngularVelocity();
    void ProcessForce(Vector* pos, Vector* force, float scale);
    void ComputeForces();
    void IntegrateNonLateral();
    void GetInverseWorldInertiaTensor(Matrix* out);
    void ProcessImpulse(Vector* normal, Vector* pos, Vector* velocity, float restitution);
    void InitInverseBodyInertiaTensor();

    Vector m_force;
    Vector m_torque;
    Vector m_angularMomentum;
    Vector m_inverseBodyInertia;
    Vector m_angularVelocity;
    u8 m_rotationDone;
    u8 m_canSettle;
    u8 pad272[0x280 - 0x272];
};

class Thing_Destructible_Movable : public Thing_Destructible_PhysicalObject
{
public:
    Thing_Destructible_Movable() {}
    virtual u32 GetWorldTileType() { return 1; }
    virtual void GetInverseLocalInertiaTensor(Vector* out) { out->x = 0.0f; out->y = 0.0f; out->z = 0.0f; }
    virtual float CollideWithSphere(Vector* a, float ra, Vector* b, float rb, CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n);
    virtual void DynamicRotation(float t);
    virtual char Init_Internal(void* data);
    virtual void PreMove_Internal(char a);
    virtual void Move_Internal(char a);

    void GetTrackRot(float t, Quaternion* rot);
    void GetTrackPos(float t, Vector* pos);
    void GetTrackPosRot(float t, Vector* pos, Quaternion* rot);

    Matrix m_trackMatrix;
    u8 m_frozen;
    u8 pad2c1[0x2D0 - 0x2C1];
};

#endif
