#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/MotionView.h"
#include <string.h>

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

struct Vector3 { Vector3() {} float x, y, z; };
#if defined(_MSC_VER)
class Vector; class Vector_Base { public: Vector_Base& operator=(const Vector3& v); static Vector m_zero; float x, y, z, w; };
#else
class Vector; class alignas(16) Vector_Base { public: Vector_Base& operator=(const Vector3& v); static Vector m_zero; float x, y, z, w; };
#endif
class Vector;
#if defined(_MSC_VER)
class Quaternion
#else
class alignas(16) Quaternion
#endif
{
public:
    Quaternion() {}
    Quaternion(const Vector& v) { *this = v; }
    Quaternion& operator=(const Quaternion& q);
    Quaternion& operator=(const Vector& v);
    float x, y, z, w;
};
#if defined(_MSC_VER)
class Vector : public Vector_Base {};
#else
class alignas(16) Vector : public Vector_Base {};
#endif

namespace Gfx
{
struct AnimNode
{
    Quaternion m_rot;
    Vector3 m_pos;
    u8 m_childCount;
    u8 pad1d;
    u8 m_size;
    u8 m_flags;
};
struct AnimFrame { Quaternion m_rot; Vector3 m_pos; u8 pad1c[0x40 - 0x1C]; };
class AnimNodeEx { public: AnimFrame m_frames[1]; };
struct AnimationData { u8 pad0[8]; float m_start; float m_end; u32 m_frameCount; };
struct AnimModelMaster
{
    u32 m_boneCount;
    const char* m_name;
    u32 m_8;
    u32 m_C;
    AnimNode* m_nodes;
};
}

struct BlendFrame { Vector_Base m_pos; Quaternion m_rot; };
struct BlendAnimation
{
    float m_blendTime;
    u8 m_flags;
    u8 pad5[3];
    float m_start;
    u8 padc[4];
    BlendFrame m_frames[64];
};

class Motions_Process : public Process_Base
{
public:
#if !defined(_MSC_VER)
    virtual ~Motions_Process();
#endif
    static Gfx::AnimModelMaster s_singleNodeMaster;
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void BlendAnimationManager_Release(BlendAnimation* blend);
    int AnimNodes_BlowBranch(Gfx::AnimNode* node);
    void BlendAnimation_Init(BlendAnimation* blend);
    void BlendManager_Create();
    BlendAnimation* BlendManager_GetBlendAnimation();
    BlendAnimation* GenerateBlend(Gfx::AnimNodeEx* node, Gfx::AnimationData* data, float t, Gfx::AnimModelMaster* master);

    Process_Base* m_thingManager;
    Process_Base* m_collisions;
    u8 pad24[0x30 - 0x24];
    BlendAnimation m_blends[16];
};

// DYNINIT: PMR 0x004F6740 // STANDIN: aggregate initializer spelling guessed (Vector3() placeholder for the unset translation)
static Gfx::AnimNode s_singleNode = { Vector_Base::m_zero, Vector3(), 0, 0, 0xFF, 0 };

// GLOBAL: PMR 0x0050ABAC
Gfx::AnimModelMaster Motions_Process::s_singleNodeMaster = { 1, "NoName", 0, 0, &s_singleNode };

// FUNCTION: PMR 0x00446DA0 // PSP: Motions_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Motions_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        m_thingManager = mgr->GetProcess(0x128ABB0F);
        m_collisions = mgr->GetProcess(0x129936DD);
        m_active = 1;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x128ABB0F:
            m_thingManager = p;
            break;
        case 0x129936DD:
            m_collisions = p;
            break;
        }
    }
}

// FUNCTION: PMR 0x00446E00 // PSP: Motions_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Motions_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        if (m_active)
            m_active = 0;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x128ABB0F:
            m_thingManager = 0;
            break;
        case 0x129936DD:
            m_collisions = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x00448200 // PSP: Motions_Process::BlendAnimationManager_Release(BlendAnimation*)
void Motions_Process::BlendAnimationManager_Release(BlendAnimation* blend)
{
    if (blend)
        blend->m_flags &= ~1;
}

// FUNCTION: PMR 0x00448210 // PSP: Motions_Process::AnimNodes_BlowBranch(Gfx::AnimNode*)
int Motions_Process::AnimNodes_BlowBranch(Gfx::AnimNode* node)
{
    int count = 1;
    Gfx::AnimNode* child = (Gfx::AnimNode*)((u8*)node + 0x20);
    if (node->m_flags & 3)
        return 0;
    node->m_flags |= 2;
    for (u32 i = 0; i < node->m_childCount; i++)
    {
        count += AnimNodes_BlowBranch(child);
        child = (Gfx::AnimNode*)((u8*)child + child->m_size * 32);
    }
    return count;
}

