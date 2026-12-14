#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Matrix.h"
#include "pmr/Singleton.h"
#include "pmr/Player.h"
#include <math.h>

namespace sbi { namespace net { class Message; } }

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)

struct GameSettings_PlayerRecord { u8 pad0[0x52]; u8 m_slot; u8 pad53[0xA8 - 0x53]; };
class GameSettings_Process
{
public:
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    u8 pad0[PMR_GS_STATE(0x2E80)];
    GameSettings_PlayerRecord m_players[9];
    u8 pad3468[0x34B5 - 0x3468];
    u8 m_34b5;
    u8 pad34b6[PMR_GS_3BE4 - PMR_GS_STATE(0x34B6)];
    int m_gameMode;
};

struct EngineProcesses_Pad6C { void* pad[0x6C / 4]; };
struct EngineProcesses_Rules { GameSettings_Process* m_rules; };
struct EngineProcesses : public EngineProcesses_Pad6C, public EngineProcesses_Rules {};

inline GameSettings_Process* Player_PMR_TrackLogic::GetRules() const
{
    EngineProcesses_Rules* c = m_engine;
    return c->m_rules;
}

struct NetPlayerEvent_Handle { NetPlayerEvent_Handle() { m_0 = 0; m_4 = 0; } int m_0; int m_4; };
struct NetPlayerEvent_Frags { u8 a, b; NetPlayerEvent_Frags() {} NetPlayerEvent_Frags(u8 x, u8 y) { a = x; b = y; } };
struct NetPlayerEvent_Inventory
{
    u16 v[4];
    NetPlayerEvent_Inventory() {}
    NetPlayerEvent_Inventory(u16 a, u16 b, u16 c, u16 d) { v[0] = a; v[1] = b; v[2] = c; v[3] = d; }
};
struct NetPlayerEvent_Info
{
    NetPlayerEvent_Frags m_0;
    NetPlayerEvent_Inventory m_2;
    u8 padA[2];
    NetPlayerEvent_Info() {}
    NetPlayerEvent_Info(const NetPlayerEvent_Frags& b, const NetPlayerEvent_Inventory& q) : m_0(b), m_2(q) {}
};
struct NetPlayerEvent_Payload
{
    u32 m_value;
    u32 m_slot;
    NetPlayerEvent_Info m_info;
    NetPlayerEvent_Payload() {}
    NetPlayerEvent_Payload(const NetPlayerEvent_Inventory& q, const NetPlayerEvent_Frags& b, u32 s, u32 v)
        : m_value(v), m_slot(s), m_info(b, q) {}
};
namespace NetPlayerEvent {
struct Event
{
    u8 m_type;
    int m_id;
    NetPlayerEvent_Payload m_p;
    u8 pad1c[0x50 - 0x1C];
    void Set(u8 type, int id, const NetPlayerEvent_Payload& p) { m_id = id; m_type = type; m_p = p; }
    void Send(sbi::net::Message* target, NetPlayerEvent_Handle h) PMR_NATIVE_SYMBOL("_ZN14NetPlayerEvent5Event4SendEP14C415520_Socket12S415520_Addr");
};
}
// The received message as OnNetEvent reads it.
struct NetPlayerEvent_Data
{
    u8 m_type;
    u8 pad1[7];
    int m_value;
    u8 m_slot;
    u8 padd[3];
    u8 m_kills;
    u8 m_deaths;
    u16 m_inventory[4];
};

class TrackLogic_NetSink { public: virtual void V0(); PMR_VDTOR_2ND virtual void Connect(NetSignalConnection* c, sbi::net::NetObjectUpdateSlot* slot); };
class TrackLogic_NetObject
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) PMR_V4(w) PMR_V4(x) PMR_V1(y0) PMR_V1(y1)
    virtual TrackLogic_NetSink* GetUpdateSignal();
};
struct TrackLogic_NetState { u8 pad0[4]; u8 m_deaths; u8 m_kills; u16 m_inv0; u16 m_inv1; u16 m_inv2; u16 m_inv3; };
class TrackLogic_NetPeer
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual TrackLogic_NetState* GetIn();
    virtual TrackLogic_NetState* GetOut();
};
struct TrackLogic_Net
{
    u8 pad0[0xC];
    TrackLogic_NetPeer* m_peer;
    TrackLogic_NetState* In() { TrackLogic_NetPeer* p = m_peer; return p ? p->GetIn() : 0; }
    TrackLogic_NetState* Out() { TrackLogic_NetPeer* p = m_peer; return p ? p->GetOut() : 0; }
};
class TrackLogic_NetSource { public: virtual void V0(); PMR_VDTOR_2ND virtual sbi::net::Message* GetNetMessage(); };
struct TrackLogic_Instance { int m_key; u8 pad4[PMR_VIEW_SIZE(0xC, 0x14)]; TrackLogic_NetSource* m_source; };   // NetInstance

