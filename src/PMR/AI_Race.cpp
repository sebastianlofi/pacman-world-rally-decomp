#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/TimeHandler.h"
#include "pmr/math_util.h"
#include "pmr/AI_Base.h"
#include "pmr/ViewSize.h"
#include "pmr/GameSettings_Process_Game.h"
#include <math.h>

#pragma comment(linker, "/alternatename:?g_4F853C@@3MB=__real@bf800000")
#ifndef PMR_V1
#define PMR_V1(n) virtual void n();
#endif
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

struct S403910_Info;

struct S403910_Entry { float m_gap; float m_lo; float m_hi; };
struct Script_PMR_Racing_AI
{
    u32 m_0;
    S403910_Entry* m_4;
    u32 m_8;
    S403910_Entry* m_c;
    float m_10;
};

class ControlGame
{
public:
    virtual int GetState(u32 button);
    virtual bool Held(u32 button, u32 taps, char noTimer);
    virtual bool Down(u32 button, u32 taps, char released);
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
    float m_2a0;
};

class Player_Human;
class Thing_PMR_Kart;
struct EngineProcesses;
class Player_PMR_TrackLogic
{
public:
    virtual ~Player_PMR_TrackLogic();
    virtual void OnNetDataChange();
    virtual void OnNetEvent();
    virtual void OnNetInstanceDestroy();
    virtual Player_Human* GetPlayerHuman();
    virtual bool IsHumanPlayer();
    virtual ControlGame* GetControl();
    void ResetPlayerNavPointPositionInfo();
    u8 pad4[PMR_PLAYER_ENGINE - sizeof(void*)];
    EngineProcesses* m_engine;
    u8 pad1c[PMR_PLAYER_THING - PMR_PLAYER_ENGINE - sizeof(void*)];
    Thing_PMR_Kart* m_thing;
    u8 pad48[4];
    int m_playerNum;
    u8 pad50[PMR_PLAYER_REMOTE - PMR_PLAYER_NUM - 4];
    u8 m_remote;
    u8 pad61[PMR_TRACK_NAVPOINT - PMR_PLAYER_REMOTE - 1];
    int m_8c;
    float m_90;
    u8 pad94[4];
    float m_98;
    int m_lapCount;
    u8 pada0[0xAE - 0xA0];
    u16 m_ae;
    u8 m_b0;
    u8 m_b1;
    u8 m_b2;
};
class Player_AI : public Player_PMR_TrackLogic
{
};

struct GameOptions { u8 pad0[PMR_WORLDHEADER_PACING]; struct GameOptionsC4* m_c4; };
struct GameOptionsC4 { s32 m_0; void* m_4; Script_PMR_Racing_AI* m_8; };
class World_Process { public: GameOptions* World_GetWorldData(); };
struct WorldHolder { World_Process* m_world; };
struct EngineProcessesBase { void* pad0[0x4C / 4]; };
struct EngineProcesses : EngineProcessesBase, WorldHolder {};

class S403F70_Kart;
class Motion
{
public:
    void InitAllSlavesNow(S403F70_Kart* k, void* id, u8 code, void* at);
    void ReleaseSlavesByType(u8 code);
};

class S405C20_Item;
struct S405A30_Weapon;
class AI_Race : public AI_Base
{
public:
    AI_Race();
    virtual ~AI_Race();
    virtual char Init(Player_AI* player);
    virtual void Release();
    virtual void Heartbeat();
    virtual void InputHeartbeat();
    virtual void Post_MoveInternal();
    void Reset();
    bool CheckIfStuck();
    void CalcNavTargetVector();
    void DriveToTarget(float speed, Vector* target);
    void CaculateMaxSpeedFactor(Thing_PMR_Kart* kart);
    void CalculateSplinePath();
    int GetExpectedCompletionTimeMS();
    void SeekPoint();
    void Heartbeat_Navigate();
    void HandleWeapons();
    bool HandleWeapon_GreenPacBomb(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_RedPacBomb(Thing_PMR_Kart* kart, char* fire);
    char HandleWeapon_BluePacBomb(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_PacTurbo(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_Snowball(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_PacDoraBox(Thing_PMR_Kart* kart, char* fire);
    char HandleWeapon_Guardian(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_Knight(Thing_PMR_Kart* kart, char* fire);
    char HandleWeapon_StormCloud(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_PacCop(Thing_PMR_Kart* kart, char* fire);
    char HandleWeapon_IceDragon(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_BlackPacBomb(Thing_PMR_Kart* kart, char* fire);
    bool HandleWeapon_Galaga(Thing_PMR_Kart* kart, char* fire);

    // Heartbeat_Navigate's accessors.
    bool ShortcutActive() { return m_c0 > 0; }
    int History(int i) { return m_7c[i]; }
    int DriverId() { return m_player->m_playerNum; }
    struct VecP { Vector* p; };
    VecP Point(u32 i) { VecP r; r.p = &m_e0[i]; return r; }

    Vector m_20;
    Vector m_30;
    Vector m_40;
    u32 m_50;
    int m_54;
    int m_58;
    int m_5c;
    int m_60;
    float m_64;
    int m_68;
    u16 m_6c[8];
    int m_7c[8];
    int m_9c;
    S405C20_Item* m_a0;
    s8 m_a4;
    u8 pada5[3];
    int m_a8;
    int m_ac;
    int m_b0;
    int m_b4;
    int m_b8;
    int m_bc;
    int m_c0;
    u8 m_c4;
    u8 padc5;
    s16 m_c6;
    u8 m_c8;
    u8 padc9[3];
    int m_cc;
    S405A30_Weapon* m_d0;
    u8 m_d4;
    u8 padd5[3];
    float m_d8;
    float m_dc;
    Vector m_e0[32];
    u32 m_2e0;
    u8 m_2e4;
    u8 pad2e5[3];
    float m_2e8;
};

// FUNCTION: PMR 0x004028C0 // STANDIN: emitted through a dead if (0) reference in AI_Race::Init
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x004028F0 // PSP: AI_Race::~AI_Race()
AI_Race::~AI_Race()
{
}

// FUNCTION: PMR 0x00402900 // PSP: AI_Race::Release()
void AI_Race::Release()
{
    m_player = 0;
}

extern "C" float RandomNumberGenerator_GetRandomFloat(float lo, float hi);
// FUNCTION: PMR 0x00402910 // PSP: AI_Race::Reset()
void AI_Race::Reset()
{
    m_a4 = 0;
    m_68 = 0;
    m_ac = 0;
    m_a8 = 0;
    m_c0 = 0;
    m_64 = RandomNumberGenerator_GetRandomFloat(0.85f, 1.3f);
    m_b0 = 0;
    m_c4 = 0;
    m_d0 = 0;
    m_c8 = 0;
    m_d8 = 0;
    m_2e4 = 0;
    m_2e8 = 0;
    m_b4 = 3000;
    m_b8 = 1;
}

extern "C" float RandomNumberGenerator_GetRandomFloat(float lo, float hi);
struct S402990_Track { u8 pad0[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_100; };
struct S402990_Kart
{
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    S402990_Track* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x138)];
    __w64 int m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x248)];
    __w64 int m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x8FC)];
    int m_8fc;
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x958)];
    int m_958;
    u8 pad95c[PMR_KPAD(0x95C, 0x9F0)];
    float m_9f0;
};
// FUNCTION: PMR 0x00402990 // PSP: AI_Race::Heartbeat()
void AI_Race::Heartbeat()
{
    S402990_Kart* k = (S402990_Kart*)m_player->m_thing;
    if (!k)
        return;
    if (m_64 > 1.0f && (k->m_900 > 0 || k->m_138 != k->m_248))
        k->m_9f0 = 1.0f;
    else
        k->m_9f0 = m_64;
    if (!m_c8)
    {
        if (k->m_958 > 0)
            m_c8 = 1;
    }
    else if (k->m_958 <= 0)
    {
        m_2e4 = 0;
        k->m_250.ReleaseSlavesByType(0x9B);
        k->m_250.ReleaseSlavesByType(0x9C);
        k->m_flags |= 0x400;
        m_9c = -1;
        m_50 = 0;
        m_54 = 0;
        m_58 = 0;
        m_5c = 10000;
        m_60 = -1;
        m_a0 = 0;
        for (int i = 0; i < 8; i++)
        {
            m_6c[i] = 0;
            m_7c[i] = -1;
        }
        m_c8 = 0;
    }
    if (k->m_8fc > 0 && m_b4 <= 0)
    {
        m_b4 = 3000;
        m_64 = RandomNumberGenerator_GetRandomFloat(0.65f, 1.1f);
    }
    if (!m_player->m_remote && !m_8)
    {
        k->m_18->m_100->SetCodeVariable(0x7E6, m_player->m_playerNum, 0, 0, 2, 0);
        k->m_18->m_100->SetCodeVariable(0x7E6, m_player->m_playerNum, 0, 0, 4, 0);
        k->m_18->m_100->SetCodeVariable(0x7E6, m_player->m_playerNum, 0, 0, 3, 0);
    }
}

inline float Dot402B10(const Vector* a, const Vector* b) { return DotProduct(*a, *b); }
struct S402B10_Node { u8 pad0[PMR_VIEW_SIZE(0x50, 0x64)]; float m_50; };
class NavPoints_Process_3 { public: S402B10_Node* GetNavPoint(int id); };
struct S402B10_World { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process_3* m_cc; };
class Thing_Base_3
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    float AngleToTarget(Matrix* m, Vector* target);
    PMR_V1(a00) PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V1(a10) PMR_V1(a11)
#if !defined(_MSC_VER)
    virtual ~Thing_Base_3();
