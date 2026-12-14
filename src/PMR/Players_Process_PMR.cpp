#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/TimeHandler.h"
#include "pmr/Players_Process.h"

extern "C" int RandomAdd_s32(int lo, int hi);

struct RkDesc { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_hash; };
struct RkStats { u8 pad0[0xA8]; u32 m_a8; };
struct RkModel
{
    u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)];
    RkDesc* m_10;
    u8 pad14[PMR_VIEW_SIZE(0x30 - 0x14, 0x34)];
    u32 m_30;
    u8 pad34[PMR_KART(0x138) - PMR_VIEW_SIZE(0x34, 0x60)];
    RkStats* m_138;
};
class AI_Race { public: u32 GetExpectedCompletionTimeMS(); };
class Player_PMR_TrackLogic
{
public:
#if defined(_MSC_VER)
    virtual void V00();
#else
    virtual ~Player_PMR_TrackLogic();
#endif
    virtual void V01(); virtual void V02(); virtual void V03();
    virtual __w64 int IsLocal();
    virtual bool IsHuman();
    void SetLapCount(int lap);
    int Id() { return m_4c; }
    void SetRaceRank(short rank, Player_PMR_TrackLogic** list, int n);
    void SetRaceComplete(u32 t);
    void SetRaceComplete();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x30)];
    Player_PMR_TrackLogic* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    RkModel* m_44;
    u32 m_48;
    int m_4c;
    u8 pad50[PMR_VIEW_SIZE(0x7C - 0x50, 0x30)];
    u8 m_7c;
    u8 pad7d[PMR_VIEW_SIZE(0x90 - 0x7D, 0x23)];
    float m_90;
    u8 pad94[4];
    float m_98;
    int m_9c;
    u8 m_a0;
    u8 pada1[0xAE - 0xA1];
    u16 m_ae;
    u8 m_b0;
    u8 m_b1;
    u8 padb2[PMR_VIEW_SIZE(0xD0 - 0xB2, PMR_PLAYERAI_BRAIN + 0x10 - 0xEE)];
    AI_Race m_d0;
};
class GameSettings_Process { public: void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e); u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e);
#if !defined(_MSC_VER)
    void SetCodeVariablePtr(u32 id, void* value);
#endif
}; class GameSettings_Process_Game : public GameSettings_Process
{
public:
    u8 pad0[PMR_GS_STATE(0x34B4)];
    u8 m_34b4;
    u8 m_34b5;
    u8 pad34b6[PMR_GS_3BE4 - PMR_GS_STATE(0x34B6)];
    int m_3be4;
    void ArenaComplete();
    bool IsPlayerComplete(int id);
};
struct RkTrack { u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)]; float m_len; };   // NavPoints_Process::m_44
struct RkWorld { u8 pad0[PMR_VIEW_SIZE(0xCC, 0x100)]; RkTrack* m_cc; };   // ThingManager_Process

struct RkCompE0 {}; struct RkCompE1 {}; struct RkCompE2 {};
struct RkCompB { u8 pad[PMR_VIEW_SIZE(0x74 - 3, 0xE8)]; };
struct RkCompB74 { GameSettings_Process_Game* m_0; };
class RkComp : public RkCompE0, public RkCompE1, public RkCompE2, public RkCompB, public RkCompB74 {};

class Players_Process_PMR : public Players_Process
{
public:
    Player_PMR_TrackLogic* GetPlayerByRaceRank(u32 rank);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
    void CompleteAllPlayers();
    virtual void Heartbeat(ProcessManager* mgr);

    Player_PMR_TrackLogic* m_ranks[8];
    RkComp* m_5c;
    u32 m_60;
};
#if !defined(_MSC_VER)
#include <stddef.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (offsetof(Players_Process_PMR, m_5c) == 0xA0 && sizeof(Players_Process_PMR) == 0xB0), "native Players_Process_PMR layout: update Game.cpp");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x00416CC0 // PSP: Players_Process_PMR::GetPlayerByRaceRank(unsigned int)
Player_PMR_TrackLogic* Players_Process_PMR::GetPlayerByRaceRank(u32 rank)
{
    Player_PMR_TrackLogic* r = 0;
    if (rank <= 8 && rank > 0)
        r = m_ranks[rank - 1];
    return r;
}

// FUNCTION: PMR 0x00416CE0 // PSP: Players_Process_PMR::SaveProcess()
bool Players_Process_PMR::SaveProcess()
{
    return Players_Process::SaveProcess();
}

// FUNCTION: PMR 0x00416CF0 // PSP: Players_Process_PMR::RestoreProcess()
bool Players_Process_PMR::RestoreProcess()
{
    return Players_Process::RestoreProcess();
}

