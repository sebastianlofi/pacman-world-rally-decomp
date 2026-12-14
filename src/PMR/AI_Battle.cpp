#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/AI_Base.h"
#include "pmr/ViewSize.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/Players_Process.h"
#include <math.h>

#pragma comment(linker, "/alternatename:?g_4F84B8@@3MB=__real@00000000")
#pragma comment(linker, "/alternatename:?g_4F84EC@@3MB=__real@3f800000")

class Thing_PMR_Kart;
class AI_Battle;

struct NavPoint
{
    u8 pad0[0x20];
    Vector m_pos;
    u32 m_outCount;
    const float* m_outDist;
    const int* m_out;
    u32 m_childCount;
    const int* m_children;
    float m_radius;
    u8 m_flags;
    u8 pad49[0x50 - 0x49];
    float m_speed;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(NavPoint, m_radius) == 0x58 && __builtin_offsetof(NavPoint, m_speed) == 0x64),
              "the translated NavPoint natively (m_radius 0x58)");
#endif

// A planned route: up to 28 nav points.
struct AINavPath
{
    NavPoint* m_nodes[0x1C];
    s16 m_current;
    s16 m_last;
    int m_startNode;
    int m_goalNode;
};

#if defined(_MSC_VER)
typedef u32 AbF32; typedef int AbPtr;
#define AB_1E10 0x501502F9   // 1.0e10f
#else
typedef float AbF32; typedef const void* AbPtr;
#define AB_1E10 1.0e10f
#endif
class NavPoints_Process
{
public:
    u32 GetTotalNavPoints();
    NavPoint* GetNavPoint(int id);
    int FillPointerArrayPath(void* route, AINavPath* path, int max);
    int FindIndexOfNearestNavPoint(Vector* pos, int hint, int a, AbF32 kind, AbPtr b);
    void* FindPath(int from, int to);
};

namespace CollisionLib { struct PMR_VIEW_ALIGN16 CollisionInfo { u8 data[PMR_SIZEOF_CollisionInfo]; }; }
class Collisions_Process
{
public:
    void RayHitsTerrain(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* hit);
    bool IsTargetInLineOfSight(Vector* from, Vector* to, int a, u32 mask);
};

class Thing_Base;
struct DOMHit { u32 m_0; Thing_Base* m_thing; u32 m_8; };
class DynamicObjectManager_Process
{
public:
#if defined(_MSC_VER)
    virtual void V00();
#else
    virtual ~DynamicObjectManager_Process();
#endif
    virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14();
    virtual u32 GetObjectsWithinRadius(Vector* sphere, u32 mask, DOMHit* hits, u32 max);
};

struct PickupData { int m_kind; };
struct Script_Item
{
    u8 pad0[0xB];
    u8 m_class;
    u8 padc[PMR_VIEW_SIZE(0x14 - 0xC, 0x14)];
    u8 pad14[PMR_VIEW_SIZE(0x20 - 0x14, 0x10)];
    PickupData* m_pickup;
};

class Player_AI;

class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetMatrix();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9(); virtual void V10(); virtual void V11(); virtual void V12();
    virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22();
    virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29();
    virtual int GetHitPoints();
    virtual void SetHitPoints(int hp, Thing_Base* from);
    virtual int GetMaxHitPoints();
    float AngleToTarget(Matrix* m, Vector* target);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_pThingManager;
    u8 pad1c[PMR_KPAD(0x1C, 0x30)];
    u32 m_released : 1;
    u32 m_hidden : 1; PMR_KBITS_END
    bool IsReleased() const { return m_released; }
    bool IsHidden() const { return m_hidden; }
    u8 pad34[PMR_KPAD(0x34, 0x130)];
};

// The pickups AIState_SeekPickup looks for.
class Thing_Item : public Thing_Base
{
public:
    const void* m_targetInfo;
    u8 pad134[0x150 - 0x134];
    Script_Item* m_150;
    u8 pad154[0x15C - 0x154];
    s16 m_15c;
    u8 pad15e[PMR_VIEW_SIZE(0x180 - 0x15E, 0x26)];
    u8 m_active;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Thing_Item, m_150) == 0x1A0 && __builtin_offsetof(Thing_Item, m_15c) == 0x1B0
              && __builtin_offsetof(Thing_Item, m_active) == 0x1D8), "Thing_Item's m_script / m_life / m_180 natively");
