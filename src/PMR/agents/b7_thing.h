#ifndef B7_THING_H
#define B7_THING_H
#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/Matrix.h"
#include "pmr/Thing_Base.h"   // Thing_Base, ThingList

#include "pmr/MotionView.h"
#include "pmr/ThingManager_Process.h"

class ThingLights_Process { public: void LightThing(Thing_Base* thing); };
class Player_Base; class Script_Radar_Blip; class CameraOrientationInfo; class Script_Blast; class PerchData;
class Script_TargetType; class ThingTargetData; class Script_TargetSelection; class ThingTarget;
class TACScript_A_SetTargetElement_Array_ARRAY; class Script_TargetInfo; class ThingInterfaceInfo;
class PosDataCache { public: Matrix m_matrix; Quaternion m_rotation; Vector m_velocity; };
class SimpleCamera { public: static void* GetInactiveObject(); };

struct Script_Motion
{
    u8 pad0[PMR_VIEW_SIZE(0x24, 0x48)];
    float m_24;
#if !defined(_MSC_VER)
    u8 pad4c[4];
#endif
    u8 m_slaves[PMR_VIEW_SIZE(0x32 - 0x28, 0x12)];
    u8 m_32;
    u8 m_33;
    u8 pad34[PMR_VIEW_SIZE(0x38 - 0x34, 0xC)];
    float* m_38;
    float* m_3c;
    struct Script_MotionBounds* m_bounds;
};
namespace Gfx { struct AnimNode; struct AnimFrame; }
struct Script_Skeleton_Node_And_Offset_ARRAY;
struct MotionBones { Matrix* m_matrices; };
#if defined(_MSC_VER)
class Motion
#else
class PMR_ALIGN(16) Motion
#endif
{
public:
    Motion();
    ~Motion() throw();
    void Init(Script_Motion* script, char restart);
    void BlendAnimationInit(Script_Motion* script, float time);
    Thing_Base* GetSlaveByType(u32 type);
    void Release();
    void Draw(void* skip);
    void BuildMatricesWorld(Quaternion* rotation, Vector* pos, float scale);
    char Heartbeat(Thing_Base* thing, Vector* velocity, char* flags);
    void InitAllSlavesNow(Thing_Base* owner, Script_Slave_ARRAY* slaves, u8 type, Script_Skeleton_Node_And_Offset_ARRAY* nodes);
    void ReleaseSlavesByType(u8 type);
    void ChangeTeam(u8 team);
    void BlendTriggerEvents(Thing_Base* thing, Script_Slave_ARRAY* slaves, Vector* pos);
    void ExtractBlendedKeyFrame(Gfx::AnimNode* nodes);
    bool WildCard_Fire();
    void MoveSlaves(Vector* pos, Matrix* m);
    void Update(const Vector* pos, Quaternion* rotation, Gfx::AnimNode* nodes, const Vector* v);
    void HeartbeatA(char* flags);
    void Draw2(Matrix* m, Gfx::AnimFrame* frame);
    u8 pad0[PMR_MOTION_SCRIPT];
    Script_Motion* m_script;
    u8 m_14;
    u8 m_boneCount;
    u8 m_state : 4;
    u8 pad17;
#if defined(_MSC_VER)
    MotionBones* m_bones;
    ThingList m_slaves;
    u8 pad28[0x2C - 0x28];
    ThingManager_Process* m_pThingManager;
    float m_30;
    u8 pad34[0x100 - 0x34];
#else
    float m_30;
    MotionBones* m_bones;
    ThingList m_slaves;
    u8 pad28[PMR_MOTION_SCENE - PMR_MOTION_BLEND];
    ThingManager_Process* m_pThingManager;
    u8 pad34[PMR_SIZEOF_Motion - PMR_MOTION_SCENE - sizeof(void*)];
#endif
};
#if !defined(_MSC_VER)
static_assert(sizeof(Motion) == PMR_SIZEOF_Motion && __builtin_offsetof(Motion, m_script) == PMR_MOTION_SCRIPT
              && __builtin_offsetof(Motion, m_30) == PMR_MOTION_TIME && __builtin_offsetof(Motion, m_bones) == PMR_MOTION_BONES
              && __builtin_offsetof(Motion, m_slaves) == PMR_MOTION_SLAVES && __builtin_offsetof(Motion, m_pThingManager) == PMR_MOTION_SCENE,
              "Motion (pmr/MotionView.h)");
#endif

#endif