#endif
    PMR_V1(a12) PMR_V1(a13) PMR_V1(a20) PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V1(a30) PMR_V1(a31) PMR_V1(a32) PMR_V1(a33) PMR_V16(b) PMR_V16(c)
    virtual int GetNode();
    u8 pad4[PMR_VIEW_SIZE(0x14, 0x28)];
    S402B10_World* m_18;
    u8 pad1c[PMR_KART(0x8E0) - PMR_VIEW_SIZE(0x1C, 0x38)];
    int m_8e0;
};
// FUNCTION: PMR 0x00402B10 // PSP: AI_Race::CheckIfStuck()
bool AI_Race::CheckIfStuck()
{
    Thing_Base_3* kart = (Thing_Base_3*)m_player->m_thing;
    NavPoints_Process_3* nav = kart->m_18->m_cc;
    S402B10_Node* n = nav->GetNavPoint(kart->GetNode());
    if (n && n->m_50 != 0.0f && n->m_50 < 15.0f)
        return false;
    if (m_54 == 0)
    {
        if (!m_player->m_b0 && m_player->m_b1 != 1)
        {
            m_50++;
            if (m_50 >= 10)
            {
                m_54 = 20;
                m_c6 = kart->AngleToTarget(kart->GetBody(), &m_20) < 0.0f ? -0x7F : 0x7F;
                m_30 = *(Vector*)kart->GetBody()->m[2];
            }
        }
        else if (kart->m_8e0 < 500 && m_40.DistanceSquared(*(Vector*)kart->GetBody()->m[3]) < 0.5f)
        {
            m_50++;
            if (m_50 >= 10)
            {
                m_54 = 20;
                m_c6 = kart->AngleToTarget(kart->GetBody(), &m_20) < 0.0f ? -0x7F : 0x7F;
                m_30 = *(Vector*)kart->GetBody()->m[2];
            }
        }
        else
            m_50 = 0;
        m_40 = *(Vector*)kart->GetBody()->m[3];
        if (m_54 == 0)
            return false;
    }
    else if (m_54 < 0)
    {
        m_54++;
        return false;
    }
    m_player->GetControl()->m_2a0 = (char)m_c6;
    if (--m_54 == 0)
        m_54 = -120;
    m_player->GetControl()->SetValue(1, 1.0f);
    Dot402B10((Vector*)kart->GetBody()->m[2], &m_30);
    m_60 = -1;
    m_9c = -1;
    for (int i = 0; i < 8; i++)
    {
        m_6c[i] = 0;
        m_7c[i] = -1;
    }
    m_player->ResetPlayerNavPointPositionInfo();
    return true;
}

struct S402D00_Node { u8 pad0[0x20]; Vector m_20; u8 pad30[PMR_VIEW_SIZE(0x10, 0x20)]; int* m_40; float m_44; };   // (NavPoint: m_pos, m_children, m_radius)
class NavPoints_Process_8 { public: S402D00_Node* GetNavPoint(int id); S402D00_Node* Next(S402D00_Node* n) { return GetNavPoint(*n->m_40); } };

class S402D00_Driver;
struct S402D00_Race { u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; S402D00_Driver* m_2c; };
struct S402D00_World { u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)]; S402D00_Race* m_bc; u8 padc0[PMR_VIEW_SIZE(0xC, 0x18)]; NavPoints_Process_8* m_cc; };
class S402D00_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    S402D00_World* m_18;
};
class S402D00_Driver
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V1(b0)
    virtual bool IsHuman();
    u8 pad4[PMR_VIEW_SIZE(0x18, 0x30)];
    S402D00_Driver* m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x24, 0x28)];
    S402D00_Kart* m_44;
    u8 pad48[PMR_VIEW_SIZE(0x48, PMR_TRACK(0x90) - 0x70)];
    float m_90;
    u8 pad94[PMR_VIEW_SIZE(0x3B8 - 0x94, 0x408 - PMR_TRACK(0x94))];
    float m_3b8;
};
// FUNCTION: PMR 0x00402D00 // PSP: AI_Race::CalcNavTargetVector()
void AI_Race::CalcNavTargetVector()
{
    int id = m_60;
    if (id == -1)
        return;
    S402D00_Kart* kart = (S402D00_Kart*)m_player->m_thing;
    for (u16 i = 0; i < 8; i++)
        if (m_7c[i] == id)
            break;
    NavPoints_Process_8* nav = kart->m_18->m_cc;
    S402D00_Node* n = nav->GetNavPoint(id);
    if (n)
    {
        Vector* t = &m_20;
        *t = n->m_20;
        float best = 1000.0f;
        S402D00_Driver* ahead = 0;
        for (S402D00_Driver* d = kart->m_18->m_bc->m_2c; d; d = d->m_1c)
        {
            float gap = m_player->m_90 - d->m_90;
            if (gap > 0.0f && gap < best)
            {
                ahead = d;
                best = gap;
            }
        }
        if (ahead && best < 100.0f)
        {
            Vector rel;
            rel = *(Vector*)ahead->m_44->GetBody()->m[3];
            rel -= *(Vector*)kart->GetBody()->m[3];
            Matrix* b = kart->GetBody();
            bool left = DotProduct(rel, *(Vector*)b->m[0]) < 0.0f;
            if (!ahead->IsHuman())
            {
                if (ahead->m_3b8 > 0.0f)
                    left = false;
                else if (ahead->m_3b8 < 0.0f)
                    left = true;
            }
            if (left)
            {
                if (m_2e8 < 0.5f)
                    m_2e8 += 0.25f;
            }
            else
            {
                if (m_2e8 > -0.5f)
                    m_2e8 -= 0.25f;
            }
        }
        else if (m_2e8 > 0.0f)
        {
            m_2e8 -= 0.01f;
            if (m_2e8 < 0.0f)
                m_2e8 = 0.0f;
        }
        else if (m_2e8 < 0.0f)
        {
            m_2e8 += 0.01f;
            if (m_2e8 > 0.0f)
                m_2e8 = 0.0f;
        }
        Vector dir;
        dir = kart->m_18->m_cc->Next(n)->m_20;
        dir -= n->m_20;
        dir.Normalize();
        Vector up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Vector side;
        side.Cross(up, dir);
        side *= n->m_44 * m_2e8;
        *t += side;
    }
    else
        m_60 = -1;
}

struct RsNode { u8 pad0[PMR_VIEW_SIZE(0x48, 0x5C)]; u8 m_48; };
class NavPoints_Process_1 { public: RsNode* GetNavPoint(int id); };
struct RsWorld { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process_1* m_cc; };
class Thing_Base
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetBody();
    virtual Vector* GetVelocity();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
#if !defined(_MSC_VER)
    virtual ~Thing_Base();
#endif
    virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual void V36(); virtual void V37(); virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43();
    virtual void V44(); virtual void V45(); virtual void V46(); virtual void V47();
    virtual void V48(); virtual void V49(); virtual void V50();
    virtual int GetNode();
    float AngleToTarget(const Matrix* f, const Vector* p);
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    RsWorld* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x134)];
    u32 m_134;
    u8 pad138[PMR_KPAD(0x138, 0x900)];
    int m_900;
};
class RsTarget
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix* GetBody();
};

// FUNCTION: PMR 0x00402FD0 // PSP: AI_Race::DriveToTarget(float, Vector*)
void AI_Race::DriveToTarget(float speed, Vector* target)
{
    Thing_Base* kart = (Thing_Base*)m_player->m_thing;
    ControlGame* ctrl = m_player->GetControl();
    u8 hop = 0;
    u8 brake = 0;
    float ang = 0.0f;
    if (m_a0) {
        ang = kart->AngleToTarget(kart->GetBody(), (Vector*)((RsTarget*)m_a0)->GetBody()->m[3]) * 57.295776f;
        if (fabsf(ang) < 90.0f) {
            if (fabsf(ang) > 45.0f)
                m_a0 = 0;
            else
                target = (Vector*)((RsTarget*)m_a0)->GetBody()->m[3];
        } else {
            m_a0 = 0;
        }
        if (!m_a0)
            m_ac = 3000;
    }
    if (!m_a0)
        ang = kart->AngleToTarget(kart->GetBody(), &m_20) * 57.295776f;
    float spd2 = kart->GetVelocity()->MagnitudeSquared();
    float spd = sqrtf(spd2);
    float a = fabsf(ang);
    if (!(a <= 5.0f) && spd2 != 0.0f) {
        if (a <= 15.0f) {
            m_c6 = (s16)(m_a0 ? ang * -50.0f : ang * -8.0f);
        } else if (a <= 25.0f) {
            NavPoints_Process_1* nav = kart->m_18->m_cc;
            RsNode* n = nav->GetNavPoint(kart->GetNode());
            if ((!n || !(n->m_48 & 2)) && speed > 200.0f && spd > 150.0f)
                hop = 0x7F;
            m_c6 = (s16)(m_a0 ? ang * -50.0f : ang * -9.0f);
        } else {
            NavPoints_Process_1* nav = kart->m_18->m_cc;
            RsNode* n = nav->GetNavPoint(kart->GetNode());
            if ((!n || !(n->m_48 & 2)) && speed > 200.0f && spd > 150.0f)
                hop = 0x7F;
            m_c6 = (s16)(ang * -50.0f);
        }
    } else {
        m_c6 = (s16)(m_a0 ? ang * -50.0f : ang * -7.0f);
    }
    int v;                      // one int for all four ramp results
    u8 throttle = 0xFF;
    float dist = ((Vector*)kart->GetBody()->m[3])->Distance(*target);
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
    if (speed == 0.0f)
        speed = 150.0f;
    if (m_68 > 0)
        speed *= 1.5f;
    float slow = speed * 0.1f;
    float near = speed - slow;
    if (speed != 0.0f && spd > speed && brake != 255) {
        v = (int)((spd - speed) / (slow + speed - speed) * 255.0f);
        if (v > 255)
            v = 255;
        if (brake < v)
            brake = v;
        throttle = 0;
    } else if (speed != 0.0f && spd > near && throttle) {
        v = 255 - (int)((spd - near) / (speed - near) * 255.0f);
        if (throttle > v)
            throttle = v;
    }
    if (m_c6 > 127)
        m_c6 = 127;
    else if (m_c6 < -127)
        m_c6 = -127;
    ctrl->m_2a0 = (float)(s8)m_c6;
    if (!throttle && !hop) {
        if (brake && m_68 <= 0 && !(u8)((kart->m_134 >> 14) & 1))
            ctrl->SetValue(1, brake * 0.003921569f);
    } else {
        if (kart->m_900 <= 0)
            ctrl->SetValue(0, throttle * 0.003921569f);
        if (hop) {
            if ((m_a4 < 0 && m_c6 > 0) || (m_a4 > 0 && m_c6 < 0 && m_68 < 200))
                m_a4 = 0;
            if (!m_a4 || m_68 < 200) {
                ctrl->SetValue(5, hop * 0.003921569f);
                if (!m_a4)
                    ctrl->SetDown(5);
                m_68 = 250;
                m_a4 = (s8)m_c6;
            }
        }
    }
}