#endif

class Thing_PMR_Kart : public Thing_Base
{
public:
    virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual void V38(); virtual void V39(); virtual void V40(); virtual void V41(); virtual void V42();
    virtual void V43(); virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47();
    virtual void V48(); virtual void V49(); virtual void V50(); virtual void V51(); virtual void V52();
    virtual void V53(); virtual void V54(); virtual void V55(); virtual void V56(); virtual void V57();
    virtual void V58(); virtual void V59(); virtual void V60(); virtual void V61(); virtual void V62();
    virtual void V63(); virtual void V64(); virtual void V65(); virtual void V66(); virtual void V67();
    virtual void V68(); virtual void V69(); virtual void V70(); virtual void V71(); virtual void V72();
    virtual void V73(); virtual void V74(); virtual void V75(); virtual void V76(); virtual void V77();
    virtual void V78(); virtual void V79(); virtual void V80();
#if !defined(_MSC_VER)
    virtual bool IsOfType(u32 id); virtual u32 GetTypeID();
#endif
    virtual void V81(); virtual void V82();
    virtual void V83(); virtual void V84();
    virtual bool GetIsInvincible();
    u8 pad130[0x134 - 0x130];
    u32 m_134;
    u8 pad138[PMR_KPAD(0x138, 0x5B8)];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8EC)];
    float m_speed;
    u8 pad8f0[PMR_KPAD(0x8F0, 0x958)];
    int m_958;
};

// Player_AI::GetControl() returns the AI's Control_Game<38> (IO button / axis state).
class Control_Game
{
public:
    virtual int GetState(u32 button);
    virtual bool Held(u32 button, u32 a, char b);
    virtual bool Down(u32 button, u32 a, char b);
    virtual bool Up(u32 button);
    virtual float Value(u32 button);
    virtual float GetMultiTapTimer(u32 button);
    virtual void SetDown(u32 button);
    virtual void SetUp(u32 button);
    virtual void SetValue(u32 button, float value);
    virtual char IsCleared(u32 button);
    virtual void ClearButton(u32 button);
    virtual void Clear();
    u8 pad4[0x2A0 - 4];
    float m_steer;
};

class Player_AI
{
public:
    virtual ~Player_AI();
    virtual void OnNetDataChange();
    virtual void OnNetEvent();
    virtual void OnNetInstanceDestroy();
    virtual void GetPlayerHuman();
    virtual char IsHumanPlayer();
    virtual Control_Game* GetControl();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x30)];
    Player_AI* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    Thing_PMR_Kart* m_thing;
    u8 pad48[4];
    u32 m_index;
};

class AIStateBase
{
public:
    AIStateBase() { m_next = 0; }
    virtual void Init(AI_Battle* ai) { m_ai = ai; m_active = 1; }
    virtual bool Heartbeat_Internal(bool done) { return false; }
    virtual bool InputHeartbeat_Internal(bool done) { return false; }
    void Heartbeat(bool done);
    void InputHeartbeat(bool done);
    AIStateBase* m_next;
    AI_Battle* m_ai;
    u8 m_active;
};

class AIState_Attack : public AIStateBase
{
public:
    AIState_Attack();
    virtual void Init(AI_Battle* ai);
    virtual bool Heartbeat_Internal(bool done);
    virtual bool InputHeartbeat_Internal(bool done);
    Thing_PMR_Kart* m_victim;
    float m_maxAngle;
    float m_range;
    u32 m_timer;
    int m_mode;
    u8 m_lockedOn;
    u8 m_25;
};

class AIState_SeekPickup : public AIStateBase
{
public:
    AIState_SeekPickup();
    virtual void Init(AI_Battle* ai);
    virtual bool Heartbeat_Internal(bool done);
    Thing_Item* m_pickup;
    u32 m_timer;
};

class AIState_PatrolNavPath : public AIStateBase
{
public:
    AIState_PatrolNavPath();
    virtual void Init(AI_Battle* ai);
    virtual bool Heartbeat_Internal(bool done);
    int m_navIndex;
};

