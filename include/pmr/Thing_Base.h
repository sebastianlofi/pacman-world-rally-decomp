#ifndef PMR_THING_BASE_H
#define PMR_THING_BASE_H

#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/ThingList.h"
#include "pmr/NetInstance.h"

class Thing_Base;
class ThingManager_Process;
struct EngineProcesses;
struct ThingTypeData;
class Player_Base;
class Script_Radar_Blip;
class CameraOrientationInfo;
class Script_Blast;
class PerchData;
class Script_TargetType;
class ThingTargetData;
class Script_TargetSelection;
class ThingTarget;
class TACScript_A_SetTargetElement_Array_ARRAY;
class Script_TargetInfo;
class ThingInterfaceInfo;
class Script_Slave_ARRAY;
class Script_Physical_Properties;
class Script_SurfaceScript;
class PosDataCache;
class WGX_TilePoint2Point;
class AINavPoint;
class NetInstance;
class Network_Process;
template <class T> class Array;
enum ETargetingType { TARGETING_ANY };
namespace CollisionLib { class CollisionNode; class CollisionInfo; class ExclusionActor; }

namespace CollisionLib {
class CollisionActor_Base
{
public:
    virtual u32 GetDOMMask() = 0;
    virtual bool GetDOMPosRadius(Vector& pos, float& radius) = 0;
    virtual Matrix* GetMatrix() = 0;
    virtual Vector* GetVelocity() = 0;
    virtual void* GetCollisionProperties(Matrix* m) = 0;
    virtual void GetCollisionNodeProperties(CollisionNode* node, u32 index, const Matrix** m) = 0;
    virtual char ShouldCollide(CollisionActor_Base* actor, u32 flags, Array<ExclusionActor>* ex) = 0;
    virtual Matrix* GetBoneMatrix(u32 bone) = 0;
    virtual char HandleCollision(CollisionInfo* info) { return false; }
};
}

class TypeRegistrationObject;
class IType
{
public:
    IType() {}
    virtual bool IsOfType(u32 id) = 0;
    virtual u32 GetTypeID() = 0;
};

class Thing_Base : public CollisionLib::CollisionActor_Base, public IType, public NetInstantiable
{
public:
    enum TeamMode { TEAM_ANY };