extern "C" int RandomAdd_s32(int a, int b);

class C403560_Kart;
struct C403560_Hit { u32 m_0; C403560_Kart* m_obj; u32 m_8; };
class C403560_Space { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual u32 Query(Vector* s, u32 id, C403560_Hit* hits, u32 max); };
struct C403560_Racer { u8 pad0[PMR_VIEW_SIZE(0x98, 0xD4)]; float m_98; int m_9c; u8 pada0[0xE]; u16 m_ae; };
class Players_Process_PMR { public: C403560_Racer* GetPlayerByRaceRank(int r); };
struct C403560_Def { u8 pad0[PMR_VIEW_SIZE(0x14, 0x24)]; u32 m_14; };   // ThingTypeData::m_domMask
class ThingManager_Process
{
public:
    C403560_Def* GetThingTypeData(u32 hash);
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    C403560_Space* m_b8;
    Players_Process_PMR* m_bc;
    u8 padc0[PMR_VIEW_SIZE(0x40, 0x80)];
    GameSettings_Process* m_100;
};
class C403560_Kart
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process* m_18;
};
// FUNCTION: PMR 0x00403560 // PSP: AI_Race::HandleWeapon_RedPacBomb(Thing_PMR_Kart*, char*)
bool AI_Race::HandleWeapon_RedPacBomb(Thing_PMR_Kart* thing, char* wait)
{
    C403560_Kart* kart = (C403560_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(15000, 10000);
        m_d4 = 0;
    }
    *wait = 1;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
    {
        return true;
    }
    else
    {
        u32 id = kart->m_18->GetThingTypeData(0x18721B16)->m_14;
        Vector pos;
        pos = *(Vector*)kart->GetBody()->m[3];
        pos.y += 2.0f;
        if (m_player->m_ae > 1)
        {
            return true;
        }
        else
        {
            *wait = 0;
            C403560_Racer* leader = kart->m_18->m_bc->GetPlayerByRaceRank(2);
            if (leader)
            {
                int lap = m_player->m_lapCount;
                if (lap >= (int)kart->m_18->m_100->GetCodeVariable(0x7D6, 0, 0, 0, 0) - 1 && leader->m_98 - m_player->m_98 > 1000.0f)
                    return true;
            }
            {
                Vector sphere;
                sphere = pos;
                sphere.w = 80.0f;
                C403560_Hit hits[8];
                u32 n = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
                for (u32 i = 0; i < n; i++)
                {
                    if (found)
                        return found;
                    C403560_Kart* o = hits[i].m_obj;
                    if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
                    {
                        Vector d;
                        d.Sub(*(Vector*)o->GetBody()->m[3], *(Vector*)kart->GetBody()->m[3]);
                        if (DotProduct(d, *(Vector*)kart->GetBody()->m[2]) <= 0.0f)
                            found = true;
                    }
                }
                return found;
            }
        }
    }
}

// FUNCTION: PMR 0x00403770 // PSP: AI_Race::HandleWeapon_BluePacBomb(Thing_PMR_Kart*, char*)
char AI_Race::HandleWeapon_BluePacBomb(Thing_PMR_Kart* kart, char* fire)
{
    *fire = 1;
    return true;
}

// FUNCTION: PMR 0x00403780 // PSP: AI_Race::HandleWeapon_Guardian(Thing_PMR_Kart*, char*)
char AI_Race::HandleWeapon_Guardian(Thing_PMR_Kart* kart, char* fire)
{
    *fire = 1;
    return true;
}

extern "C" int RandomAdd_s32(int a, int b);
// FUNCTION: PMR 0x00403790 // PSP: AI_Race::HandleWeapon_Knight(Thing_PMR_Kart*, char*)
bool AI_Race::HandleWeapon_Knight(Thing_PMR_Kart* kart, char* fire)
{
    bool r = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(8000, 10000);
        m_d4 = 0;
    }
    if (m_cc > 0)
        m_cc -= g_iDeltaTimeMS;
    *fire = 1;
    u16 s = m_player->m_ae;
    if (s > 4)
        r = true;
    else if (s > 2 && m_cc <= 0)
        r = true;
    return r;
}

// FUNCTION: PMR 0x00403810 // PSP: AI_Race::HandleWeapon_PacCop(Thing_PMR_Kart*, char*)
bool AI_Race::HandleWeapon_PacCop(Thing_PMR_Kart* kart, char* fire)
{
    bool r = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(8000, 10000);
        m_d4 = 0;
    }
    if (m_cc > 0)
        m_cc -= g_iDeltaTimeMS;
    *fire = 1;
    u16 s = m_player->m_ae;
    if (s > 4)
        r = true;
    else if (s > 2 && m_cc <= 0)
        r = true;
    return r;
}

// FUNCTION: PMR 0x00403890 // PSP: AI_Race::HandleWeapon_StormCloud(Thing_PMR_Kart*, char*)
char AI_Race::HandleWeapon_StormCloud(Thing_PMR_Kart* kart, char* fire)
{
    *fire = 1;
    return true;
}

// FUNCTION: PMR 0x004038A0 // PSP: AI_Race::HandleWeapon_IceDragon(Thing_PMR_Kart*, char*)
char AI_Race::HandleWeapon_IceDragon(Thing_PMR_Kart* kart, char* fire)
{
    *fire = 1;
    return true;
}

extern "C" int RandomAdd_s32(int a, int b);
class C4038B0_Kart
{
public:
    PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3)
    PMR_V16(b) PMR_V16(c) PMR_V16(d) PMR_V16(e) PMR_V1(f0) PMR_THING_TYPE_SLOTS PMR_V1(f1) PMR_V1(f2) PMR_V1(f3)
    virtual void Horn();
    u8 pad4[PMR_KPAD(0x4, 0x5B8)];
    u32 m_5b8;
};
// FUNCTION: PMR 0x004038B0
bool AI_Race::HandleWeapon_PacTurbo(Thing_PMR_Kart* thing, char* done)
{
    C4038B0_Kart* kart = (C4038B0_Kart*)thing;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(30000, 0);
        m_d4 = 0;
    }
    *done = 1;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc > 0 && kart->m_5b8 > 0)
        kart->Horn();
    return true;
}