// FUNCTION: PMR 0x00416D00 // PSP: Players_Process_PMR::CompleteAllPlayers()
void Players_Process_PMR::CompleteAllPlayers()
{
    RkCompE2* e = m_5c;
    RkCompB74* b = static_cast<RkComp*>(e);
    GameSettings_Process_Game* settings = b->m_0;
    if (!settings->m_34b4 || settings->m_34b5)
    {
        for (Player_PMR_TrackLogic* k = ((Player_PMR_TrackLogic*)m_players.m_head); k; k = k->m_next)
            k->SetRaceComplete();
    }
}

// FUNCTION: PMR 0x00416D50 // PSP: Players_Process_PMR::Heartbeat(ProcessManager*)
void Players_Process_PMR::Heartbeat(ProcessManager* mgr)
{
    Players_Process::Heartbeat(mgr);
    RkCompE2* e2 = m_5c;
    RkCompB74* b74 = static_cast<RkComp*>(e2);
    int waiting = 0;
    GameSettings_Process_Game* settings = b74->m_0;
    int active = 0;
    int counted = 0;
    Player_PMR_TrackLogic* k = ((Player_PMR_TrackLogic*)m_players.m_head);
    bool all = k != 0;
    for (; k; k = k->m_next)
    {
        if (!k->m_a0 && !k->m_7c)
            all = false;
        else
        {
            if (k->IsLocal())
                active++;
            counted++;
        }
        if (!k->m_7c)
            waiting++;
    }
    bool rank = false;
    switch (settings->m_3be4)
    {
    case 0: case 4: case 5: case 9: case 10: case 11:
    {
        int n = 0;
        int humans = 0;
        Player_PMR_TrackLogic* sorted[8];
        u32 times[8];
        int laps = settings->GetCodeVariable(0x7D6, 0, 0, 0, 0);
        for (k = ((Player_PMR_TrackLogic*)m_players.m_head); k; k = k->m_next)
        {
            if (!k->m_44 || k->m_44->m_10->m_hash != 0x18721B16)
                continue;
            if (n >= 8)
                break;
            int j = 0;
            if (settings->GetCodeVariable(2000, k->Id(), 0, 0, 0))
            {
                k->m_98 = 0;
                if (k->IsLocal())
                    k->m_48 |= 2;
                for (; j < n; j++)
                    if (sorted[j]->m_ae >= k->m_ae)
                        break;
            }
            else
            {
                if (k->m_7c)
                {
                    k->SetLapCount(-99);
                    k->m_90 = ((RkWorld*)m_thingManager)->m_cc->m_len;
                    k->m_98 = laps * ((RkWorld*)m_thingManager)->m_cc->m_len;
                }
                else if (k->m_9c < 0)
                    k->m_98 = laps * ((RkWorld*)m_thingManager)->m_cc->m_len;
                else
                    k->m_98 = (laps - k->m_9c - 1) * ((RkWorld*)m_thingManager)->m_cc->m_len + k->m_90;
                for (; j < n; j++)
                {
                    Player_PMR_TrackLogic* o = sorted[j];
                    if (o->m_9c < k->m_9c || (k->m_9c == o->m_9c && k->m_90 < o->m_90))
                        break;
                }
            }
            if (j < n)
                for (int m = n - 1; m >= j; m--)
                    sorted[m + 1] = sorted[m];
            sorted[j] = k;
            n++;
        }
        u8 net;
        if (settings->m_34b4)
            net = settings->m_34b5;
        else
            net = 1;
        int i;
        for (i = 0; i < n; i++)
        {
            k = sorted[i];
            RkModel* model = k->m_44;
            int lap = settings->GetCodeVariable(0x7D9, k->Id(), 0, 0, 0);
            u32 stat = model->m_138->m_a8;
            k->SetRaceRank(i + 1, sorted, n);
            u8 done = 0;
            m_ranks[i] = k;
            if (k->m_7c && lap != laps)
            {
                settings->SetCodeVariable(0x7DC, k->Id(), (u32)-1, 0, lap, 0);
                done = 1;
                k->SetRaceComplete();
            }
            else
            {
                int l = k->m_9c;
                if (lap < l && l < laps)
                {
                    settings->SetCodeVariable(0x7D9, k->Id(), l, 0, 0, 0);
                    lap = l;
                }
            }
            if (lap < laps)
            {
                if (net)
                {
                    done = k->m_9c >= laps;
                    if (done)
                        k->SetRaceComplete();
                }
                else
                    done = k->m_a0;
            }
            if (done)
            {
                if (k->IsHuman())
                    model->m_30 |= 0x208000;
                settings->SetCodeVariable(0x7D9, k->Id(), laps, 0, 0, 0);
                lap = laps;
            }
            settings->SetCodeVariable(0x7E0, k->Id(), k->m_b1 == 1, 0, 0, 0);
            bool fin = k->m_b0 || k->m_b1 == 1;
            settings->SetCodeVariable(0x7DB, k->Id(), fin == true, 0, 0, 0);
            settings->SetCodeVariable(0x7DA, k->Id(), k->m_ae, stat, 0, 0);
            if (!k->m_7c && !settings->GetCodeVariable(0x7D7, 0, 0, 0, 0))
            {
                int t = settings->GetCodeVariable(0x7DC, k->Id(), 0, lap, 0);
                if (t != -1)
                    t += g_iDeltaTimeMS ;
                settings->SetCodeVariable(0x7DC, k->Id(), t, 0, lap, 0);
            }
            if (k->IsLocal())
                humans++;
        }
        if (net && !settings->GetCodeVariable(0x7D5, 0, 0, 0, 0))
        {
            if ((humans == 1 && active == 1) || (humans > 1 && (active >= humans || counted >= n - 1)))
            {
                u32 best = 10000000;
                for (i = 0; i < n; i++)
                {
                    k = sorted[i];
                    if (settings->GetCodeVariable(2000, k->Id(), 0, 0, 0))
                    {
                        u32 t = settings->GetCodeVariable(0x7DD, k->Id(), 0, 0, 0);
                        if (t != (u32)-1 && t > best)
                            best = t + 1;
                    }
                }
                u32 slowest = 0;
                for (i = 0; i < n; i++)
                {
                    k = sorted[i];
                    u32 t = settings->GetCodeVariable(0x7DD, k->Id(), 0, 0, 0);
                    u32 v;
                    if (t != (u32)-1 && !settings->GetCodeVariable(2000, k->Id(), 0, 0, 0))
                    {
                        float total = laps * ((RkWorld*)m_thingManager)->m_cc->m_len;
                        float f = (total - k->m_98) / total;
                        if (f <= 0.001f)
                            f = 0.001f;
                        v = (int)((int)t / f);
                        if (v > best)
                            v = best;
                    }
                    else
                        v = t;
                    times[i] = v;
                    if (k->IsHuman() && v != (u32)-1 && v > slowest)
                        slowest = v;
                }
                if (slowest > 0)
                {
                    for (i = 0; i < n; i++)
                    {
                        k = sorted[i];
                        if (!k->IsHuman() && !settings->GetCodeVariable(2000, k->Id(), 0, 0, 0) && times[i] > slowest + 30000)
                        {
                            u32 now = k->m_d0.GetExpectedCompletionTimeMS();
                            if (now > slowest)
                                times[i] = now + RandomAdd_s32(0, 2500);
                            else
                                times[i] = slowest + RandomAdd_s32(0, 2500) + 30000;
                        }
                    }
                }
                for (i = 0; i < n; i++)
                {
                    k = sorted[i];
                    if (!settings->GetCodeVariable(2000, k->Id(), 0, 0, 0))
                    {
                        settings->SetCodeVariable(0x7D9, k->Id(), laps, 0, 0, 0);
                        k->SetLapCount(laps);
                        k->SetRaceComplete(times[i]);
                    }
                }
            }
            settings->SetCodeVariable(0x7D5, 0, 0, 0, 0, 0);
        }
        for (i = 0; i < n; i++)
        {
            if (!m_ranks[i] || !settings->IsPlayerComplete(m_ranks[i]->Id()))
                break;
        }
        if (i < n)
#if defined(_MSC_VER)
            settings->SetCodeVariable(10, 0, (u32)m_ranks[i], 0, 0, 0);
#else
            settings->SetCodeVariablePtr(10, m_ranks[i]);
#endif
        break;
    }
    case 2: case 6: case 8:
        if (!settings->GetCodeVariable(0x7D7, 0, 0, 0, 0))
        {
            u32 t = settings->GetCodeVariable(0x7EB, 0, 0, 0, 0);
            if (t > 0)
            {
                if (t > g_iDeltaTimeMS )
                    settings->SetCodeVariable(0x7EB, 0, t - g_iDeltaTimeMS , 0, 0, 0);
                else
                    settings->SetCodeVariable(0x7EB, 0, 0, 0, 0, 0);
            }
        }
        rank = true;
        break;
    case 1:
        if (waiting <= 1 && !settings->GetCodeVariable(0x7D7, 0, 0, 0, 0) && !settings->GetCodeVariable(0x7D5, 0, 0, 0, 0))
            CompleteAllPlayers();
        rank = true;
        break;
    case 3: case 7:
        rank = true;
        break;
    }
    if (all && !settings->GetCodeVariable(0x7D5, 0, 0, 0, 0))
    {
        if (rank)
            settings->ArenaComplete();
        settings->SetCodeVariable(0x7D5, 0, 1, 0, 0, 0);
    }
}