class __declspec(align(16)) S415E50_Vec
{
public:
    void SetDiff(const S415E50_Vec* a, const S415E50_Vec* b);
    float x, y, z, w;
};
struct S415E50_Body { S415E50_Vec m_0; u8 pad10[0x20]; S415E50_Vec m_30; };
float Dot415E50(const S415E50_Vec* a, const S415E50_Body* b);
struct S415E50_World { u8 pad0[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process* m_100; };
class S415E50_Kart
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual S415E50_Body* GetBody();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    S415E50_World* m_18;
    GameSettings_Process* Rules() { return m_18->m_100; }
    u32 RulesGet(u32 c, u32 a, u32 b, u32 d, u32 e) { return Rules()->GetCodeVariable(c, a, b, d, e); }
};

struct PlPos { float x, y, z; };
struct PlNode
{
    u8 pad0[0x20];
    PlPos m_pos;
    u8 pad2c[PMR_VIEW_SIZE(0x40 - 0x2C, 0x24)];
    int* m_next;
    u8 pad44[4];
    u8 m_flags;
    u8 pad49[3];
    u8 pad4c[PMR_VIEW_SIZE(0x70 - 0x4C, 0x2C)];
    float m_dist;
    u8 pad74[4];
    u16 m_sector;
    bool IsShortcut() { return (m_flags >> 3) & 1; }
};
#if defined(_MSC_VER)
typedef u32 PlF32; typedef int PlPtr;
#define PL_1E10 0x501502F9   // 1.0e10f
#else
typedef float PlF32; typedef const void* PlPtr;
#define PL_1E10 1.0e10f
#endif
class NavPoints_Process
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)];
    float m_length;
    u8 pad48[PMR_VIEW_SIZE(0x148 - 0x48, 0x100)];
    u16 m_firstSector;
    PlNode* GetNavPoint(int id);
    int FindIndexOfNearestNavPoint(const Vector* pos, int node, int a, PlF32 hash, PlPtr b);
    bool DetermineTrackPosition(const Vector* pos, int* node, float* t, u8* wrongWay);
};
struct PlWorld { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; NavPoints_Process* m_path; u8 padd0[PMR_VIEW_SIZE(0x100 - 0xD0, 0x60)]; GameSettings_Process* m_rules; };
struct PlType { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
class PlKart
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetMatrix();
    u8 pad4[PMR_KPAD(0x4, 0x10)];
    PlType* m_10;
    u8 pad14[PMR_KPAD(0x14, 0x18)];
    PlWorld* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x974)];
    u8 m_974;
    NavPoints_Process* Path() { return m_18->m_path; }
    GameSettings_Process* Rules() { return m_18->m_rules; }
    u32 RulesGet(u32 c, u32 a, u32 b, u32 d, u32 e) { return Rules()->GetCodeVariable(c, a, b, d, e); }
};

namespace sbi { class DistributedInterval { public: bool DoInterval(u32 a, u32 b); }; }
extern u32 g_netPlayerIntervalId;

// FUNCTION: PMR 0x00415D60 // PSP: Player_PMR_TrackLogic::Release_Internal()
void Player_PMR_TrackLogic::Release_Internal()
{
}

// FUNCTION: PMR 0x00415D70 // PSP: Player_PMR_TrackLogic::Init_TrackLogic()
void Player_PMR_TrackLogic::Init_TrackLogic()
{
    m_sectorStartPos = 0;
    m_navPoint = -1;
    m_lapCount = -1;
    m_movingForward = 1;
    m_trackPos = 0;
    m_98 = 0;
    m_prevTrackPos = 0;
    m_raceRank = 0;
    m_wrongWay = 0;
    m_overtake = 0;
    m_raceComplete = 0;
    m_sector = 0xFFFF;
    m_maxSector = 0xFFFF;
    m_sectorSkipped = 0;
    m_updated = 0;
    m_instanceDestroyed = 0;
}