    Thing_Base();
    virtual ~Thing_Base() {}
    virtual u32 GetDOMMask();
    virtual bool GetDOMPosRadius(Vector& pos, float& radius);
    virtual Matrix* GetMatrix() { return &m_matrix; }
    virtual Vector* GetVelocity();
    virtual void* GetCollisionProperties(Matrix* m);
    virtual void GetCollisionNodeProperties(CollisionLib::CollisionNode* node, u32 index, const Matrix** m);
    virtual char ShouldCollide(CollisionLib::CollisionActor_Base* actor, u32 flags,
                               Array<CollisionLib::ExclusionActor>* ex);
    virtual Matrix* GetBoneMatrix(u32 bone);
    virtual Thing_Base* FindSlaveByType(u32 type);
    virtual void SlaveChangeMode_RadarBlip(u8 mode, Script_Radar_Blip* blip);
    virtual char CanSlavesBeRemovedForPerformanceOptimization();
    virtual int GetThingListID(const ThingList* list);
    virtual ThingList* GetThingList(short id);
    virtual void SetPlayer(Player_Base* player);
    virtual void DOM_DynamicMove();
    virtual void DOM_StaticMove();
    virtual void DOM_RotationalMove();
    virtual u32 GetWorldTileType() = 0;
    virtual Script_Physical_Properties* GetScriptPhysicalProperties() = 0;
#if defined(_WIN64)
    virtual void InvalidateRange(long long a, long long b) = 0;
#else
    virtual void InvalidateRange(long a, long b) = 0;
#endif
    virtual void DebugRender();
    virtual short GetThingShape(Thing_Base* other)
    {
        short r;
        if (GetCollisionProperties(0))
            r = 10;
        else
            r = m_shape;
        return r;
    }
    virtual void GetCameraOrientationInfo(u32 index, CameraOrientationInfo* info);
    virtual void ChangeTeam(u8 team);
    virtual int GetThingLightRefreshRate();
    virtual char GetIsInAir() { return false; }
    virtual char GetHasStatelessSlaves() { return false; }
    virtual int GetNode();
    virtual void SetNode(int node);
    virtual int GetHitPoints();
    virtual void SetHitPoints(int hp, Thing_Base* from);
    virtual int GetMaxHitPoints();
    virtual void SetMaxHitPoints(int hp);
    virtual int GetDamagePoints();
    virtual void SetDamagePoints(int dp);
    virtual float GetMass();
    virtual void GetInverseLocalInertiaTensor(Vector* out);
    virtual float GetRadius();
    virtual void SetRadius(float r);
    virtual Script_SurfaceScript* GetSurfaceScript();
    virtual Thing_Base* ParseSlaveListOnThingListGetByType(u32 type) { return 0; }
    virtual void GetAttachmentVelocity(const Vector& pos, Vector& out);
    virtual char IsRelatedToActor(Thing_Base* actor);
    virtual void EmancipateSlave();
    virtual void* GetOrientedCollision();
    virtual float CollideWithRay(Vector* from, Vector* dir, float maxDist, CollisionLib::CollisionInfo* info);
    virtual float CollideWithSphere(Vector* from, float radius, Vector* dir, float maxDist,
                                    CollisionLib::CollisionInfo* info);
    virtual void DynamicCollideImpact(CollisionLib::CollisionInfo* info, float f, int n) {}
    virtual bool ProcessBlast(Script_Blast* blast, Vector* pos, float radius, Thing_Base* from);
    virtual char Process_ThingPickup(Thing_Base* thing);
    virtual AINavPoint* GetNearestNavPoint() { return (AINavPoint*)-1; }
    virtual void DynamicRotation(float t) {}
    virtual void SlaveTransform(const Matrix* m);
    virtual char GetPerchPosition(Thing_Base* thing, PerchData* data, short a);
    virtual char GetPerchPositionByIndex(Thing_Base* thing, PerchData* data, short a, short b);
    virtual void DamagePerch(Thing_Base* thing, u32 type, u32 damage) {}
    virtual bool AccountForVelocityInDOM() { return false; }
    virtual bool ValidateTarget(Script_TargetType* type, ThingTargetData* data, Script_TargetSelection* sel,
                                ThingTarget* target, float* a, float* b);
    virtual char CanEmbark(Thing_Base* thing);
    virtual void Embarking(Thing_Base* thing) {}
    virtual void Disembarking(Thing_Base* thing) {}
    virtual void* GetStartingPlayerCamera();
    virtual void SetTarget(Thing_Base* target, TACScript_A_SetTargetElement_Array_ARRAY* list) {}
    virtual Thing_Base* GetProjectileTarget(u32 index) { return 0; }
    virtual void ActorsBeingReleased();
    virtual void ResetTargetingScript() {}
    virtual void SetTargetingScript(const Script_TargetInfo* info) {}
    virtual const Script_TargetInfo* GetTargetingScript() const { return 0; }
    virtual void GetTargetingPosition(Vector& out);
    virtual bool DynamicMove(float t, u32 mask, char reset);
    virtual char Init_Internal(void* data) = 0;
    virtual void Release_Internal() = 0;
    virtual u32 GetSlaveArrays_Internal(Thing_Base** out, u32 max);
    virtual void GetInterfaceInfo_Internal(ThingInterfaceInfo* info) {}
    virtual void PreMove_Internal(char first) {}
    virtual void Move_Internal(char first) {}
    virtual void SlaveMove_PreMove_Internal(char first, Matrix* m, Vector* v, PosDataCache* cache);
    virtual void SlaveMove_Internal(Matrix* m, Vector* v, PosDataCache* cache);
    virtual char Draw_Internal() { return true; }
    virtual void DrawSlaves_Internal();