extern "C" float RandomNumberGenerator_GetRandomFloat(float lo, float hi);
extern "C" int RandomNumberGenerator_GetRandomInteger(int lo, int hi);
class S403910_Racer { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) virtual __w64 int IsActive(); u8 pad4[PMR_VIEW_SIZE(0x4C - 4, 0x74 - 8)]; int m_4c; u8 pad50[PMR_VIEW_SIZE(0x98 - 0x50, 0xD4 - 0x78)]; float m_98; int m_9c; u8 pada0[0xAE - 0xA0]; u16 m_ae; };
class Players_Process_PMR_2 { public: S403910_Racer* GetPlayerByRaceRank(int slot); };
struct S403910_Info { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; void** m_18; void** m_1c; };
struct S403910_Game { u8 pad0[PMR_VIEW_SIZE(0xBC, 0xE0)]; Players_Process_PMR_2* m_bc; u8 padc0[PMR_VIEW_SIZE(0x100 - 0xC0, 0x80)]; GameSettings_Process* m_100; };
struct S403910_Kart { u8 pad0[PMR_KPAD(0x0, 0x18)]; S403910_Game* m_18; u8 pad1c[PMR_KPAD(0x1C, 0x138)]; void* m_138; void* Track() { return m_138; } GameSettings_Process* GetRules() { return m_18->m_100; } };
// FUNCTION: PMR 0x00403910 // PSP: AI_Race::CaculateMaxSpeedFactor(Thing_PMR_Kart*)
void AI_Race::CaculateMaxSpeedFactor(Thing_PMR_Kart* thing)
{
    S403910_Kart* kart = (S403910_Kart*)thing;
    if (m_4 != 0)
    {
        if (m_9)
        {
            u32 laps = kart->GetRules()->GetCodeVariable(0x7D6, 0, 0, 0, 0);
            if (m_player->m_lapCount >= (int)(laps - 1))
            {
                m_9 = 0;
                if (laps > 1)
                {
                    float sum = 0.0f;
                    for (u32 i = 0; i < laps - 1; i++)
                    {
                        int id = m_player->m_playerNum;
                        sum += (float)kart->GetRules()->GetCodeVariable(0x7DC, id, 0, i, 0);
                    }
                    float avg = sum / (float)(laps - 1) * 0.001f;
                    if (avg < m_4->m_10) m_dc = avg;
                }
            }
        }
        float target = m_4->m_10;
        if (m_dc > 0.0f) target = m_dc;
        if (!m_9 && target != 0.0f)
        {
            float dist = m_player->m_98;
            m_64 = 1.0f;
            m_d8 = 400.0f;
            if (!(dist < 300.0f))
            {
                float t = (float)kart->GetRules()->GetCodeVariable(0x7D6, 0, 0, 0, 0) * target;
                if (t > 0.0f)
                {
                    int id = m_player->m_playerNum;
                    float rem = t - (float)(kart->GetRules()->GetCodeVariable(0x7DD, id, 0, 0, 0) / 1000);
                    if (rem > 0.0f)
                    {
                        m_d8 = m_player->m_98 / rem;
                        if (m_d8 > 0.0f) m_64 = 1.5f;
                    }
                }
            }
        }
        else
        {
            Players_Process_PMR_2* rs = kart->m_18->m_bc;
            S403910_Racer* p;
            p = rs->GetPlayerByRaceRank(1);
            int k = 2;
            while (p)
            {
                if (p->IsActive()) break;
                p = rs->GetPlayerByRaceRank(k);
                k++;
            }
            if (p == 0)
                m_64 = 1.0f;
            else if (p->m_ae > m_player->m_ae)
            {
                float d = p->m_98 - m_player->m_98;
                Script_PMR_Racing_AI* tb = m_4;
                u32 n = tb->m_0;
                for (u16 j = 0; j < m_4->m_0; j++)
                {
                    if (d > tb->m_4[j].m_gap || j == n - 1)
                    {
                        m_64 = RandomNumberGenerator_GetRandomFloat(tb->m_4[j].m_lo, tb->m_4[j].m_hi);
                        break;
                    }
                }
            }
            else
            {
                float d = m_player->m_98 - p->m_98;
                Script_PMR_Racing_AI* tb = m_4;
                u32 n = tb->m_8;
                for (u16 j = 0; j < m_4->m_8; j++)
                {
                    if (d > tb->m_c[j].m_gap || j == n - 1)
                    {
                        m_64 = RandomNumberGenerator_GetRandomFloat(tb->m_c[j].m_lo, tb->m_c[j].m_hi);
                        break;
                    }
                }
            }
        }
    }
    else
        m_64 = 1.0f;
    if (m_64 > 1.0f)
    {
        if (kart->Track() == *((S403910_Info*)((GameSettings_Process_Game*)kart->GetRules())->GetGameData())->m_1c || kart->Track() == *((S403910_Info*)((GameSettings_Process_Game*)kart->GetRules())->GetGameData())->m_18)
            m_64 = 1.0f;
    }
    m_b0 = RandomNumberGenerator_GetRandomInteger(1500, 4000);
}

class __declspec(align(16)) S403CE0_Vec : public Vector { public: S403CE0_Vec(); using Vector::operator=; };
inline void S403CE0_EarlyH() { S403CE0_Vec v[2]; v[0] = v[1]; }
struct S403CE0_Node
{
    u8 pad0[0x20];
    Vector m_20;
    u8 pad30[PMR_VIEW_SIZE(0xC, 0x18)];
    u32 m_3c;
    int* m_40;
    u8 pad44[6];
    u16 m_4a;
    u8 m_4c;
};
class NavPoints_Process_7 { public: S403CE0_Node* GetNavPoint(int id); };
struct S403CE0_World { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process_7* m_cc; };
class S403CE0_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    S403CE0_World* m_18;
    NavPoints_Process_7* Graph() { return m_18->m_cc; }
    u8 pad1c[PMR_KPAD(0x1C, 0x31)];
    u8 m_31;
};
struct S403CE0_Racer { u8 pad0[0x44]; S403CE0_Kart* m_44; u8 pad48[0x8C - 0x48]; int m_8c; };

// FUNCTION: PMR 0x00403CE0 // PSP: AI_Race::CalculateSplinePath()
void AI_Race::CalculateSplinePath()
{
    S403CE0_Kart* kart = (S403CE0_Kart*)m_player->m_thing;
    S403CE0_Node* n;
    if (kart && (n = kart->m_18->m_cc->GetNavPoint(m_player->m_8c)) != 0 && (n->m_4a & 0x200))
    {
        S403CE0_Vec pts[16];
        bool stop = false;
        u32 cnt = 1;
        pts[0] = *(Vector*)kart->GetBody()->m[3];
        while (cnt < 16 && !stop)
        {
            NavPoints_Process_7* g = kart->Graph();
            S403CE0_Node* nx = g->GetNavPoint(n->m_40[0]);
            u32 i = 1;
            while (i < n->m_3c)
            {
                if (nx->m_4c)
                    break;
                g = kart->Graph();
                nx = g->GetNavPoint(n->m_40[i]);
                i++;
            }
            pts[cnt++] = nx->m_20;
            stop = !(nx->m_4a & 0x200);
            n = nx;
        }
        S403CE0_Vec tmp[16];
        for (u32 s = 0; s < 32; s++)
        {
            for (u32 j = 0; j < cnt; j++)
                tmp[j] = pts[j];
            for (u32 m = cnt - 1; m > 0; m--)
            {
                for (u32 q = 0; q < m; q++)
                {
                    Vector v;
                    v = tmp[q];
                    Vector d;
                    d.x = (tmp[q + 1].x - v.x) * (1.0f / 31.0f);
                    d.y = (tmp[q + 1].y - v.y) * (1.0f / 31.0f);
                    d.z = (tmp[q + 1].z - v.z) * (1.0f / 31.0f);
                    v.x += (float)s * d.x;
                    v.y += (float)s * d.y;
                    v.z += (float)s * d.z;
                    tmp[q] = v;
                }
            }
            m_e0[s] = tmp[0];
        }
        m_2e0 = 1;
        m_2e4 = 1;
        kart->m_31 &= ~4;
    }
}

struct S403F70_Ids { u8 pad0[PMR_VIEW_SIZE(0xC, 0x10)]; void* m_c; void* m_10; };   // Script_Slave_ARRAY*
struct S403F70_Fxd { u8 pad0[PMR_VIEW_SIZE(0x10, 0x18)]; S403F70_Ids* m_10; };
struct S403F70_Fxl { S403F70_Fxd* m_0; };
struct S403F70_Def { u8 pad0[PMR_KSCRIPT(0xB4)]; S403F70_Fxl* m_b4; u8 padb8[PMR_KSCRIPT(0xBC) - PMR_KSCRIPT(0xB8)]; u8* m_bc; };
class S403F70_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    virtual Vector* GetVel();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x31)];
    u8 m_31;
    u8 pad32[PMR_KPAD(0x32, 0xA0)];
    Quaternion m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x138)];
    S403F70_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x8EC)];
    float m_8ec;
};
struct S403F70_Racer { u8 pad0[0x44]; S403F70_Kart* m_44; };
// FUNCTION: PMR 0x00403F70 // PSP: AI_Race::Post_MoveInternal()
void AI_Race::Post_MoveInternal()
{
    S403F70_Kart* kart = (S403F70_Kart*)m_player->m_thing;
    if (!kart)
        return;
    if (!m_2e4)
    {
        if (kart->m_8ec > 50.0f)
        {
            CalculateSplinePath();
            if (!m_2e4)
                return;
            kart->m_250.InitAllSlavesNow(kart, kart->m_138->m_b4->m_0->m_10->m_c, 0x9B, kart->m_138->m_bc + PMR_VIEW_SIZE(0x40, 0x68));
            kart->m_250.InitAllSlavesNow(kart, kart->m_138->m_b4->m_0->m_10->m_10, 0x9C, kart->m_138->m_bc + PMR_VIEW_SIZE(0x48, 0x78));
        }
        if (!m_2e4)
            return;
    }
    if (kart->m_8ec > 50.0f && m_2e0 < 32)
    {
        float d = g_fDeltaTimeSec  * kart->m_8ec;
        while (d > 0.0f)
        {
            if (m_2e0 >= 32)
                break;
            float dist = m_e0[m_2e0].Distance(*(Vector*)kart->GetBody()->m[3]);
            if (dist < d)
            {
                *(Vector*)kart->GetBody()->m[3] = m_e0[m_2e0];
                m_2e0++;
                d -= dist;
            }
            else
            {
                Vector dir;
                dir.Sub(m_e0[m_2e0], *(Vector*)kart->GetBody()->m[3]);
                Vector s;
                s.Scale(dir, d / dist);
                dir = *(Vector*)kart->GetBody()->m[3];
                ((Vector*)kart->GetBody()->m[3])->Add(dir, s);
                break;
            }
        }
        u32 n = m_2e0;
        u32 prev;
        if (n < 32)
            prev = n - 1;
        else
        {
            prev = 30;
            n = 31;
        }
        ((Vector*)kart->GetBody()->m[2])->Sub(*Point(n).p, *Point(prev).p);
        ((Vector*)kart->GetBody()->m[2])->Normalize();
        float sp = kart->m_8ec;
        kart->GetVel()->Scale(*(Vector*)kart->GetBody()->m[2], sp);
        ((Vector*)kart->GetBody()->m[0])->Cross(*(Vector*)kart->GetBody()->m[1], *(Vector*)kart->GetBody()->m[2]);
        ((Vector*)kart->GetBody()->m[1])->Cross(*(Vector*)kart->GetBody()->m[2], *(Vector*)kart->GetBody()->m[0]);
        ((Vector*)kart->GetBody()->m[0])->Normalize();
        ((Vector*)kart->GetBody()->m[1])->Normalize();
        kart->m_a0 = (const Matrix&)*kart->GetBody();
        return;
    }
    m_2e4 = 0;
    kart->m_250.ReleaseSlavesByType(0x9B);
    kart->m_250.ReleaseSlavesByType(0x9C);
    kart->m_31 |= 4;
}