// FUNCTION: PMR 0x00415DE0 // PSP: Player_PMR_TrackLogic::SetLapCount(int)
void Player_PMR_TrackLogic::SetLapCount(int v)
{
    TrackLogic_Instance* o = (TrackLogic_Instance*)m_netInstance;
    NetPlayerEvent::Event m;
    if (o)
    {
        int id = o->m_key;
        m.m_type = 1;
        m.m_id = id;
        m.m_p.m_value = v;
        NetPlayerEvent_Handle h;
        TrackLogic_NetSource* src = o->m_source;
        m.Send(src ? src->GetNetMessage() : 0, h);
    }
    m_lapCount = v;
}

// FUNCTION: PMR 0x00415E50 // PSP: Player_PMR_TrackLogic::SetRaceRank(unsigned short, Player_PMR_TrackLogic**, int)
void Player_PMR_TrackLogic::SetRaceRank(u16 pos, Player_PMR_TrackLogic** list, int n)
{
    S415E50_Kart* kart = (S415E50_Kart*)m_thing;
    if (!kart)
        return;
    switch (kart->Rules()->m_gameMode)
    {
    case 1: case 2: case 3: case 6: case 7: case 8:
        m_raceRank = pos;
        return;
    case 0: case 4: case 5: case 9: case 10: case 11:
        if (m_raceRank != 0 && (m_lapCount >= 0 || kart->RulesGet(0x7DD, m_playerNum, 0, 0, 0) > 5000)
            && fabs(m_trackPos - m_prevTrackPos) < 250.0f)
        {
            for (int i = 0; i < n; i++)
            {
                Player_PMR_TrackLogic* o = list[i];
                if (o == this || !(fabs(list[i]->m_trackPos - list[i]->m_prevTrackPos) < 250.0f)
                    || !(fabs(m_trackPos - o->m_trackPos) < 50.0f))
                    continue;
                if (o->m_trackPos >= m_trackPos)
                {
                    if (o->m_prevTrackPos <= m_prevTrackPos)
                    {
                        S415E50_Kart* k = (S415E50_Kart*)list[i]->m_thing;
                        if (!k)
                            break;
                        S415E50_Vec d;
                        d.SetDiff(&k->GetBody()->m_30, &kart->GetBody()->m_30);
                        if (Dot415E50(&d, kart->GetBody()) < 0.0f)
                        {
                            m_overtake = 1;
                            break;
                        }
                        m_overtake = 2;
                        break;
                    }
                }
                else
                {
                    if (o->m_prevTrackPos > m_prevTrackPos)
                    {
                        S415E50_Kart* k = (S415E50_Kart*)list[i]->m_thing;
                        if (!k)
                            break;
                        S415E50_Vec d;
                        d.SetDiff(&k->GetBody()->m_30, &kart->GetBody()->m_30);
                        if (Dot415E50(&d, kart->GetBody()) < 0.0f)
                        {
                            m_overtake = 3;
                            break;
                        }
                        m_overtake = 4;
                        break;
                    }
                }
            }
        }
        m_raceRank = pos;
        break;
    }
}

// FUNCTION: PMR 0x004160D0 // PSP: Player_PMR_TrackLogic::ResetPlayerNavPointPositionInfo()
void Player_PMR_TrackLogic::ResetPlayerNavPointPositionInfo()
{
    m_navPoint = -1;
    m_movingForward = 1;
    m_wrongWay = 0;
}

// FUNCTION: PMR 0x004160F0 // PSP: Player_PMR_TrackLogic::OnNetDataChange()
void Player_PMR_TrackLogic::OnNetDataChange()
{
    if (m_netInstance) {
        TrackLogic_NetObject* obj = (TrackLogic_NetObject*)m_netInstance->m_remote;
        if (obj)
            obj->GetUpdateSignal()->Connect(&m_connection, this);
    }
}

// FUNCTION: PMR 0x00416120 // PSP: Player_PMR_TrackLogic::OnUpdate(int, int)
void Player_PMR_TrackLogic::OnUpdate(int a, int b)
{
    m_updated = 1;
}

// FUNCTION: PMR 0x00416130 // PSP: Player_PMR_TrackLogic::GetDeaths() const
u32 Player_PMR_TrackLogic::GetDeaths() const
{
    int id = m_playerNum;
    EngineProcesses_Rules* b = m_engine;
    return b->m_rules->GetCodeVariable(0x7EF, id, 0, 0, 0);
}

// FUNCTION: PMR 0x00416170 // PSP: Player_PMR_TrackLogic::SetDeaths(unsigned int)
void Player_PMR_TrackLogic::SetDeaths(u32 a)
{
    int id = m_playerNum;
    EngineProcesses_Rules* b = m_engine;
    b->m_rules->SetCodeVariable(0x7EF, id, a, 0, 0, 0);
}