class AI_Battle : public AI_Base
{
public:
    AI_Battle();
    virtual ~AI_Battle();
    virtual char Init(Player_AI* player);
    virtual void Release();
    virtual void Heartbeat();
    virtual void InputHeartbeat();
    void SetCurrentTarget(Vector* p, char track);
    void Reset();
    void SeekTarget();
    void DriveToTarget(Vector* to);
    void UpdateNavPath(Vector* pos, AINavPath* path, bool replan, bool skip);
    u8 m_14;
    u8 pad15[3];
    AIStateBase* m_states;
    AIState_Attack m_attack;
    AIState_SeekPickup m_seekPickup;
    AIState_PatrolNavPath m_patrolNavPath;
    AINavPath m_navPath;
    Vector m_targetPos;
    Vector* m_target;
    u32 m_stateTimer;
    float m_speedLimit;
    u32 m_10c;
    s16 m_steer;
    u8 m_112;
    u8 pad113;
    s16 m_reverse;
    u8 pad116[0x120 - 0x116];
    Vector m_lastPos;
    u32 m_130;
};

// FUNCTION: PMR 0x004010B0 sym=??_GAI_Base@@UAEPAXI@Z

// FUNCTION: PMR 0x004010E0 // PSP: AIStateBase::InputHeartbeat(char)
void AIStateBase::InputHeartbeat(bool done)
{
    AIStateBase* n = this;
    do {
        if (n->m_active && n->InputHeartbeat_Internal(done))
            done = true;
        n = n->m_next;
    } while (n);
}

// FUNCTION: PMR 0x00401110
AIState_Attack::AIState_Attack()
{
}

// FUNCTION: PMR 0x00401120
void AIState_Attack::Init(AI_Battle* ai)
{
    m_victim = 0;
    m_timer = 0;
    m_lockedOn = 0;
    m_mode = 0;
    AIStateBase::Init(ai);
}

// FUNCTION: PMR 0x00401140
bool AIState_Attack::InputHeartbeat_Internal(bool done)
{
    if (!done && m_lockedOn)
    {
        m_ai->m_player->GetControl()->SetValue(2, 1.0f);
        m_ai->m_player->GetControl()->SetDown(2);
        m_ai->m_player->GetControl()->SetValue(3, 1.0f);
    }
    return done;
}

// FUNCTION: PMR 0x004011A0
AIState_SeekPickup::AIState_SeekPickup()
{
}

// FUNCTION: PMR 0x004011B0
void AIState_SeekPickup::Init(AI_Battle* ai)
{
    m_timer = 0;
    m_pickup = 0;
    AIStateBase::Init(ai);
}

// FUNCTION: PMR 0x004011D0
AIState_PatrolNavPath::AIState_PatrolNavPath()
{
}

// FUNCTION: PMR 0x004011E0
void AIState_PatrolNavPath::Init(AI_Battle* ai)
{
    m_navIndex = -1;
    AIStateBase::Init(ai);
}

// FUNCTION: PMR 0x00401200
AI_Battle::~AI_Battle()
{
}

// FUNCTION: PMR 0x00401210
char AI_Battle::Init(Player_AI* player)
{
    char ok = false;
    if (player)
    {
        m_attack.Init(this);
        m_seekPickup.Init(this);
        m_patrolNavPath.Init(this);
        m_attack.m_next = &m_seekPickup;
        m_seekPickup.m_next = &m_patrolNavPath;
        m_states = &m_attack;
        m_player = player;
        ok = true;
        m_112 = 1;
        m_reverse = 0;
        m_14 = 0;
    }
    return ok;
}

// FUNCTION: PMR 0x00401270
void AI_Battle::Release()
{
    m_player = 0;
}

// FUNCTION: PMR 0x00401280
void AI_Battle::Reset()
{
    m_target = 0;
    m_stateTimer = 0;
    m_112 = 0;
    m_reverse = 0;
    m_10c = 0;
    m_130 = 0;
}