struct S404280_Game { u8 pad[PMR_VIEW_SIZE(0x18, 0x30)]; struct { u8 pad[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_100; }* m_18; };
// FUNCTION: PMR 0x00404280 // PSP: AI_Race::GetExpectedCompletionTimeMS()
int AI_Race::GetExpectedCompletionTimeMS()
{
    S404280_Game* g = (S404280_Game*)m_player->m_thing;
    int t = (int)m_4->m_10;
    if (m_dc > 0.0f)
        t = (int)m_dc;
    return (int)g->m_18->m_100->GetCodeVariable(0x7D6, 0, 0, 0, 0) * t * 1000;
}

// FUNCTION: PMR 0x00405FE0 // PSP: acosf
inline float SafeAcos(float x)
{
    float v;
    if (x >= 1.0f)
        v = 1.0f;
    else if (x <= -1.0f)
        v = -1.0f;
    else
        v = x;
    return acosf(v);
}

PMR_VIEW_SIZE_CHECK(AI_Race, PMR_SIZEOF_AI_Race)

// FUNCTION: PMR 0x00404320 // PSP: AI_Race::AI_Race()
AI_Race::AI_Race()
{
}

struct S404330_Node { u8 pad0[0x20]; Vector m_pos; u8 pad30[PMR_VIEW_SIZE(0x20, 0x34)]; float m_speed; float m_boost; };
class NavPoints_Process_2 { public: S404330_Node* GetNavPoint(int id); };
struct S404330_Track { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process_2* m_cc; };
class Thing_PMR_Kart
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    S404330_Track* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x5B8)];
    u32 m_5b8;
    void ResetTurbo();
};
// FUNCTION: PMR 0x00404330 // PSP: AI_Race::SeekPoint()
void AI_Race::SeekPoint()
{
    Thing_PMR_Kart* kart = m_player->m_thing;
    float speed = 0.0f;
    Vector target;
    if (m_60 != -1)
    {
        CalcNavTargetVector();
        NavPoints_Process_2* path = kart->m_18->m_cc;
        S404330_Node* n = path->GetNavPoint(m_60);
        if (n)
        {
            if (n->m_boost > 0.0f)
            {
                m_64 = 1.0f;
                m_b0 = 100;
            }
            else if (m_b4 <= 0 && m_b0 <= 0)
                CaculateMaxSpeedFactor(kart);
            if (n->m_speed != 0.0f)
            {
                if (kart->m_5b8 > 0)
                    kart->ResetTurbo();
                if (m_64 > 1.0f)
                    speed = n->m_speed;
                else
                    speed = n->m_speed * m_64;
            }
            else if (m_d8 != 0.0f)
                speed = m_d8;
            else
                speed = m_64 * 400.0f;
            target = n->m_pos;
        }
        else
            m_60 = -1;
        DriveToTarget(speed, (Vector*)&target);
    }
}

extern "C" int RandomNumberGenerator_GetRandomInteger(int lo, int hi);