// FUNCTION: PMR 0x00448270 // PSP: Motions_Process::BlendAnimation_Init(BlendAnimation*)
void Motions_Process::BlendAnimation_Init(BlendAnimation* blend)
{
    memset(blend, 0, sizeof(BlendAnimation));
    blend->m_start = 0;
}

// FUNCTION: PMR 0x00448290 // PSP: Motions_Process::BlendManager_Create()
void Motions_Process::BlendManager_Create()
{
    memset(m_blends, 0, sizeof(m_blends));
}

// FUNCTION: PMR 0x004482B0 // PSP: Motions_Process::BlendManager_GetBlendAnimation()
BlendAnimation* Motions_Process::BlendManager_GetBlendAnimation()
{
    for (u32 i = 0; i < 16; i++)
    {
        BlendAnimation* blend = &m_blends[i];
        if (!(blend->m_flags & 1))
        {
            BlendAnimation_Init(blend);
            blend->m_flags |= 1;
            return blend;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x004484A0 // PSP: Motions_Process::GenerateBlend(Gfx::AnimNodeEx*, Gfx::AnimationData*, float, Gfx::AnimModelMaster*)
BlendAnimation* Motions_Process::GenerateBlend(Gfx::AnimNodeEx* node, Gfx::AnimationData* data, float t, Gfx::AnimModelMaster* master)
{
    BlendAnimation* blend = BlendManager_GetBlendAnimation();
    if (!blend)
        return 0;
    for (u32 i = 0; i < data->m_frameCount; i++)
    {
        blend->m_frames[i].m_pos = node->m_frames[i].m_pos;
        blend->m_frames[i].m_rot = node->m_frames[i].m_rot;
    }
    return blend;
}

// FUNCTION: PMR 0x00448520 // PSP: Motions_Process::Shutdown(ProcessManager*)
bool Motions_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00448530 // PSP: Motions_Process::Startup(ProcessManager*)
bool Motions_Process::Startup(ProcessManager* mgr)
{
    return true;
}

struct MotionRange { float m_start, m_end; };
struct Script_Motion
{
    u8 pad0[PMR_SCRIPTMOTION_ANIM];
    Gfx::AnimationData* m_anim;
    Gfx::AnimModelMaster* m_master;
    u8 pad14[PMR_SCRIPTMOTION_BLENDSCALE - PMR_SCRIPTMOTION_MASTER - sizeof(void*)];
    float m_blendScale;
    u8 pad28[PMR_SCRIPTMOTION_FLAGS - PMR_SCRIPTMOTION_BLENDSCALE - 4];
    u8 m_hasIdle;
    u8 m_hasMove;
    u8 m_loops;
    u8 m_hasExtra;
    MotionRange* m_idle;
    MotionRange* m_move;
    MotionRange* m_extra;
};
class Player_Base;
class Thing_Base
{
public:
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual void v6(); virtual void v7(); virtual void v8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void v9(); virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13();
    virtual void SetPlayer(Player_Base* player);
    u8 pad4[PMR_THING_PREV - sizeof(void*)];
    Thing_Base* m_nextSlave;
};
struct MotionSlaves { __w64 unsigned int m_0; Thing_Base* m_head; };   // ThingList's manager, newest
struct MotionScene { u8 pad0[PMR_THINGMANAGER_MOTIONS]; Motions_Process* m_motions; };
#if !defined(_MSC_VER)
class Motion_19 { public: void Init(); };
#endif
class Motion
{
public:
    u8 pad0[PMR_MOTION_SCRIPT];
    Script_Motion* m_def;
    u8 m_loop;
    u8 m_boneCap;
    u8 m_state : 4;
    u8 m_b4 : 1;
    u8 m_b5 : 1;
    u8 m_done : 1;
    u8 m_b7 : 1;
    u8 pad17;
#if defined(_MSC_VER)
    u32* m_bones;
    MotionSlaves m_slaves;
    u8 pad24[0x28 - 0x24];
    BlendAnimation* m_blend;
    MotionScene* m_scene;
    float m_time;
    float m_prevTime;
    float m_rawTime;
    u8 pad3c[0xF0 - 0x3C];
#else
    float m_time;
    u32* m_bones;
    MotionSlaves m_slaves;
    u8 pad24[PMR_MOTION_BLEND - PMR_MOTION_SLAVES - 2 * sizeof(void*)];
    BlendAnimation* m_blend;
    MotionScene* m_scene;
    float m_prevTime;
    float m_rawTime;
    u8 pad3c[PMR_MOTION_PLAYER - PMR_MOTION_TIME2 - 8];
#endif
    Player_Base* m_player;

    void Init();
    void Init(Gfx::AnimNodeEx* node, Script_Motion* def, float keyFrame, float blendTime);
    void SetKeyFrame(float t);
    void SetPlayer(Player_Base* player);
    void WildCard_Reload();
    void WildCard_ResetLoop2();
};

// FUNCTION: PMR 0x00447C50 // PSP: Motion::SetKeyFrame(float)
void Motion::SetKeyFrame(float t)
{
    m_state = 0;
    m_rawTime = t;
    m_prevTime = t;
    m_time = t;
    Script_Motion* def = m_def;
    if (def->m_hasIdle && def->m_idle->m_start <= t && def->m_idle->m_end >= t)
    {
        m_state = 0;
        return;
    }
    if (def->m_hasMove && def->m_move->m_start <= t && def->m_move->m_end >= t)
    {
        m_state = 1;
        return;
    }
    if (def->m_hasIdle && def->m_extra->m_start <= t && def->m_extra->m_end >= t)
        m_state = 2;
}

// FUNCTION: PMR 0x00447D00 // PSP: Motion::SetPlayer(Player_Base*)
void Motion::SetPlayer(Player_Base* player)
{
    m_player = player;
    for (Thing_Base* s = m_slaves.m_head; s; )
    {
        Thing_Base* next = s->m_nextSlave;
        s->SetPlayer(player);
        s = next;
    }
}

// FUNCTION: PMR 0x00447FC0 // PSP: Motion::WildCard_Reload()
void Motion::WildCard_Reload()
{
    if (m_def->m_hasExtra)
    {
        m_time = m_def->m_extra->m_start;
        m_state = 2;
        m_loop = 1;
    }
    else
    {
        m_time = m_def->m_move->m_end;
        m_loop = 1;
    }
}

// FUNCTION: PMR 0x00448020 // PSP: Motion::WildCard_ResetLoop2()
void Motion::WildCard_ResetLoop2()
{
    m_time = m_def->m_move->m_end;
    m_state = 1;
}

// FUNCTION: PMR 0x00449BD0 // PSP: Motion::Init(Gfx::AnimNodeEx*, Script_Motion*, float, float)
void Motion::Init(Gfx::AnimNodeEx* node, Script_Motion* def, float keyFrame, float blendTime)
{
    if (m_blend)
    {
        m_scene->m_motions->BlendAnimationManager_Release(m_blend);
        m_blend = 0;
    }
    float start = keyFrame;
    float len = blendTime * def->m_blendScale;
    Gfx::AnimationData* anim = def->m_anim;
    if (keyFrame + len > anim->m_end)
        start = keyFrame - (anim->m_end - anim->m_start);
    Motions_Process* motions = m_scene->m_motions;
    m_blend = motions->GenerateBlend(node, anim, start + len, m_def->m_master);
    if (m_blend)
    {
        m_blend->m_start = start;
        m_blend->m_blendTime = blendTime;
    }
    m_def = def;
#if defined(_MSC_VER)
    Init();
#else
    ((Motion_19*)this)->Init();
#endif
    SetKeyFrame(keyFrame);
}

#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(Motion, m_def) == PMR_MOTION_SCRIPT && offsetof(Motion, m_loop) == PMR_MOTION_FLAGS
              && offsetof(Motion, m_time) == PMR_MOTION_TIME && offsetof(Motion, m_bones) == PMR_MOTION_BONES
              && offsetof(Motion, m_slaves) == PMR_MOTION_SLAVES && offsetof(Motion, m_blend) == PMR_MOTION_BLEND
              && offsetof(Motion, m_scene) == PMR_MOTION_SCENE && offsetof(Motion, m_prevTime) == PMR_MOTION_TIME2
              && offsetof(Motion, m_player) == PMR_MOTION_PLAYER, "Motion (pmr/MotionView.h)");
static_assert(offsetof(Script_Motion, m_master) == PMR_SCRIPTMOTION_MASTER && offsetof(Script_Motion, m_hasIdle) == PMR_SCRIPTMOTION_FLAGS
              && offsetof(Script_Motion, m_idle) == 0x68 && offsetof(Thing_Base, m_nextSlave) == PMR_THING_PREV, "Script_Motion / Thing_Base");
static_assert(offsetof(Motions_Process, m_blends) == PMR_MOTIONS_BLENDS, "unit_00440000.cpp's C4482F0 view (pmr/MotionView.h)");
#pragma clang diagnostic pop
#endif