// FUNCTION: PMR 0x004012B0 // PSP: AI_Battle::DriveToTarget(Vector*)
void AI_Battle::DriveToTarget(Vector* to)
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    Control_Game* ctrl = m_player->GetControl();
    int v;                      // one int for all four ramp results
    u8 throttle = 0xFF;
    u8 brake = 0;
    bool turning = false;
    if (!m_reverse) {
        float ang = kart->AngleToTarget(kart->GetMatrix(), to);
        ang *= 57.295776f;
        float spd2 = kart->GetVelocity()->MagnitudeSquared();
        float spd = sqrtf(spd2);
        float dist = ((Vector*)kart->GetMatrix()->m[3])->Distance(*to);
        if (m_14 == 1) {
            if (dist > 50.0f) {
                m_14 = 0;
            } else {
                turning = true;
                m_steer = (s16)(ang * 50.0f);
            }
        }
        if (m_14 == 0) {
            float a = fabsf(ang);
            if (!(a <= 5.0f) && spd2 != 0.0f && !(a <= 15.0f) && !(a <= 25.0f) && !(a <= 70.0f) && !(dist > 500.0f)) {
                if (kart->m_speed > 10.0f && dist > 50.0f) {
                    m_reverse = ang > 0.0f ? -1 : 1;
                } else {
                    turning = true;
                    m_14 = 1;
                    m_steer = (s16)(ang * 50.0f);
                }
            } else {
                m_steer = (s16)(ang * -50.0f);
            }
        }
        if (dist < 10.0f) {
            float d0 = (float)(dist - 0.0);
            v = 255 - (int)(255.0f * (d0 * 0.1f));
            if (v > 255)
                v = 255;
            if (v > 0)
                brake = v;
            throttle = 0;
        } else if (dist < 20.0f) {
            v = (int)(255.0f * ((dist - 10.0f) * 0.1f));
            if (v < 255)
                throttle = v;
        }
        if (m_speedLimit == 0.0f)
            m_speedLimit = 400.0f;
        float slow = m_speedLimit * 0.1f;
        float near = m_speedLimit - slow;
        if (m_speedLimit != 0.0f && spd > m_speedLimit && brake != 255) {
            float hi = slow + m_speedLimit;
            v = (int)((spd - m_speedLimit) / (hi - m_speedLimit) * 255.0f);
            if (v > 255)
                v = 255;
            if (brake < v)
                brake = v;
            throttle = 0;
        } else if (m_speedLimit != 0.0f && spd > near && throttle) {
            v = 255 - (int)((spd - near) / (m_speedLimit - near) * 255.0f);
            if (throttle > v)
                throttle = v;
        }
        if (m_steer > 127)
            m_steer = 127;
        else if (m_steer < -127)
            m_steer = -127;
        if (!turning || fabsf(kart->m_speed) > 2.0f)
            ctrl->m_steer = (float)(s8)m_steer;
        if (kart->m_5b8 > 0) {
            if (!throttle) {
                if (brake && !(u8)((kart->m_134 >> 14) & 1))
                    ctrl->SetValue(1, brake * 0.003921569f);
            } else {
                if (turning)
                    ctrl->SetValue(1, throttle * 0.003921569f);
                else
                    ctrl->SetValue(0, throttle * 0.003921569f);
            }
        }
    } else {
        if (kart->m_speed > 2.0f) {
            ctrl->m_steer = (float)(m_reverse < 0 ? -127 : 127);
            ctrl->SetValue(1, 1.0f);
        } else {
            m_reverse = 0;
        }
    }
}

// FUNCTION: PMR 0x004017B0
void AI_Battle::SetCurrentTarget(Vector* p, char track)
{
    if (track)
    {
        if (p == m_target)
            return;
        m_target = p;
    }
    else
    {
        if (m_target == &m_targetPos && p->x == m_targetPos.x && p->y == m_targetPos.y && p->z == m_targetPos.z)
            return;
        m_targetPos = *p;
        m_target = &m_targetPos;
    }
    m_navPath.m_startNode = -1;
    m_navPath.m_goalNode = -1;
    m_navPath.m_current = 0;
    m_navPath.m_last = -1;
}