struct NavNode
{
    u8 pad[PMR_VIEW_SIZE(0x3C, 0x48)];
    u32 m_linkCount;
    int* m_links;
    u8 pad44[4];
    u16 m_flags;
    u8 pad4a[2];
    u8 m_weight;
};
class NavPoints_Process { public: NavNode* GetNavPoint(int id); };
struct RaceWorld { u8 pad[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process* m_nav; u8 padd0[PMR_VIEW_SIZE(0x100 - 0xD0, 0x60)]; GameSettings_Process* m_rules; };
struct RaceKart { u8 pad[PMR_KPAD(0x0, 0x18)]; RaceWorld* m_world; };

static inline NavPoints_Process* GetNav(RaceKart* k) { return k->m_world->m_nav; }
struct NavP { NavPoints_Process* p; };
static inline NavP NavOf(RaceKart* k) { NavP r; r.p = k->m_world->m_nav; return r; }
static inline RaceWorld* GetWorld(RaceKart* k) { return k->m_world; }
static inline GameSettings_Process* GetRules(RaceKart* k) { return k->m_world->m_rules; }
static inline u32 LinkCount(NavNode* n) { return n->m_linkCount; }
static inline u16 Flags(NavNode* n) { return n->m_flags; }
static inline NavNode* NodeOf(RaceKart* k, int id) { return k->m_world->m_nav->GetNavPoint(id); }

static inline bool IsPassThrough(NavNode* n) { return n->m_linkCount == 1 && (n->m_flags & 0x100); }

// FUNCTION: PMR 0x00404480 // PSP: AI_Race::Heartbeat_Navigate() // STANDIN: volatile bool reset local (every store kept)
void AI_Race::Heartbeat_Navigate()
{
    RaceKart* kart = (RaceKart*)m_player->m_thing;
    if (m_player->m_8c == -1) {
        m_player->GetControl()->SetValue(0, 1.0f);
        m_60 = -1;
        return;
    }
    if (m_68 > 0) {
        m_68 -= g_iDeltaTimeMS ;
        if (m_68 <= 0)
            m_a4 = 0;
    }
    if (CheckIfStuck())
        return;
    int prev = m_60;
    int id = m_player->m_8c;
    u16 steps = 1;
    NavNode* n = NavOf(kart).p->GetNavPoint(id);
    if (n && (n->m_linkCount == 1 && (n->m_flags & 0x100))) {
        while (n && IsPassThrough(n)) {
            id = n->m_links[0];
            n = NodeOf(kart, id);
        }
    }
    u16 i;
    volatile bool reset;
    for (i = 0; i < 8; i++)
        if (m_7c[i] == id) {
            reset = false;
            break;
        }
    if (i >= 8) {
        reset = false;
        if (m_7c[7] != -1) {
        for (u16 j = 0; j < 8; j++) {
            NavNode* h = GetNav(kart)->GetNavPoint(m_7c[j]);
            if (h && h->m_linkCount > 1) {
                reset = true;
                break;
            }
        }
        }
    }
    if (m_5c > 0 && reset && (m_9c != prev || m_58 > 0)) {
        m_60 = m_9c;
    } else {
        m_60 = m_player->m_8c;
        n = GetWorld(kart)->m_nav->GetNavPoint(m_60);
        if (n && (n->m_linkCount == 1 && (n->m_flags & 0x100))) {
            while (n && (n->m_linkCount == 1 && (n->m_flags & 0x100))) {
                m_60 = n->m_links[0];
                n = GetNav(kart)->GetNavPoint(n->m_links[0]);
            }
        } else if (m_player->m_b2 == 1) {
            steps = 2;
        }
        m_58 = 2500;
        if (reset) {
            m_9c = -1;
            int* h = m_7c;
            u16* c = m_6c;
            steps = 8;
            for (int k = 8; k != 0; k--) {
                *c = 0;
                *h = -1;
                c++;
                h++;
            }
            m_5c = 10000;
            reset = false;
        }
    }
    for (; steps > 0; steps--) {
        n = GetNav(kart)->GetNavPoint(m_60);
        if (!n) {
            m_60 = -1;
            break;
        }
        for (i = 0; i < 8; i++)
            if (History(i) == m_60)
                break;
        if (i >= 8) {
            u16* c = m_6c;
            int* h = m_7c;
            for (int k = 7; k != 0; k--) {
                h[0] = h[1];
                c[0] = c[1];
                h++;
                c++;
            }
            m_7c[7] = m_60;
            m_6c[7] = 0;
            i = 7;
            if (LinkCount(n) > 1) {
                int total = 0;
                bool sc = false;
                u16 j;
                for (j = 0; j < n->m_linkCount; j++) {
                    NavNode* l = NavOf(kart).p->GetNavPoint(n->m_links[j]);
                    if (m_8
                        && (((l->m_flags & 0x400) && (m_c0 > 0
                                 || GetRules(kart)->GetCodeVariable(0x7E6, DriverId(), 0, 2, 0)))
                            || ((l->m_flags & 0x1000) && (ShortcutActive()
                                 || GetRules(kart)->GetCodeVariable(0x7E6, DriverId(), 0, 4, 0)))
                            || ((l->m_flags & 0x800) && (m_c0 > 0
                                 || kart->m_world->m_rules->GetCodeVariable(0x7E6, m_player->m_playerNum, 0, 3, 0))))) {
                        sc = true;
                        m_c0 = 5000;
                        break;
                    }
                    if (!(Flags(l) & 0x400) && !(l->m_flags & 0x1000) && !(l->m_flags & 0x800))
                        total += l->m_weight;
                }
                if (!sc) {
                int r = RandomNumberGenerator_GetRandomInteger(0, total);
                for (j = 0; j < n->m_linkCount - 1; j++) {
                    NavNode* l = GetNav(kart)->GetNavPoint(n->m_links[j]);
                    if (!(l->m_flags & 0x400) && !(l->m_flags & 0x1000) && !(l->m_flags & 0x800)) {
                        if (r < l->m_weight)
                            break;
                        r -= l->m_weight;
                    }
                }
                }
                m_6c[7] = j;
            }
        }
        m_60 = n->m_links[m_6c[i]];
        n = GetNav(kart)->GetNavPoint(m_60);
        if (n && (n->m_linkCount == 1 && (n->m_flags & 0x100))) {
            while (n && (n->m_linkCount == 1 && (n->m_flags & 0x100))) {
                m_60 = n->m_links[0];
                n = GetNav(kart)->GetNavPoint(n->m_links[0]);
            }
        }
    }
    if (!reset)
        m_9c = m_60;
    SeekPoint();
}

extern "C" int RandomAdd_s32(int a, int b);
class S404CF0_Kart;
struct S404CF0_Hit { u32 m_0; S404CF0_Kart* m_obj; u32 m_8; };
class S404CF0_Space { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual u32 Query(Vector* s, u32 id, S404CF0_Hit* hits, u32 max); };
struct S404CF0_Def { u8 pad0[PMR_VIEW_SIZE(0x14, 0x24)]; u32 m_14; };   // ThingTypeData::m_domMask
class ThingManager_Process_2
{
public:
    S404CF0_Def* GetThingTypeData(u32 hash);
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    S404CF0_Space* m_b8;
};
class S404CF0_Kart
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process_2* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x5B8)];
    u32 m_5b8;
};
struct S404CF0_ItemDef { u8 pad0[0xB]; u8 m_b; };
struct S404CF0_Item { u8 pad0[PMR_VIEW_SIZE(0x150, 0x1A0)]; S404CF0_ItemDef* m_150; };   // Thing_Item::m_script
// FUNCTION: PMR 0x00404960 // PSP: AI_Race::HandleWeapon_GreenPacBomb(Thing_PMR_Kart*, char*)
bool AI_Race::HandleWeapon_GreenPacBomb(Thing_PMR_Kart* thing, char* wait)
{
    S404CF0_Kart* kart = (S404CF0_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(15000, 10000);
        m_d4 = 0;
    }
    *wait = 1;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
    {
        return true;
    }
    else
    {
        ThingManager_Process_2* g = kart->m_18;
        S404CF0_Def* def = g->GetThingTypeData(0x18721B16);
        Vector pos;
        pos = *(Vector*)kart->GetBody()->m[3];
        pos.y += 2.0f;
        u32 cnt;
        Vector d;
        if (kart->m_5b8 > 0 && m_player->m_ae > 1)
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 100.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, def->m_14, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && pos.DistanceSquared(*(Vector*)o->GetBody()->m[3]) < 10000.0f)
                {
                    Vector op;
                    op = *(Vector*)o->GetBody()->m[3];
                    op.y += 2.0f;
                    d.x = op.x - pos.x;
                    d.y = op.y - pos.y;
                    d.z = op.z - pos.z;
                    d.Normalize();
                    Vector* fw = (Vector*)kart->GetBody()->m[2];
                    float dot = DotProduct(*fw, d);
                    if (dot >= 0.0f)
                    {
                        float a = SafeAcos(dot) * 57.295776f;
                        while (a > 180.0f)
                            a -= 360.0f;
                        while (a < -180.0f)
                            a += 360.0f;
                        if (a <= 10.0f && a >= -10.0f)
                            found = true;
                    }
                }
            }
            if (found)
                return found;
        }
        *wait = 0;
        S404CF0_Item* it = (S404CF0_Item*)m_a0;
        if (it && it->m_150->m_b == 15)
        {
            return true;
        }
        else
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 80.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, def->m_14, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
                {
                    d.Sub(*(Vector*)o->GetBody()->m[3], *(Vector*)kart->GetBody()->m[3]);
                    if (DotProduct(d, *(Vector*)kart->GetBody()->m[2]) <= 0.0f)
                        found = true;
                }
            }
            return found;
        }
    }
}
// FUNCTION: PMR 0x00404CF0
bool AI_Race::HandleWeapon_Galaga(Thing_PMR_Kart* thing, char* wait)
{
    S404CF0_Kart* kart = (S404CF0_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(15000, 10000);
        m_d4 = 0;
    }
    *wait = 1;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
    {
        return true;
    }
    else
    {
        S404CF0_Def* def = kart->m_18->GetThingTypeData(0x18721B16);
        u32 id = def->m_14;
        Vector pos;
        pos = *(Vector*)kart->GetBody()->m[3];
        pos.y += 2.0f;
        u32 cnt;
        Vector d;
        if (kart->m_5b8 > 0 && m_player->m_ae > 1)
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 100.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && pos.DistanceSquared(*(Vector*)o->GetBody()->m[3]) < 10000.0f)
                {
                    Vector op;
                    op = *(Vector*)o->GetBody()->m[3];
                    op.y += 2.0f;
                    d.x = op.x - pos.x;
                    d.y = op.y - pos.y;
                    d.z = op.z - pos.z;
                    d.Normalize();
                    Vector* fw = (Vector*)kart->GetBody()->m[2];
                    float dot = DotProduct(*fw, d);
                    if (dot >= 0.0f)
                    {
                        float a = SafeAcos(dot) * 57.295776f;
                        while (a > 180.0f)
                            a -= 360.0f;
                        while (a < -180.0f)
                            a += 360.0f;
                        if (a <= 10.0f && a >= -10.0f)
                            found = true;
                    }
                }
            }
            if (found)
                return found;
        }
        *wait = 0;
        S404CF0_Item* it = (S404CF0_Item*)m_a0;
        if (it && it->m_150->m_b == 15)
        {
            return true;
        }
        else
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 80.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
                {
                    d.Sub(*(Vector*)o->GetBody()->m[3], *(Vector*)kart->GetBody()->m[3]);
                    if (DotProduct(d, *(Vector*)kart->GetBody()->m[2]) <= 0.0f)
                        found = true;
                }
            }
            return found;
        }
    }
}
// FUNCTION: PMR 0x00405070
bool AI_Race::HandleWeapon_BlackPacBomb(Thing_PMR_Kart* thing, char* wait)
{
    S404CF0_Kart* kart = (S404CF0_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(15000, 10000);
        m_d4 = 0;
    }
    *wait = 1;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
    {
        return true;
    }
    else
    {
        S404CF0_Def* def = kart->m_18->GetThingTypeData(0x18721B16);
        u32 id = def->m_14;
        Vector pos;
        pos = *(Vector*)kart->GetBody()->m[3];
        pos.y += 2.0f;
        u32 cnt;
        Vector d;
        if (kart->m_5b8 > 0 && m_player->m_ae > 1)
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 100.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && pos.DistanceSquared(*(Vector*)o->GetBody()->m[3]) < 10000.0f)
                {
                    Vector op;
                    op = *(Vector*)o->GetBody()->m[3];
                    op.y += 2.0f;
                    d.x = op.x - pos.x;
                    d.y = op.y - pos.y;
                    d.z = op.z - pos.z;
                    d.Normalize();
                    Vector* fw = (Vector*)kart->GetBody()->m[2];
                    float dot = DotProduct(*fw, d);
                    if (dot >= 0.0f)
                    {
                        float a = SafeAcos(dot) * 57.295776f;
                        while (a > 180.0f)
                            a -= 360.0f;
                        while (a < -180.0f)
                            a += 360.0f;
                        if (a <= 10.0f && a >= -10.0f)
                            found = true;
                    }
                }
            }
            if (found)
                return found;
        }
        *wait = 0;
        S404CF0_Item* it = (S404CF0_Item*)m_a0;
        if (it && it->m_150->m_b == 15)
        {
            return true;
        }
        else
        {
            Vector sphere;
            sphere = pos;
            sphere.w = 80.0f;
            S404CF0_Hit hits[8];
            cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
            for (u32 i = 0; i < cnt; i++)
            {
                if (found)
                    return found;
                S404CF0_Kart* o = hits[i].m_obj;
                if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
                {
                    d.Sub(*(Vector*)o->GetBody()->m[3], *(Vector*)kart->GetBody()->m[3]);
                    if (DotProduct(d, *(Vector*)kart->GetBody()->m[2]) <= 0.0f)
                        found = true;
                }
            }
            return found;
        }
    }
}