// FUNCTION: PMR 0x004161A0 // PSP: Player_PMR_TrackLogic::GetKills() const
u32 Player_PMR_TrackLogic::GetKills() const
{
    int id = m_playerNum;
    EngineProcesses_Rules* b = m_engine;
    return b->m_rules->GetCodeVariable(0x7EE, id, 0, 0, 0);
}

// FUNCTION: PMR 0x004161E0 // PSP: Player_PMR_TrackLogic::SetKills(unsigned int)
void Player_PMR_TrackLogic::SetKills(u32 a)
{
    int id = m_playerNum;
    EngineProcesses_Rules* b = m_engine;
    b->m_rules->SetCodeVariable(0x7EE, id, a, 0, 0, 0);
}

// FUNCTION: PMR 0x00416210 // PSP: Player_PMR_TrackLogic::GetFrags() const
Player_PMR_TrackLogic::Frags Player_PMR_TrackLogic::GetFrags() const
{
    int id = m_playerNum;
    return Frags(GetRules()->GetCodeVariable(0x7EE, id, 0, 0, 0), GetRules()->GetCodeVariable(0x7EF, id, 0, 0, 0));
}

// FUNCTION: PMR 0x00416270 // PSP: Player_PMR_TrackLogic::SetFrags(const Player_PMR_TrackLogic::Frags&)
void Player_PMR_TrackLogic::SetFrags(const Frags& p)
{
    int id = m_playerNum;
    EngineProcesses_Rules* b = m_engine;
    b->m_rules->SetCodeVariable(0x7EE, id, p.m_kills, 0, 0, 0);
    id = m_playerNum;
    b = m_engine;
    b->m_rules->SetCodeVariable(0x7EF, id, p.m_deaths, 0, 0, 0);
}

// FUNCTION: PMR 0x004162D0 // PSP: Player_PMR_TrackLogic::GetInventory() const
Player_PMR_TrackLogic::Inventory Player_PMR_TrackLogic::GetInventory() const
{
    int id = m_playerNum;
    return Inventory(GetRules()->GetCodeVariable(0x7E6, id, 0, 0, 0), GetRules()->GetCodeVariable(0x7E6, id, 0, 2, 0),
                     GetRules()->GetCodeVariable(0x7E6, id, 0, 3, 0), GetRules()->GetCodeVariable(0x7E6, id, 0, 4, 0));
}

// FUNCTION: PMR 0x00416390 // PSP: Player_PMR_TrackLogic::SetInventory(const Player_PMR_TrackLogic::Inventory&)
void Player_PMR_TrackLogic::SetInventory(const Inventory& v)
{
    int id = m_playerNum;
    GameSettings_Process* r = GetRules();
    r->SetCodeVariable(0x7E6, id, v.m_count[0], 0, 0, 0);
    id = m_playerNum;
    r = GetRules();
    r->SetCodeVariable(0x7E6, id, v.m_count[1], 0, 2, 0);
    id = m_playerNum;
    r = GetRules();
    r->SetCodeVariable(0x7E6, id, v.m_count[2], 0, 3, 0);
    id = m_playerNum;
    r = GetRules();
    r->SetCodeVariable(0x7E6, id, v.m_count[3], 0, 4, 0);
}

// FUNCTION: PMR 0x00416440 // PSP: Player_PMR_TrackLogic::OnNetInstanceDestroy(NetInstance*)
void Player_PMR_TrackLogic::OnNetInstanceDestroy(NetInstance* instance)
{
    EngineProcesses_Rules* b = m_engine;
    GameSettings_Process* t = b->m_rules;
    if (t->m_gameMode == 3)
        t->SetCodeVariable(0x7F1, m_playerNum, 0, 0, 0, 0);
    m_instanceDestroyed = 1;
}