// FUNCTION: PMR 0x00401850 // PSP: AI_Battle::UpdateNavPath(Vector*, AINavPath*, char, char)
void AI_Battle::UpdateNavPath(Vector* pos, AINavPath* path, bool replan, bool skip)
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    NavPoints_Process* nav = kart->m_pThingManager->m_pNavPoints;
    if (replan)
    {
        pos->y += 2.0f;
        int goal = nav->FindIndexOfNearestNavPoint(pos, path->m_last, 1, AB_1E10, 0);
        pos->y -= 2.0f;
        if (path->m_goalNode != goal)
            path->m_last = -1;
        if (path->m_current > path->m_last)
        {
            path->m_last = -1;
            path->m_startNode = -1;
            ((Vector*)kart->GetMatrix()->m[3])->y += 2.0f;
            path->m_startNode = nav->FindIndexOfNearestNavPoint((Vector*)kart->GetMatrix()->m[3], path->m_startNode, 1, AB_1E10, 0);
            ((Vector*)kart->GetMatrix()->m[3])->y -= 2.0f;
            void* route = nav->FindPath(path->m_startNode, goal);
            if (route)
                path->m_last = nav->FillPointerArrayPath(route, path, 0x1C) - 1;
            path->m_current = 0;
            path->m_goalNode = goal;
        }
    }
    for (;;)
    {
        for (;;)
        {
            if (path->m_current > path->m_last)
                return;
            NavPoint* p = path->m_nodes[path->m_current];
            float r = p->m_radius;
            if (!(r * r > ((Vector*)kart->GetMatrix()->m[3])->DistanceSquared(path->m_nodes[path->m_current]->m_pos)))
                break;
            path->m_current++;
        }
        if (!skip)
            return;
        if (path->m_nodes[path->m_current]->m_flags & 4)
            return;
        if (path->m_current >= path->m_last)
            return;
        Vector v;
        v = *(Vector*)kart->GetMatrix()->m[3];
        v.y += 2.0f;
        u32 mask = kart->m_pThingManager->GetDOMMaskDefault(1);
        Collisions_Process* c = kart->m_pThingManager->m_pCollisions;
        if (!c->IsTargetInLineOfSight(&v, &path->m_nodes[path->m_current + 1]->m_pos, 1, mask))
            return;
        path->m_current++;
    }
}

// FUNCTION: PMR 0x00401A40 // PSP: AIStateBase::Heartbeat(char)
void AIStateBase::Heartbeat(bool done)
{
    if (m_active && Heartbeat_Internal(done))
        done = true;
    if (m_next)
        m_next->Heartbeat(done);
    else if (!done)
    {
        AI_Battle* ai = m_ai;
        if (ai->m_target)
        {
            ai->m_target = 0;
            ai->m_navPath.m_startNode = -1;
            ai->m_navPath.m_goalNode = -1;
            ai->m_navPath.m_current = 0;
            ai->m_navPath.m_last = -1;
        }
    }
}