    char Create(EngineProcesses* processes, ThingTypeData* type);
    void Destroy();
    void SetParent(Thing_Base* parent);
    char Init(Thing_Base* parent, void* data);
    void Release();
    Thing_Base* GetSource();
    u32 GetSlaveArrays(Thing_Base** out, u32 max);
    void GetInterfaceInfo(ThingInterfaceInfo* info);
    void UpdateTarget(ThingTarget* target);
    char Draw();
    void DrawSlaves();
    void SlaveDraw(Matrix* m);
    void SlaveTransformQuaternionOnly(const Matrix* m);
    void SlaveMove(Matrix* m, Vector* v, PosDataCache* cache);
    void MoveSlaves();
    void SlaveMove_TransformQuaternionOnly(Matrix* m, Vector* v, PosDataCache* cache);
    void InitAllSlavesNow(Script_Slave_ARRAY* slaves, u8 mode);
    void* CollideWithTeleporters();
    void* GetLocalCollision();
    Thing_Base* CollisionInfo_GetOther(CollisionLib::CollisionInfo* info);
    void ProcessEndEvent(Script_Physical_Properties* props, CollisionLib::CollisionInfo* info, Vector* v);
    void PreMove(char first);
    void Move(char first);
    void SlaveMove_PreMove(char first, Matrix* m, Vector* v, PosDataCache* cache);
    bool VerifyTeamMode(const Thing_Base* other, TeamMode mode, u32 team) const;
    bool IsAValidTarget(Thing_Base* target, ETargetingType type) const;
    float AngleToTarget(Matrix* m, Vector* target);
    float PitchAngleToTarget(Matrix* m, Vector* target);
    int GetClientIndex();
    bool HitsTerrain(float* t, CollisionLib::CollisionInfo* info);
    void DrawStatelessSlaves(Script_Slave_ARRAY* slaves);
    void* CollideWithForceBoxes();
    bool CollideWithPointToPoints(WGX_TilePoint2Point** p2p);
    bool TestThingCollisionRadius(Thing_Base* other, float radius);
    bool TestThingCollision(Thing_Base* other, float* t, CollisionLib::CollisionInfo* info);
    bool DynamicMove_New(float t, char reset);
    Matrix* GetTransform();

    bool IsReleased() const { return m_released; }
    bool IsSlave() const { return m_isSlave; }

    ThingTypeData* m_pThingTypeData;
    EngineProcesses* m_pEngineProcesses;
    ThingManager_Process* m_pThingManager;
    Thing_Base* m_pPrev;
    Thing_Base* m_pNext;
    Thing_Base* m_pMaster;
    Player_Base* m_pPlayer;
    int m_domId;
    union
    {
        struct
        {
            u32 m_released : 1;
            u32 m_flag1 : 1;
            u32 m_isSlave : 1;
            u32 m_flag3 : 1;
            u32 m_notPhysical : 1;     // bit 4
            u32 m_flag5 : 1;
            u32 m_hasParent : 1;       // bit 6 (SetParent)
            u32 m_flags7 : 5;
            u32 m_flag12 : 1;          // bit 12 (clear: gravity, Thing_Debris)
            u32 m_flags13 : 5;
            u32 m_flag18 : 1;
            u32 m_inForceBox : 1;      // bit 19 (CollideWithForceBoxes)
            u32 m_flag20 : 1;
            u32 m_flag21 : 1;          // bit 21
            u32 m_flags22 : 5;
            u32 m_flag27 : 1;
            u32 m_flags28 : 4;
        };
        u32 m_thingFlags;
    };
    int m_team;
    int m_hitPoints;
    int m_maxHitPoints;
    int m_damagePoints;
    int m_44;
    u16 m_slaveType;
    short m_shape;
    int m_node;
    ThingList m_slaves;
    u8 pad5c[0x60 - 0x5C];
    Matrix m_matrix;
    Quaternion m_rotation;
    Vector m_velocity;
    float m_radius;
    u8 padc4[0xCC - 0xC4];
    int m_cc;
    int m_d0;
    u8 padd4[0xE0 - 0xD4];
    Matrix m_slaveMatrix;
    Thing_Base* m_pParent;
    int m_124;
    u8 pad128[0x130 - 0x128];
};

#endif