extern "C" void Log_45B1F0(const char* fmt, ...);
// FUNCTION: PMR 0x00416480 // PSP: Player_PMR_TrackLogic::OnNetEvent(int, const void*)
void Player_PMR_TrackLogic::OnNetEvent(int event, const void* data)
{
    const NetPlayerEvent_Data* e = (const NetPlayerEvent_Data*)data;
    switch (e->m_type)
    {
    default:
        Log_45B1F0("PMR Player: unknown net event type %i\n", e->m_type);
        break;
    case 2:
    {
        Frags frags;
        Inventory inventory;
        frags.m_kills = e->m_kills;
        frags.m_deaths = e->m_deaths;
        inventory.m_count[0] = e->m_inventory[0];
        inventory.m_count[1] = e->m_inventory[1];
        inventory.m_count[2] = e->m_inventory[2];
        inventory.m_count[3] = e->m_inventory[3];
        GameSettings_Process* r = GetRules();
        r->SetCodeVariable(0x7DD, m_playerNum, e->m_value, m_raceRank, 0, 0);
        r->m_players[m_playerNum].m_slot = e->m_slot;
        SetFrags(frags);
        SetInventory(inventory);
        m_raceComplete = 1;
        break;
    }
    case 1:
        m_lapCount = e->m_value;
        break;
    }
}

// FUNCTION: PMR 0x00416570 // PSP: Player_PMR_TrackLogic::Heartbeat_TrackLogic()
void Player_PMR_TrackLogic::Heartbeat_TrackLogic()
{
    if (!m_remote)
    {
        TrackLogic_NetState* st;
        if (m_netInstance && (st = ((TrackLogic_Net*)m_netInstance)->Out()) != 0 && !m_raceComplete)
        {
            {
                Inventory sc = GetInventory();
                st->m_inv0 = sc.m_count[0];
                st->m_inv1 = sc.m_count[1];
                st->m_inv2 = sc.m_count[2];
                st->m_inv3 = sc.m_count[3];
            }
            {
                Frags p = GetFrags();
                st->m_kills = p.m_kills;
                st->m_deaths = p.m_deaths;
            }
        }
    }
    else
    {
        TrackLogic_NetState* st = m_netInstance ? ((TrackLogic_Net*)m_netInstance)->In() : 0;
        if (m_updated && st && !m_raceComplete)
        {
            Inventory inventory;
            inventory.m_count[0] = st->m_inv0;
            inventory.m_count[1] = st->m_inv1;
            inventory.m_count[2] = st->m_inv2;
            inventory.m_count[3] = st->m_inv3;
            Frags p(st->m_kills, st->m_deaths);
            SetInventory(inventory);
            SetFrags(p);
            m_updated = 0;
        }
    }
    if (!Singleton<sbi::DistributedInterval>::pSingleton->DoInterval(g_netPlayerIntervalId, m_intervalPhase))
        return;
    PlKart* k = (PlKart*)m_thing;
    if (!k)
        return;
    switch (k->Rules()->m_gameMode)
    {
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    {
        int n = k->Path()->FindIndexOfNearestNavPoint((Vector*)k->GetMatrix()->m[3], m_navPoint, 1, PL_1E10, 0);
        if (n >= 0)
            m_navPoint = n;
        break;
    }
    case 0:
    case 4:
    case 5:
    case 9:
    case 10:
    case 11:
    {
        float prev = m_trackPos;
        int node = m_navPoint;
        u8 wrong = m_wrongWay;
        if (wrong)
        {
            PlNode* nd = k->Path()->GetNavPoint(node);
            if (nd)
            {
                u16 cur = m_sector;
                if (cur != 0xFFFF)
                {
                    u16 s = nd->m_sector;
                    if (m_sectorSkipped == 1)
                    {
                        if (s == 0 || s == cur ||
                            (k->RulesGet(0x7D2, m_playerNum, 0, 0, 0) && (k->m_10->m_hash != 0x18721B16 || !k->m_974)))
                        {
                            m_sectorSkipped = 0;
                            m_maxSector = m_sector = nd->m_sector;
                        }
                    }
                    else if (s != cur)
                    {
                        if (cur == 0 || cur == k->Path()->m_firstSector)
                        {
                            m_sector = s;
                            m_maxSector = s;
                            m_sectorStartPos = m_trackPos;
                        }
                        else if (s <= (u16)(m_maxSector + 1))
                        {
                            m_sector = s;
                            if (s > m_maxSector)
                                m_maxSector = s;
                            m_sectorStartPos = m_trackPos;
                            m_sectorSkipped = 0;
                        }
                        else
                        {
                            m_sectorSkipped = 1;
                        }
                    }
                }
                else
                {
                    u16 v = nd->m_sector;
                    m_sectorStartPos = m_trackPos;
                    m_sector = v;
                    m_maxSector = v;
                }
            }
        }
        float t;
        if (!k->Path()->DetermineTrackPosition((Vector*)k->GetMatrix()->m[3], &m_navPoint, &t, &m_wrongWay))
            return;
        if (!m_sectorSkipped)
        {
            m_prevTrackPos = m_trackPos;
            m_trackPos = t;
        }
        else
        {
            m_prevTrackPos = m_sectorStartPos;
            m_trackPos = m_sectorStartPos;
        }
        if (node == -1)
            return;
        m_movingForward = 1;
        if (t > prev)
        {
            PlNode* a = k->Path()->GetNavPoint(m_navPoint);
            PlNode* b = k->Path()->GetNavPoint(*a->m_next);
            Vector d;
            d.x = b->m_pos.x - a->m_pos.x;
            d.y = b->m_pos.y - a->m_pos.y;
            d.z = b->m_pos.z - a->m_pos.z;
            m_movingForward = DotProduct(d, (Vector&)k->GetMatrix()->m[2]) > 0.0f;
        }
        PlNode* from = k->Path()->GetNavPoint(node);
        bool fromCut = from->IsShortcut();
        PlNode* to = k->Path()->GetNavPoint(m_navPoint);
        bool toCut = to->IsShortcut();
        if (from == to)
        {
            if (!toCut)
                return;
            if (m_wrongWay == 1)
            {
                if (wrong)
                    return;
                if (!m_remote && !m_sectorSkipped)
                    SetLapCount(m_lapCount + 1);
                m_movingForward = 1;
                return;
            }
            if (wrong != 1)
                return;
        }
        else
        {
            if ((from->m_dist > 0.0f && from->m_dist < 1000.0f) || (fromCut && !wrong))
            {
                if (to->m_dist > k->Path()->m_length - 1000.0f || (toCut && m_wrongWay))
                {
                    if (!m_remote && !m_sectorSkipped)
                        SetLapCount(m_lapCount + 1);
                    m_movingForward = 1;
                }
                return;
            }
            if (!(from->m_dist > k->Path()->m_length - 1000.0f || (fromCut && wrong == 1)))
                return;
            if (!((to->m_dist > 0.0f && to->m_dist < 1000.0f) || (toCut && !m_wrongWay)))
                return;
        }
        if (!m_remote && !m_sectorSkipped)
            SetLapCount(m_lapCount - 1);
        m_movingForward = 0;
        break;
    }
    }
}