// FUNCTION: PMR 0x00401AB0 // PSP: AIState_Attack::Heartbeat_Internal(char)
bool AIState_Attack::Heartbeat_Internal(bool done)
{
    Thing_PMR_Kart* me = m_ai->m_player->m_thing;
    if (m_victim && (!m_victim->GetHitPoints() || m_victim->GetIsInvincible()))
    {
        m_ai->SetCurrentTarget(0, true);
        m_victim = 0;
        m_timer = 0;
    }
    if (m_timer > g_iDeltaTimeMS)
        m_timer -= g_iDeltaTimeMS;
    else
        m_timer = 0;
    if (!done)
    {
        int mode = me->m_pThingManager->m_pGameSettings->GetCodeVariable(0x809, m_ai->m_player->m_index, 0, 0, 0);
        if (mode)
        {
            bool fresh = false;
            if (mode != m_mode)
            {
                m_lockedOn = 0;
                m_timer = 0;
                m_mode = mode;
            }
            if (m_timer == 0)
            {
                fresh = true;
                switch (mode)
                {
                case 1:
                case 4:
                    m_range = 250.0f;
                    m_maxAngle = 30.0f;
                    m_25 = 1;
                    break;
                case 2:
                    m_range = 0.0f;
                    m_maxAngle = 0.0f;
                    break;
                case 3:
                    m_range = -1.0f;
                    m_25 = 0;
                    m_timer = RandomAdd_s32(1000, 3000);
                    break;
                case 5:
                    m_range = 500.0f;
                    m_maxAngle = 70.0f;
                    m_25 = 0;
                    m_timer = RandomAdd_s32(1000, 1000);
                    break;
                case 6:
                    m_range = 500.0f;
                    m_maxAngle = 20.0f;
                    m_25 = 0;
                    m_timer = RandomAdd_s32(1000, 2000);
                    break;
                case 7:
                    m_range = 150.0f;
                    m_maxAngle = 180.0f;
                    m_25 = 0;
                    m_timer = RandomAdd_s32(2000, 1000);
                    break;
                case 8:
                    m_range = 400.0f;
                    m_maxAngle = 20.0f;
                    m_25 = 0;
                    m_timer = RandomAdd_s32(1000, 1000);
                    break;
                }
            }
            if (!m_victim && m_range >= 0.0f)
            {
                float bestDist = 99999.0f;
                Thing_PMR_Kart* best = 0;
                for (Player_AI* p = (Player_AI*)me->m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next)
                {
                    Thing_PMR_Kart* t = p->m_thing;
                    if (t && t != me && t->GetHitPoints() > 0 && !t->GetIsInvincible())
                    {
                        float d = ((Vector&)t->GetMatrix()->m[3]).DistanceSquared((Vector&)me->GetMatrix()->m[3]);
                        if (!best || d < bestDist)
                        {
                            bestDist = d;
                            best = t;
                        }
                    }
                }
                m_victim = best;
            }
            if (fresh)
            {
                if (m_victim)
                {
                    m_lockedOn = 0;
                    float dist = ((Vector&)m_victim->GetMatrix()->m[3]).DistanceSquared((Vector&)me->GetMatrix()->m[3]);
                    if (fabsf(me->AngleToTarget(me->GetMatrix(), (Vector*)m_victim->GetMatrix()->m[3]) * 57.295776f) < m_maxAngle)
                        m_lockedOn = 1;
                }
                else if (m_range < 0.0f)
                    m_lockedOn = 1;
                else
                    m_lockedOn = 0;
            }
            else
                m_lockedOn = 0;
            if (m_victim && m_range >= 0.0f)
            {
                if (!me->GetMaxHitPoints() || me->GetHitPoints() * 100 / me->GetMaxHitPoints() > 40)
                {
                    switch (((GameSettings_Process_Game*)me->m_pThingManager->m_pGameSettings)->m_3be4)
                    {
                    case 6:
                    case 7:
                    case 8:
                        if (((Vector&)m_victim->GetMatrix()->m[3]).DistanceSquared((Vector&)me->GetMatrix()->m[3]) < 60000.0f)
                        {
                            m_ai->SetCurrentTarget((Vector*)m_victim->GetMatrix()->m[3], true);
                            done = true;
                        }
                        break;
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                    case 9:
                    case 10:
                    case 11:
                        m_ai->SetCurrentTarget((Vector*)m_victim->GetMatrix()->m[3], true);
                        done = true;
                        break;
                    }
                }
            }
        }
    }
    return done;
}

