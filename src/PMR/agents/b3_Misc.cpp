#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Singleton.h"

#include "pmr/InterfaceManager_Process.h"

// FUNCTION: PMR 0x0043D540 // PSP: InterfaceManager_Process::MoveObject_Internal_HandleControlInfo(InterfaceData*, InterfaceObject*, ThingInterfaceInfo*, float, float*)
void InterfaceManager_Process::MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* obj,
                                                                     ThingInterfaceInfo* info, float dt, float* out)
{
}

extern "C" float RandomAdd(float base, float range);

struct Script_AimNodes
{
    u8 pad0[2];
    u16 m_node;
    float m_yawBase;
    float m_yawRange;
    float m_pitchBase;
    float m_pitchRange;
};
struct AimAngles
{
    float x, y, z;
    void Set(float a, float b, float c) { x = a; y = b; z = c; }
};
class AimingNodeController
{
public:
    virtual ~AimingNodeController();
    u8 m_active;
    u8 pad5[3];
    u32 m_node;
    float m_pitchLimit;
    float m_yawLimit;
    u8 pad14[4];
    AimAngles m_base;
    AimAngles m_angles;
    u8 pad30[PMR_VIEW_SIZE(0x40 - 0x30, 0x1C)];
    Script_AimNodes* m_script;
    void Init(Script_AimNodes* script);
};

// FUNCTION: PMR 0x00448540 // PSP: AimingNodeController::Init(Script_AimNodes*)
void AimingNodeController::Init(Script_AimNodes* script)
{
    m_script = script;
    m_active = 0;
    m_pitchLimit = RandomAdd(script->m_pitchBase, script->m_pitchRange);
    m_yawLimit = RandomAdd(m_script->m_yawBase, m_script->m_yawRange);
    m_node = m_script->m_node;
    m_base.Set(0.0f, 0.0f, 0.0f);
    m_angles.Set(0.0f, 0.0f, 0.0f);
}

namespace Gfx
{
struct AnimationData;
struct AnimNode;
class GFX_Base { public: void AnimCombineKeyFrame(const AnimationData* anim, float weight, AnimNode* node, u32 boneCount); };
}
struct AnimModelMaster { u32 m_boneCount; };
class DifferenceAnimModifier
{
public:
    AnimModelMaster* m_master;
    Gfx::AnimationData* m_anim;
    u8 pad8[4];
    float m_weight;
    void Apply(Gfx::AnimNode* node);
};

// FUNCTION: PMR 0x004485A0 // PSP: DifferenceAnimModifier::Apply(Gfx::AnimNode*)
void DifferenceAnimModifier::Apply(Gfx::AnimNode* node)
{
    if (m_weight != 0.0f)
        Singleton<Gfx::GFX_Base>::pSingleton->AnimCombineKeyFrame(m_anim, m_weight, node, m_master->m_boneCount);
}

struct WorldSweepPoly { u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)]; u16 m_sweep; u8 pad1a[PMR_VIEW_SIZE(0x20 - 0x1A, 0xA)]; };
struct WorldSweepData { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x58)]; WorldSweepPoly* m_polys; };
struct WorldSweepInst { __w64 unsigned int m_0; WorldSweepData* m_data; };   // WorldData (m_header, m_sweep)
class World_Process
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)];
    WorldSweepInst* m_sweepInst;
    u32 m_sweep;
    WorldSweepPoly* World_GetSweepPoly(u32 i);
};

// FUNCTION: PMR 0x0044A790 // PSP: World_Process::World_GetSweepPoly(unsigned int)
WorldSweepPoly* World_Process::World_GetSweepPoly(u32 i)
{
    if (m_sweepInst && m_sweepInst->m_data->m_polys[i].m_sweep != m_sweep)
    {
        m_sweepInst->m_data->m_polys[i].m_sweep = m_sweep;
        return &m_sweepInst->m_data->m_polys[i];
    }
    return 0;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(World_Process, m_sweepInst) == 0x40 && __builtin_offsetof(World_Process, m_sweep) == 0x48
    && __builtin_offsetof(WorldSweepInst, m_data) == 8 && __builtin_offsetof(WorldSweepData, m_polys) == 0x58
    && sizeof(WorldSweepPoly) == 0x28 && __builtin_offsetof(WorldSweepPoly, m_sweep) == 0x1C, "b3_Misc.cpp's World_Process views");
#endif