extern "C" int RandomAdd_s32(int a, int b);
class S4053F0_Kart;
struct S4053F0_Hit { u32 m_0; S4053F0_Kart* m_obj; u32 m_8; };
class S4053F0_Space { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual u32 Query(Vector* s, u32 id, S4053F0_Hit* hits, u32 max); };
struct S4053F0_Node { u8 pad0[0x20]; Vector m_20; u8 pad30[PMR_VIEW_SIZE(0x14, 0x28)]; float m_44; u8 pad48[2]; u8 m_4a; };
class NavPoints_Process_4 { public: S4053F0_Node* GetNavPoint(int id); };
struct S4053F0_Def { u8 pad0[PMR_VIEW_SIZE(0x14, 0x24)]; u32 m_14; };   // ThingTypeData::m_domMask
class ThingManager_Process_3
{
public:
    S4053F0_Def* GetThingTypeData(u32 hash);
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    S4053F0_Space* m_b8;
    u8 padbc[PMR_VIEW_SIZE(0x10, 0x20)];
    NavPoints_Process_4* m_cc;
};
class S4053F0_Kart
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetBody();
    PMR_V4(a0) PMR_V1(a10) PMR_V1(a11) PMR_THING_DTOR_SLOTS PMR_V1(a12) PMR_V1(a13) PMR_V4(a2) PMR_V4(a3) PMR_V16(b) PMR_V16(c)
    virtual int NodeId();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process_3* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x5B8)];
    u32 m_5b8;
};
struct S4053F0_ItemDef { u8 pad0[0xB]; u8 m_b; };
struct S4053F0_Item { u8 pad0[PMR_VIEW_SIZE(0x150, 0x1A0)]; S4053F0_ItemDef* m_150; };   // Thing_Item::m_script
// FUNCTION: PMR 0x004053F0
bool AI_Race::HandleWeapon_PacDoraBox(Thing_PMR_Kart* thing, char* wait)
{
    S4053F0_Kart* kart = (S4053F0_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(10000, 5000);
        m_d4 = 0;
    }
    *wait = 0;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
        return true;
    u32 id = kart->m_18->GetThingTypeData(0x18721B16)->m_14;
    Vector pos;
    pos = *(Vector*)kart->GetBody()->m[3];
    pos.y += 2.0f;
    S4053F0_Item* it = (S4053F0_Item*)m_a0;
    if (it && it->m_150->m_b == 15)
        return true;
    NavPoints_Process_4* g = kart->m_18->m_cc;
    S4053F0_Node* n = g->GetNavPoint(kart->NodeId());
    if (n && (n->m_4a & 0x20))
    {
        float r = n->m_44;
        if (r * r > n->m_20.DistanceSquared(*(Vector*)kart->GetBody()->m[3]))
            return true;
    }
    *wait = 1;
    if (kart->m_5b8 > 0)
    {
        Vector sphere;
        sphere = pos;
        sphere.w = 80.0f;
        S4053F0_Hit hits[8];
        u32 cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
        for (u32 i = 0; i < cnt; i++)
        {
            if (found)
                return found;
            S4053F0_Kart* o = hits[i].m_obj;
            if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
            {
                Vector op;
                op = *(Vector*)o->GetBody()->m[3];
                op.y += 2.0f;
                Vector d;
                d.x = op.x - pos.x;
                d.y = op.y - pos.y;
                d.z = op.z - pos.z;
                d.Normalize();
                Vector* fw = (Vector*)kart->GetBody()->m[2];
                float dot = DotProduct(*fw, d);
                if (dot >= 0.0f)
                {
                    float a = SafeAcos(dot) * 57.295776f;
                    while (a > 180.0f)
                        a -= 360.0f;
                    while (a < -180.0f)
                        a += 360.0f;
                    if (a <= 30.0f && a >= -30.0f)
                        found = true;
                }
            }
        }
    }
    return found;
}

// FUNCTION: PMR 0x004056C0
bool AI_Race::HandleWeapon_Snowball(Thing_PMR_Kart* thing, char* wait)
{
    S4053F0_Kart* kart = (S4053F0_Kart*)thing;
    bool found = false;
    if (m_d4)
    {
        m_cc = RandomAdd_s32(10000, 5000);
        m_d4 = 0;
    }
    *wait = 0;
    m_cc -= g_iDeltaTimeMS;
    if (m_cc <= 0)
        return true;
    u32 id = kart->m_18->GetThingTypeData(0x18721B16)->m_14;
    Vector pos;
    pos = *(Vector*)kart->GetBody()->m[3];
    pos.y += 2.0f;
    S4053F0_Item* it = (S4053F0_Item*)m_a0;
    if (it && it->m_150->m_b == 15)
        return true;
    NavPoints_Process_4* g = kart->m_18->m_cc;
    S4053F0_Node* n = g->GetNavPoint(kart->NodeId());
    if (n && (n->m_4a & 0x20))
    {
        float r = n->m_44;
        if (r * r > n->m_20.DistanceSquared(*(Vector*)kart->GetBody()->m[3]))
            return true;
    }
    *wait = 1;
    if (kart->m_5b8 > 0)
    {
        Vector sphere;
        sphere = pos;
        sphere.w = 80.0f;
        S4053F0_Hit hits[8];
        u32 cnt = kart->m_18->m_b8->Query(&sphere, id, hits, 8);
        for (u32 i = 0; i < cnt; i++)
        {
            if (found)
                return found;
            S4053F0_Kart* o = hits[i].m_obj;
            if (o && kart != o && ((Vector*)o->GetBody()->m[3])->DistanceSquared(pos) < 6400.0f)
            {
                Vector op;
                op = *(Vector*)o->GetBody()->m[3];
                op.y += 2.0f;
                Vector d;
                d.x = op.x - pos.x;
                d.y = op.y - pos.y;
                d.z = op.z - pos.z;
                d.Normalize();
                Vector* fw = (Vector*)kart->GetBody()->m[2];
                float dot = DotProduct(*fw, d);
                if (dot >= 0.0f)
                {
                    float a = SafeAcos(dot) * 57.295776f;
                    while (a > 180.0f)
                        a -= 360.0f;
                    while (a < -180.0f)
                        a += 360.0f;
                    if (a <= 30.0f && a >= -30.0f)
                        found = true;
                }
            }
        }
    }
    return found;
}

// FUNCTION: PMR 0x00405990 // PSP: AI_Race::Init(Player_AI*)
char AI_Race::Init(Player_AI* player)
{
    m_player = player;
    m_9c = -1;
    m_50 = 0;
    m_54 = 0;
    m_58 = 0;
    m_5c = 10000;
    m_60 = -1;
    m_a0 = 0;
    m_9 = 0;
    m_dc = -1.0f;
    m_d8 = 0.0f;
    m_bc = 0;
    m_2e4 = 0;
    for (u16 i = 0; i < 8; i++)
    {
        m_6c[i] = 0;
        m_7c[i] = -1;
    }
    m_c4 = 1;
    WorldHolder* holder = player->m_engine;
    m_4 = holder->m_world->World_GetWorldData()->m_c4->m_8;
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    return true;
}

struct S405A30_Game { u8 pad[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_100; };
struct S405A30_Weapon { u8 pad[PMR_VIEW_SIZE(0x18, 0x24)]; u8 m_type; };
class C405A30_Kart
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x18)];
    S405A30_Game* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x134)];
    u32 m_flags;
    u8 pad138[PMR_KPAD(0x138, 0x90C)];
    S405A30_Weapon* m_90c;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};

// FUNCTION: PMR 0x00405A30 // PSP: AI_Race::HandleWeapons()
void AI_Race::HandleWeapons()
{
    C405A30_Kart* k = (C405A30_Kart*)m_player->m_thing;
    if (m_bc > 0 || !k)
        return;
    if (k->m_18->m_100->GetCodeVariable(2000, m_player->m_playerNum, 0, 0, 0))
        return;
    if (k->TestFlag(19))
    {
        if (m_d0 && m_d0 == k->m_90c)
        {
            int type = m_d0->m_type;
            u8 r = true;
            char fire = r;
            switch (type)
            {
            case 0: r = HandleWeapon_GreenPacBomb((Thing_PMR_Kart*)k, &fire); break;
            case 1: r = HandleWeapon_RedPacBomb((Thing_PMR_Kart*)k, &fire); break;
            case 5: r = HandleWeapon_PacDoraBox((Thing_PMR_Kart*)k, &fire); break;
            case 3: r = HandleWeapon_PacTurbo((Thing_PMR_Kart*)k, &fire); break;
            case 4: r = HandleWeapon_Snowball((Thing_PMR_Kart*)k, &fire); break;
            case 7: r = HandleWeapon_Knight((Thing_PMR_Kart*)k, &fire); break;
            case 9: r = HandleWeapon_PacCop((Thing_PMR_Kart*)k, &fire); break;
            case 2: case 6: case 8: case 10: r = true; goto play;
            case 11: r = HandleWeapon_BlackPacBomb((Thing_PMR_Kart*)k, &fire); break;
            case 12: r = HandleWeapon_Galaga((Thing_PMR_Kart*)k, &fire); break;
            default: goto play;
            }
            if (r)
            {
                r = fire;
            play:
                m_player->GetControl()->SetValue(2, 1.0f);
                m_player->GetControl()->SetDown(2);
                if (r)
                    m_player->GetControl()->SetValue(3, 1.0f);
                else
                    m_player->GetControl()->SetValue(4, 1.0f);
                m_d4 = 1;
                m_bc = RandomAdd_s32(3000, 3000);
            }
        }
        else
        {
            m_d0 = k->m_90c;
            if (m_d0)
                m_d4 = 1;
        }
    }
    else
        m_d0 = 0;
}

struct PMR_VIEW_ALIGN16 S402380_Hit { u8 data[PMR_SIZEOF_CollisionInfo]; };
struct S405C20_RayHit;
class Collisions_Process
{
public:
    void RayHitsTerrain(Vector* from, Vector* to, float* t, S402380_Hit* hit);
    void RayHitsTerrain(Vector* from, Vector* to, float* t, S405C20_RayHit* hit);
    bool IsTargetInLineOfSight(Vector* from, Vector* to, int a, u32 mask);
};