// FUNCTION: PMR 0x00401E60 // PSP: AIState_SeekPickup::Heartbeat_Internal(char)
bool AIState_SeekPickup::Heartbeat_Internal(bool done)
{
    Thing_PMR_Kart* me = m_ai->m_player->m_thing;
    if (m_timer > g_iDeltaTimeMS)
        m_timer -= g_iDeltaTimeMS;
    else
        m_timer = 0;
    if (m_pickup && (me->m_958 > 0 || m_pickup->IsReleased() || m_pickup->IsHidden()))
    {
        m_pickup = 0;
        m_timer = 7500;
    }
    if (!done)
    {
        int health;
        if (!me->GetMaxHitPoints())
            health = 100;
        else
            health = me->GetHitPoints() * 100 / me->GetMaxHitPoints();
        float range = 500.0f;
        bool weapons = false;
        switch (((GameSettings_Process_Game*)me->m_pThingManager->m_pGameSettings)->m_3be4)
        {
        case 6:
        case 7:
        case 8:
            if (health > 70)
            {
                range = 2000.0f;
                m_timer = 0;
                weapons = true;
            }
            break;
        }
        if (health < 50)
        {
            m_timer = 0;
            if (m_pickup && m_pickup->m_150->m_class != 0x11)
                m_pickup = 0;
            range = 10000.0f;
        }
        if (m_timer == 0 && m_pickup == 0 && !(me->m_958 > 0))
        {
            u32 mask = me->m_pThingManager->GetThingTypeData(0x129B0D7B)->m_domMask;
            Vector pos;
            pos = (Vector&)me->GetMatrix()->m[3];
            pos.y += 2.0f;
            Vector sphere;
            sphere = pos;
            sphere.w = range;
            DOMHit hits[64];
            u32 n = me->m_pThingManager->m_pDynamicObjectManager->GetObjectsWithinRadius(&sphere, mask, hits, 64);
            for (u32 i = 0; i < n; i++)
            {
                Thing_Item* t = (Thing_Item*)hits[i].m_thing;
                if (t)
                {
                    Script_Item* type = t->m_150;
                    PickupData* pd = type->m_pickup;
                    if (t->m_active && t->m_15c <= 0 &&
                        ((weapons && type->m_class == 0x10 && pd &&
                          (pd->m_kind == 0 || pd->m_kind == 2 || pd->m_kind == 4 || pd->m_kind == 3)) ||
                         (!weapons && ((health > 50 && type->m_class != 0x11) || (health <= 50 && type->m_class == 0x11)))))
                    {
                        Vector d;
                        d.x = t->GetMatrix()->m[3][0] - pos.x;
                        d.y = t->GetMatrix()->m[3][1] - pos.y;
                        d.z = t->GetMatrix()->m[3][2] - pos.z;
                        if (DotProduct(d, (Vector&)me->GetMatrix()->m[2]) > 0.0f)
                        {
                            m_pickup = t;
                            break;
                        }
                    }
                }
            }
        }
        if (m_pickup)
        {
            m_ai->SetCurrentTarget((Vector*)m_pickup->GetMatrix()->m[3], true);
            m_ai->m_14 = 0;
            done = true;
        }
    }
    return done;
}

// FUNCTION: PMR 0x00402170 // PSP: AIState_PatrolNavPath::Heartbeat_Internal(char)
bool AIState_PatrolNavPath::Heartbeat_Internal(bool done)
{
    Thing_PMR_Kart* k = m_ai->m_player->m_thing;
    if (k->m_958 > 0)
        m_navIndex = -1;
    bool r = done;
    if (!done)
    {
        if (m_navIndex == -1)
        {
            NavPoints_Process* nav = k->m_pThingManager->m_pNavPoints;
            m_navIndex = nav->FindIndexOfNearestNavPoint((Vector*)k->GetMatrix()->m[3], -1, 1, AB_1E10, 0);
        }
        else
        {
            NavPoint* n = k->m_pThingManager->m_pNavPoints->GetNavPoint(m_navIndex);
            if (n && n->m_pos.DistanceSquared(*(Vector*)k->GetMatrix()->m[3]) < 50000.0f)
                m_navIndex = RandomArraySelection(k->m_pThingManager->m_pNavPoints->GetTotalNavPoints());
        }
        if (m_navIndex != -1)
        {
            Vector* target = &k->m_pThingManager->m_pNavPoints->GetNavPoint(m_navIndex)->m_pos;
            AI_Battle* b = m_ai;
            if (target != b->m_target)
            {
                b->m_target = target;
                b->m_navPath.m_startNode = -1;
                b->m_navPath.m_goalNode = -1;
                b->m_navPath.m_current = 0;
                b->m_navPath.m_last = -1;
            }
            m_ai->m_14 = 0;
            r = true;
        }
    }
    return r;
}

PMR_VIEW_SIZE_CHECK(AI_Battle, PMR_SIZEOF_AI_Battle)

// FUNCTION: PMR 0x00402280
AI_Battle::AI_Battle()
{
}

// FUNCTION: PMR 0x004022B0
void AI_Battle::Heartbeat()
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    if (kart && kart->m_958 > 0)
        SetCurrentTarget(0, true);
    if (m_130 > 0)
        m_130--;
    if (m_10c > g_iDeltaTimeMS)
        m_10c -= g_iDeltaTimeMS;
    else
        m_10c = 0;
    if (m_stateTimer > g_iDeltaTimeMS)
    {
        m_states->Heartbeat(true);
        m_stateTimer -= g_iDeltaTimeMS;
    }
    else
    {
        m_states->Heartbeat(false);
        m_stateTimer = 100;
    }
    m_lastPos = *(Vector*)kart->GetMatrix()->m[3];
}