inline void Player_PMR_TrackLogic::GetFragBytes(u8& a, u8& b) const { Frags p = GetFrags(); a = p.m_kills; b = p.m_deaths; }
inline void Player_PMR_TrackLogic::GetInventoryWords(u16& a, u16& b, u16& c, u16& d) const
{
    Inventory s = GetInventory();
    a = s.m_count[0]; b = s.m_count[1]; c = s.m_count[2]; d = s.m_count[3];
}
inline void Player_PMR_TrackLogic::PostCodeVariable(int code, int a, u32 b, u16 c) { GetRules()->SetCodeVariable(code, a, b, c, 0, 0); }

// FUNCTION: PMR 0x00416B20 // PSP: Player_PMR_TrackLogic::SetRaceComplete(unsigned int)
void Player_PMR_TrackLogic::SetRaceComplete(u32 v)
{
    if (m_raceComplete)
        return;
    NetPlayerEvent::Event m;
    SetRaceComplete_Internal();
    GameSettings_Process* rules = GetRules();
    u8 pa, pb;
    GetFragBytes(pa, pb);
    u16 s0, s1, s2, s3;
    GetInventoryWords(s0, s1, s2, s3);
    TrackLogic_Instance* o = (TrackLogic_Instance*)m_netInstance;
    if (o && rules->m_34b5)
    {
        m.Set(2, o->m_key, NetPlayerEvent_Payload(NetPlayerEvent_Inventory(s0, s1, s2, s3), NetPlayerEvent_Frags(pa, pb),
                                                  rules->m_players[m_playerNum].m_slot, v));
        NetPlayerEvent_Handle h;
        TrackLogic_NetSource* src = o->m_source;
        m.Send(src ? src->GetNetMessage() : 0, h);
    }
    PostCodeVariable(0x7DD, m_playerNum, v, m_raceRank);
    m_raceComplete = 1;
}

// FUNCTION: PMR 0x00416C80 // PSP: Player_PMR_TrackLogic::SetRaceComplete()
void Player_PMR_TrackLogic::SetRaceComplete()
{
    if (!m_raceComplete) {
        int id = m_playerNum;
        EngineProcesses_Rules* b = m_engine;
        GameSettings_Process* t = b->m_rules;
        SetRaceComplete(t->GetCodeVariable(0x7DD, id, 0, 0, 0));
    }
}