struct S405C20_ItemDef { u8 pad0[0xB]; u8 m_b; };
class S405C20_Item
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    u8 pad4[PMR_VIEW_SIZE(0x30 - 4, 0x5C - 8)];
    union { u32 m_30; struct { u32 b0 : 1; u32 rest : 31; } m_bits; };
    u8 pad34[PMR_VIEW_SIZE(0x150 - 0x34, 0x1A0 - 0x60)];
    S405C20_ItemDef* m_150;
    u8 pad154[0x15C - 0x154];
    s16 m_15c;
    u8 pad15e[PMR_VIEW_SIZE(0x180 - 0x15E, 0x26)];
    u8 m_180;
    bool TestFlag(int bit) { return (m_30 >> bit) & 1; }
};
struct S405C20_Hit { u32 m_0; S405C20_Item* m_obj; u32 m_8; };
struct PMR_VIEW_ALIGN16 S405C20_RayHit { u8 data[PMR_SIZEOF_CollisionInfo]; };
class S405C20_Space { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V4(c) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual u32 Query(Vector* s, u32 id, S405C20_Hit* hits, u32 max); };
struct S405C20_Node { u8 pad0[PMR_VIEW_SIZE(0x48, 0x5C)]; u8 m_48; };   // NavPoint::m_kind
class NavPoints_Process_5 { public: S405C20_Node* GetNavPoint(int id); };
struct S405C20_Def { u8 pad0[PMR_VIEW_SIZE(0x14, 0x24)]; u32 m_14; };   // ThingTypeData::m_domMask
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C403560_Racer, m_98) == 0xD4 && __builtin_offsetof(C403560_Racer, m_ae) == 0xEA
              && __builtin_offsetof(S403910_Racer, m_4c) == 0x74 && __builtin_offsetof(S403910_Racer, m_98) == 0xD4 && __builtin_offsetof(S403910_Racer, m_ae) == 0xEA
              && __builtin_offsetof(S403910_Info, m_18) == 0x30 && __builtin_offsetof(C403560_Def, m_14) == 0x24 && __builtin_offsetof(S404CF0_Def, m_14) == 0x24
              && __builtin_offsetof(S4053F0_Def, m_14) == 0x24 && __builtin_offsetof(S405C20_Def, m_14) == 0x24
              && __builtin_offsetof(S404CF0_Item, m_150) == 0x1A0 && __builtin_offsetof(S4053F0_Item, m_150) == 0x1A0
              && __builtin_offsetof(S405C20_Item, m_30) == 0x5C && __builtin_offsetof(S405C20_Item, m_150) == 0x1A0 && __builtin_offsetof(S405C20_Item, m_15c) == 0x1B0
              && __builtin_offsetof(S405C20_Item, m_180) == 0x1D8 && __builtin_offsetof(S4053F0_Node, m_44) == 0x58 && __builtin_offsetof(S4053F0_Node, m_4a) == 0x5E
              && __builtin_offsetof(S405C20_Node, m_48) == 0x5C && __builtin_offsetof(S405A30_Weapon, m_type) == 0x24), "AI_Race views: the native layouts");
#endif
class ThingManager_Process_4
{
public:
    S405C20_Def* GetThingTypeData(u32 hash);
    u8 pad0[PMR_VIEW_SIZE(0xB8, 0xD8)];
    S405C20_Space* m_b8;
    u8 padbc[PMR_VIEW_SIZE(4, 0x8)];
    Collisions_Process* m_c0;
    u8 padc4[PMR_VIEW_SIZE(8, 0x10)];
    NavPoints_Process_5* m_cc;
};
class S405C20_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual Matrix* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    ThingManager_Process_4* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x134)];
    u32 m_134lo : 5;
    u32 m_134b5 : 1;
    u32 m_134b6 : 1;
    u32 m_134hi : 25;
    u8 pad138[PMR_KPAD(0x138, 0x5B8)];
    u32 m_5b8;
};
// FUNCTION: PMR 0x00405C20 // PSP: AI_Race::InputHeartbeat()
void AI_Race::InputHeartbeat()
{
    S405C20_Kart* kart = (S405C20_Kart*)m_player->m_thing;
    if (m_player->m_lapCount >= 0 && (m_b0 > 0 || m_b4 > 0))
    {
        if (m_b4 <= 0) m_b0 -= g_iDeltaTimeMS;
        else m_b4 -= g_iDeltaTimeMS;
    }
    if (m_bc > 0) m_bc -= g_iDeltaTimeMS;
    if (m_ac > 0) m_ac -= g_iDeltaTimeMS;
    if (m_a8 > 0) m_a8 -= g_iDeltaTimeMS;
    if (m_c0 > 0) m_c0 -= g_iDeltaTimeMS;
    if (m_58 > 0) m_58 -= g_iDeltaTimeMS;
    if (m_5c > 0) m_5c -= g_iDeltaTimeMS;
    m_player->GetControl()->Clear();
    if (kart == 0) m_c4 = 1;
    if (m_c4)
    {
        if (kart) Reset();
        if (m_c4) return;
    }
    if (m_a0 && ((*(u8*)&m_a0->m_30 & 1) || m_a0->TestFlag(1)))
        m_a0 = 0;
    if (m_a0 == 0 && m_ac <= 0 && m_2e8 == 0.0f)
    {
        u32 id = kart->m_18->GetThingTypeData(0x129B0D7B)->m_14;
        Vector pos;
        pos = *(Vector*)kart->GetBody()->m[3];
        pos.y += 2.0f;
        float best = 90000.0f;
        Vector s;
        s = pos;
        s.w = 300.0f;
        S405C20_Hit hits[64];
        u32 n = kart->m_18->m_b8->Query(&s, id, hits, 64);
        for (u32 i = 0; i < n; i++)
        {
            S405C20_Item* o = hits[i].m_obj;
            if (o && o->m_180 && o->m_15c <= 0 && o->m_150->m_b == 15)
            {
                Vector d;
                d.x = o->GetBody()->m[3][0] - pos.x;
                d.y = o->GetBody()->m[3][1] - pos.y;
                d.z = o->GetBody()->m[3][2] - pos.z;
                if (DotProduct(d, *(Vector*)kart->GetBody()->m[2]) > 0.0f)
                {
                    Vector op;
                    op = *(Vector*)o->GetBody()->m[3];
                    float dist = pos.DistanceSquared(op);
                    if (dist > 400.0f && dist < best)
                    {
                        op.y += 2.0f;
                        float t = 1.0f;
                        S405C20_RayHit hit;
                        kart->m_18->m_c0->RayHitsTerrain(&pos, &op, &t, &hit);
                        if (t == 1.0f)
                        {
                            best = dist;
                            m_a0 = o;
                        }
                    }
                }
            }
        }
    }
    Heartbeat_Navigate();
    HandleWeapons();
    if (m_player->m_b2)
    {
        int id = m_player->m_8c;
        S405C20_Node* nd = kart->m_18->m_cc->GetNavPoint(id);
        if ((nd->m_48 & 0x40) && kart->m_5b8 < 4)
        {
            if (m_a8 <= 0)
            {
                m_player->GetControl()->SetValue(5, 1.0f);
                m_player->GetControl()->SetDown(5);
                m_a8 = 2500;
            }
            if (kart->m_5b8 == 0)
            {
                kart->m_134b6 = 0;
                kart->m_134b5 = 1;
            }
        }
    }
}

// FUNCTION: PMR 0x00406040 sym=??_GAI_Race@@UAEPAXI@Z

#if !defined(_MSC_VER)
static float (*const s_safeAcosOutOfLine)(float) __attribute__((used)) = &SafeAcos;
#endif

PMR_KOFFSET(S402990_Kart, m_138, 0x138); PMR_KOFFSET(S402990_Kart, m_8fc, 0x8FC); PMR_KOFFSET(S402990_Kart, m_9f0, 0x9F0);
PMR_KOFFSET(S402D00_Kart, m_18, 0x18);
PMR_KOFFSET(C403560_Kart, m_18, 0x18);
PMR_KOFFSET(C4038B0_Kart, m_5b8, 0x5B8);
PMR_KOFFSET(S403910_Kart, m_138, 0x138);
PMR_KOFFSET(S403CE0_Kart, m_31, 0x31);
PMR_KOFFSET(S403F70_Kart, m_138, 0x138); PMR_KOFFSET(S403F70_Kart, m_250, 0x250); PMR_KOFFSET(S403F70_Kart, m_8ec, 0x8EC);
PMR_KOFFSET(Thing_PMR_Kart, m_5b8, 0x5B8);
PMR_KOFFSET(RaceKart, m_world, 0x18);
PMR_KOFFSET(S404CF0_Kart, m_5b8, 0x5B8);
PMR_KOFFSET(S4053F0_Kart, m_5b8, 0x5B8);
PMR_KOFFSET(C405A30_Kart, m_flags, 0x134); PMR_KOFFSET(C405A30_Kart, m_90c, 0x90C);
PMR_KOFFSET(S405C20_Kart, m_5b8, 0x5B8);

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(S402D00_Driver, m_90) == PMR_TRACK(0x90) && __builtin_offsetof(S402D00_Driver, m_3b8) == PMR_PLAYERAI_BRAIN + 0x10 + __builtin_offsetof(AI_Race, m_2e8)), "S402D00_Driver (Player_AI)");
#endif

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S402B10_Node, m_50) == 0x64 && __builtin_offsetof(S402D00_Node, m_40) == 0x50 && __builtin_offsetof(S402D00_Node, m_44) == 0x58
              && __builtin_offsetof(S403CE0_Node, m_3c) == 0x48 && __builtin_offsetof(S403CE0_Node, m_40) == 0x50 && __builtin_offsetof(S403CE0_Node, m_4a) == 0x5E && __builtin_offsetof(S403CE0_Node, m_4c) == 0x60
              && __builtin_offsetof(S404330_Node, m_speed) == 0x64 && __builtin_offsetof(S404330_Node, m_boost) == 0x68
              && __builtin_offsetof(NavNode, m_linkCount) == 0x48 && __builtin_offsetof(NavNode, m_links) == 0x50 && __builtin_offsetof(NavNode, m_flags) == 0x5C && __builtin_offsetof(NavNode, m_weight) == 0x60
              && __builtin_offsetof(RsNode, m_48) == 0x5C, "AI_Race's NavPoint views natively");
static_assert(__builtin_offsetof(Script_PMR_Racing_AI, m_4) == 8 && __builtin_offsetof(Script_PMR_Racing_AI, m_c) == 0x18 && __builtin_offsetof(Script_PMR_Racing_AI, m_10) == 0x20, "Script_PMR_Racing_AI natively");
#endif