// FUNCTION: PMR 0x00402380 // PSP: AI_Battle::SeekTarget()
void AI_Battle::SeekTarget()
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    Vector eye;
    eye = *(Vector*)kart->GetMatrix()->m[3];
    eye.y += 2.0f;
    if (!m_target)
        return;
    Vector dest;
    float t;
    Vector to;
    CollisionLib::CollisionInfo hit;
    bool direct = false;
    if (((Vector*)kart->GetMatrix()->m[3])->DistanceSquared(*m_target) < 10000.0f)
    {
        t = 1.0f;
        to = *m_target;
        to.y += 2.0f;
        kart->m_pThingManager->m_pCollisions->RayHitsTerrain(&eye, &to, &t, &hit);
        if (t == 1.0f)
            direct = true;
    }
    if (!direct)
    {
        bool fresh = false;
        if (m_navPath.m_goalNode == -1)
        {
            m_10c = RandomAdd_s32(0x2EE, 500);
            fresh = true;
        }
        UpdateNavPath(m_target, &m_navPath, fresh, 0);
        if (m_navPath.m_current <= m_navPath.m_last)
        {
            if (!m_10c)
            {
                t = 1.0f;
                to = m_navPath.m_nodes[m_navPath.m_current]->m_pos;
                to.y += 2.0f;
                kart->m_pThingManager->m_pCollisions->RayHitsTerrain(&eye, &to, &t, &hit);
                if (t < 1.0f)
                {
                    m_navPath.m_startNode = -1;
                    m_navPath.m_goalNode = -1;
                    m_navPath.m_current = 0;
                    m_navPath.m_last = -1;
                    UpdateNavPath(m_target, &m_navPath, true, 0);
                    m_10c = RandomAdd_s32(0x2EE, 500);
                }
            }
            if (m_navPath.m_current <= m_navPath.m_last)
            {
                dest = m_navPath.m_nodes[m_navPath.m_current]->m_pos;
                m_speedLimit = m_navPath.m_nodes[m_navPath.m_current]->m_speed;
            }
            else
            {
                m_navPath.m_startNode = -1;
                m_navPath.m_goalNode = -1;
                m_navPath.m_current = 0;
                m_navPath.m_last = -1;
                dest = *m_target;
                m_speedLimit = 0;
            }
        }
        else
        {
            dest = *m_target;
            m_speedLimit = 0;
        }
    }
    else
    {
        m_navPath.m_startNode = -1;
        m_navPath.m_goalNode = -1;
        m_navPath.m_current = 0;
        m_navPath.m_last = -1;
        dest = *m_target;
        m_speedLimit = 0;
    }
    if (m_lastPos.DistanceSquared(*(Vector*)kart->GetMatrix()->m[3]) < 0.5f)
    {
        if (++m_130 < 10)
            goto steer;
        m_130 = 20;
    }
    if (m_130 >= 10)
    {
        Vector d;
        d = eye;
        d -= dest;
        d.Normalize();
        dest = eye;
        d *= 20.0f;
        dest -= d;
    }
steer:
    DriveToTarget(&dest);
}

// FUNCTION: PMR 0x00402680 // PSP: AI_Battle::InputHeartbeat()
void AI_Battle::InputHeartbeat()
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    m_player->GetControl()->Clear();
    if (!kart)
    {
        m_112 = 1;
        return;
    }
    if (m_112)
        Reset();
    SeekTarget();
    m_states->InputHeartbeat(false);
}

class C4026F0_Base
{
public:
    C4026F0_Base(int a);
    u8 pad0[0xC];
};
class C4026F0 : public C4026F0_Base
{
public:
    int m_c;
    C4026F0(int a, int b);
};

#if defined(_MSC_VER)
// FUNCTION: PMR 0x004026F0
C4026F0::C4026F0(int a, int b) : C4026F0_Base(a)
{
    m_c = b;
}
#endif

// FUNCTION: PMR 0x00402710 sym=??_GAI_Battle@@UAEPAXI@Z

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_speed, 0x8EC); PMR_KOFFSET(Thing_PMR_Kart, m_958, 0x958);
