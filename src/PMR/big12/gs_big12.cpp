#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Log.h"
#include "pmr/math_util.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/NetworkProcessView.h"
#include <stdio.h>
#include <math.h>

struct LbState
{
    u8 m_0;
    u8 m_83;
    u8 m_84;
    char m_name2[0x80];
    u8 m_flags;
};
struct LbEntry { u8 m_0; u8 m_1; char m_name[0x80]; LbState m_state; };
class LbSel
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    u8 m_c;
    LbEntry m_entries[4];
    u8 m_425;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    u8 m_438;
    __declspec(noinline) void Refresh();
    void Recount() { Refresh(); m_425 = 0; }
};
void LbSel::Refresh()
{
    m_434 = 0;
    m_430 = 0;
    m_42c = 0;
    m_428 = 0;
    for (int i = 0; i < 4; i++)
    {
        if (m_entries[i].m_0 && (m_entries[i].m_state.m_flags & 1))
        {
            m_428++;
            if (m_entries[i].m_state.m_flags & 2)
                m_42c++;
            if (m_entries[i].m_state.m_flags & 4)
                m_430++;
            if (m_entries[i].m_state.m_flags & 0x10)
                m_434++;
        }
    }
}

struct LbGame
{
    u16 m_0;
    u8 m_2, m_3, m_4, m_5;
    u16 m_6;
    u8 m_8;
    u8 pad9;
    s16 m_a;
    s16 m_c;
    u8 m_e;
    u8 padf;
    int m_10;
    int m_14;
    int m_18;
    u16 m_1c;
    bool Equals(const LbGame& o) const;
};
struct LbPending { u8 m_dirty; u8 pad1[3]; LbGame m_game; void Take(const LbGame& g) { m_dirty = 1; m_game = g; } };
struct LbArgs { u8 m_0; u8 m_1[0x1F]; };
struct LbDesc { u32 m_data[8]; };
#if defined(_MSC_VER)
class LbSession { public: virtual void V0(); virtual LbDesc* GetDesc(LbDesc* out); u8 m_4[0xB0 - 4]; };
#else
class LbSession
{
public:
    virtual ~LbSession();
    virtual LbDesc GetEndPoint() const;
    LbDesc* GetDesc(LbDesc* out) { *out = GetEndPoint(); return out; }
    u8 m_4[0xB0 - 4];
};
#endif
class LbView
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void SetCount(int n);
    virtual void SetMode(int m);
};
struct LbList
{
    u8 pad0[PMR_MATCHMAKER_ACTIVE];
    LbView* m_view;
    u8 pad14[PMR_MATCHMAKER_SESSIONS - PMR_MATCHMAKER_ACTIVE - sizeof(LbView*)];
    LbSession m_entries[20];
    int m_count;
};
class LbClock { public: virtual void V0(); PMR_VDTOR_2ND virtual u32 Now(); };
struct LbNet { u8 pad[0xC]; void* m_c; };
class LbMgr
{
public:
    bool Open();
    void Shutdown();
    u8 pad0[PMR_NETPROC_CONNECTION];
    LbClock* m_3c;
    __w64 int m_40;
    LbList m_list;
    u8 pad[PMR_NETPROC_SHUTDOWN - PMR_NETPROC_MATCHMAKER - sizeof(LbList)];
    int m_e4c;
    u8 pade50[PMR_NETPROC_GAME_MESSAGEPAIRS - PMR_NETPROC_SHUTDOWN - sizeof(int)];
    LbNet* m_1b04;
    LbList* GetList() { return m_list.m_view ? &m_list : 0; }
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(LbMgr, m_list) == PMR_NETPROC_MATCHMAKER && __builtin_offsetof(LbMgr, m_e4c) == PMR_NETPROC_SHUTDOWN
              && __builtin_offsetof(LbMgr, m_1b04) == PMR_NETPROC_GAME_MESSAGEPAIRS && sizeof(LbList) == PMR_SIZEOF_MatchMaker
              && sizeof(LbSession) == PMR_SIZEOF_GameSession && __builtin_offsetof(LbList, m_entries) == PMR_MATCHMAKER_SESSIONS
              && __builtin_offsetof(LbList, m_count) == PMR_MATCHMAKER_COUNT, "gs_big12.cpp: Network_Process view (pmr/NetworkProcessView.h)");
#endif
struct LbOpts { u8 pad[0x2C]; u32 m_2c; };
#if defined(_MSC_VER) && !defined(__clang__)
class GameSettings_Process
{
public:
    void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e);
    u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e);
    void SetProgressionScriptID(int a, int b);
    u8 pad0[0x20E8];
    LbOpts* m_20e8;
    u8 pad20ec[0x34B5 - 0x20EC];
    u8 m_34b5, m_34b6, m_34b7, m_34b8, m_34b9, m_34ba, m_34bb, m_34bc;
};
#else
#include "pmr/GameSettings_Process.h"
#include "pmr/NetStateManager.h"
#endif
struct LbPlayers { LbPlayers() { count = 0; mask = 0; } int count; u32 mask; };
namespace NetGameEvent { class __declspec(align(8)) Event
{
public:
    Event(u8 tag) { m_tag = tag; }
    void Send(void* to, LbPlayers p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players");
    u8 m_tag;
    u8 pad1[0x8F];
    union { LbState m_state; LbGame m_game; };

}; }
class LbCtl { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5(); virtual void Next(); };
class LbIface
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05();
    virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21();
    virtual LbCtl* Get22();
    virtual void V23();
    virtual int Get24();
};
class LbBase14
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05();
    virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual bool Ready();
    u8 pad4[0xC];
};
class LbBase28 { public: virtual void V0(); u8 pad4[0x10]; };
class LbSt14 : public LbBase14, public LbIface {};
class LbSt28 : public LbBase28, public LbIface {};
class LbPoller { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void Poll(); };

#if defined(_MSC_VER) && !defined(__clang__)
class NetStateManager
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05();
    virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void Start();
    virtual void V17();
    virtual void Leave();

    u8 pad4[0x14 - 4];
    LbSt14 m_14;
    LbSt28 m_28;
    u8 pad40[0x54 - 0x40];
    LbSt28 m_54;
    u8 pad6c[0x88 - 0x6C];
    int m_88;
    LbMgr* m_8c;
    u8 pad90[0xA8 - 0x90];
    GameSettings_Process* m_a8;
    u8 padac[0xB0 - 0xAC];
    int m_b0;
    LbIface* m_b4;
    u8 padb8[0xC8 - 0xB8];
    LbPoller* m_c8;
    volatile int m_cc;
    u8 padd0;
    u8 m_d1;
    u8 padd2[2];
    LbSel m_d4;

    int m_510;
    u8 m_514;
    u8 m_515;
    u8 m_516;
    u8 pad517;
    LbPending m_518;
    u8 m_53c;
    u8 pad53d[3];
    int m_540;
    u8 pad544[4];
    u8 m_548;
    u8 m_549;
    u8 pad54a[2];
    u32 m_54c;
    u8 m_550;

    LbSt14* St2() { return &m_14; }
    LbSt28* St3() { return &m_28; }
    LbSt28* St5() { return &m_54; }
    void Next();
    void UpdatePlayer(LbEntry* e);
    LbGame GetSessionView();
    void Finish();
    void ProcessCommand(int cmd, LbArgs a);
    void Heartbeat();
};
u32 strlcpy(char* dst, const char* src, u32 siz);

// FUNCTION: PMR 0x00434EE0 // PSP: NetStateManager::Heartbeat() // STANDIN: volatile int m_cc plus re-test in case 1
void NetStateManager::Heartbeat()
{
    if (m_88 == 1)
    {
        switch (m_cc)
        {
        case 3:
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: starting engine" << sbi::endl;
            m_8c->Open();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: finishing platform init" << sbi::endl;
            Next();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: finished platform init" << sbi::endl;
            break;
        case 2:
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector error: finishing platform init" << sbi::endl;
            Next();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector error: finished platform init" << sbi::endl;
            break;
        case 1:
            if (m_cc == 1)
                m_c8->Poll();
            break;
        }
    }
    u8 fin = m_548;
    bool start = false;
    u8 back = m_550;
    bool leave = false;
    bool join = false;
    bool drop = false;
    LbList* list = m_8c->GetList();
    if (m_d1)
    {
        if (m_a8->m_34b5 != m_d4.m_0)
            m_a8->SetCodeVariable(0x84E, 0, m_d4.m_0 != 0, 0, 0, 0);
        if (m_d4.m_425)
        {
            int i;
            for (i = 1; i <= 8; i++)
                m_a8->SetCodeVariable(0x854, i, 0, 0, 0, 0);
            int top = -1;
            for (i = 0; i < 4; i++)
            {
                LbEntry* e = &m_d4.m_entries[i];
                if (e->m_0 && (e->m_state.m_flags & 1))
                {
                    m_a8->SetCodeVariable(0x854, e->m_state.m_83 + 1, 1, 0, 0, 0);
                    if ((int)e->m_state.m_83 > top)
                        top = e->m_state.m_83;
                }
            }
            if (m_515)
                m_a8->SetCodeVariable(0xDA, 0, top + 1, 0, 0, 0);
            u8 cur = m_a8->m_34bc;
            u8 full;
            if (m_d4.m_428 <= 0 || m_d4.m_42c < m_d4.m_428)
                full = 0;
            else
                full = 1;
            if (cur != full)
                m_a8->SetCodeVariable(0x858, 0, full != 0, 0, 0, 0);
        }
        if (m_d4.m_0)
        {
            if (m_d4.m_425)
            {
                for (u32 i = 0; i < 4; i++)
                {
                    LbEntry* e = &m_d4.m_entries[i];
                    if (e->m_0 && e->m_1)
                    {
                        if (m_8c->m_1b04->m_c)
                        {
                            NetGameEvent::Event msg(1);
                            msg.m_state = e->m_state;
                            msg.Send(m_8c->m_1b04->m_c, LbPlayers());
                        }
                        if (i == m_d4.m_8)
                            m_a8->SetCodeVariable(0x853, 0, e->m_state.m_83 + 1, 0, 0, 0);
                        UpdatePlayer(e);
                        e->m_state.m_flags &= ~8;
                        e->m_1 = 0;
                    }
                }
                m_d4.Recount();
            }
            if (list)
                list->m_view->SetCount(m_d4.m_428);
            if (m_b0 == 4)
            {
                if (m_d4.m_430 >= m_d4.m_428)
                    start = true;
            }
            else if (m_b0 == 5 && m_d4.m_434 >= m_d4.m_428)
                back = true;
        }
        else if (m_d4.m_425)
        {
            for (u32 i = 0; i < 4; i++)
            {
                LbEntry* e = &m_d4.m_entries[i];
                if (e->m_0 && e->m_1)
                {
                    if (i == m_d4.m_8)
                    {
                        m_a8->SetCodeVariable(0x853, 0, e->m_state.m_83 + 1, 0, 0, 0);
                        if (e->m_state.m_flags & 1)
                            join = true;
                        else
                            drop = true;
                    }
                    if (e->m_state.m_flags & 8)
                        strlcpy(m_d4.m_entries[i].m_name, e->m_state.m_name2, 0x80);
                    e->m_state.m_flags &= ~8;
                    UpdatePlayer(e);
                    e->m_1 = 0;
                }
            }
            m_d4.Recount();
        }
        if (m_d4.m_c)
            leave = true;
    }
    if (m_516)
    {
        u8 v = m_a8->m_34ba;
        if (v > 0)
            v--;
        LbOpts* o = m_a8->m_20e8;
        if (o->m_2c != v)
            o->m_2c = v;
        if (m_d4.m_0)
        {
            if (m_b0 != 5)
            {
                LbGame info = GetSessionView();
                if (!info.Equals(m_518.m_game))
                {
                    m_518.Take(info);
                    if (list)
                        list->m_view->SetMode(m_518.m_game.m_4);
                }
            }
            if (m_515 && m_518.m_dirty)
            {
                if (m_8c->m_1b04->m_c)
                {
                    NetGameEvent::Event msg(2);
                    msg.m_game = m_518.m_game;
                    msg.Send(m_8c->m_1b04->m_c, LbPlayers());
                }
                m_518.m_dirty = 0;
            }
        }
        else if (m_515 && m_518.m_dirty)
        {
            LbGame* g = &m_518.m_game;
            m_514 = g->m_2 != 0;
            m_a8->SetCodeVariable(0x851, 0, g->m_3, 0, 0, 0);
            m_a8->SetCodeVariable(0xCD, 0, g->m_4, 0, 0, 0);
            m_a8->SetCodeVariable(0x7FA, 0, g->m_6, 0, 0, 0);
            m_a8->SetCodeVariable(0x7FC, 0, g->m_8, 0, 0, 0);
            m_a8->SetProgressionScriptID(g->m_a, g->m_c);
            m_a8->SetCodeVariable(0x7E9, 0, g->m_5, 0, 0, 0);
            m_a8->SetCodeVariable(0x7EC, 0, g->m_e, 0, 0, 0);
            m_a8->SetCodeVariable(0x7ED, 0, g->m_10, 0, 0, 0);
            m_a8->SetCodeVariable(0x7EA, 0, g->m_14, 0, 0, 0);
            m_a8->SetCodeVariable(0x7F0, 0, g->m_18, 0, 0, 0);
            m_a8->SetCodeVariable(0x836, 0, g->m_1c, 0, 0, 0);
            m_518.m_dirty = 0;
        }
    }
    if (leave)
    {
        if (m_b4->Get22())
        {
            m_b4->Get22()->Next();
            m_8c->m_e4c = 3;
            m_d4.m_c = 0;
        }
        if (m_b0 == 0)
            m_d4.m_c = 0;
    }
    if (join && m_b4->Get24())
    {
        m_540 = m_510;
        m_53c = 1;
        m_b0 = 3;
        m_b4 = St3();
    }
    if (m_53c && (!m_516 || !m_514 || m_540 != m_518.m_game.m_0 || drop))
    {
        if (m_8c->m_40)
            m_8c->Shutdown();
        m_53c = 0;
        m_b0 = 2;
        m_b4 = St2();
    }
    if (fin)
    {
        if (m_d1 && m_b0 == 3 && !m_d4.m_0)
            Finish();
        m_548 = 0;
    }
    if (start)
        Start();
    if (m_549 && m_d1 && m_b0 == 4 && m_8c->m_3c->Now() > m_54c)
    {
        m_b0 = 5;
        m_b4 = St5();
        m_549 = 0;
    }
    if (back)
    {
        if (m_d1 && m_b0 == 5)
        {
            if (m_d4.m_0)
                Leave();
            else
            {
                m_b0 = 3;
                m_b4 = St3();
            }
        }
        m_550 = 0;
    }
    u32 st = m_a8->m_34b7;
    switch (m_b0)
    {
    case 0: st = 0; break;
    case 1: st = 1; break;
    case 2: st = 2; break;
    case 3: st = 3; break;
    case 4: st = 4; break;
    case 5: st = 5; break;
    }
    if (st != m_a8->m_34b7)
        m_a8->SetCodeVariable(0x84D, 0, st, 0, 0, 0);
    if (m_b0 == 2)
    {
        u8 r = m_a8->m_34b6;
        if (m_14.Ready() != (r != 0))
            m_a8->SetCodeVariable(0x852, 0, m_14.Ready() != 0, 0, 0, 0);
    }
    int mode = m_a8->m_34b8;
    if (mode)
    {
        LbArgs a = { 0 };
        if (mode == 5)
        {
            LbList* l = m_8c->GetList();
            int idx = m_a8->GetCodeVariable(0x850, 0, 0, 0, 0);
            if (idx >= 0 && idx < l->m_count)
            {
                LbDesc d;
                *(LbDesc*)&a = *l->m_entries[idx].GetDesc(&d);
            }
        }
        ProcessCommand(mode, a);
        m_a8->SetCodeVariable(0x84C, 0, 0, 0, 0, 0);
    }
}
#else
struct LbTail
{
    int m_510; u8 m_514, m_515, m_516, pad517;
    LbPending m_518;
    u8 m_53c; u8 pad53d[3];
    int m_540;
};
u32 strlcpy(char* dst, const char* src, u32 siz);
void NetStateManager::Heartbeat()
{
    GameSettings_Process* gs = reinterpret_cast<GameSettings_Process*>(m_settings);
    LbMgr* net = reinterpret_cast<LbMgr*>(m_network);
    LbSel& sel = *reinterpret_cast<LbSel*>(&m_group);
    LbTail& tail = *reinterpret_cast<LbTail*>(&m_510);
    NetGroupedState* grouped = this;
    NetGameSessionState* session = this;
    NetGameState* game = this;
    if (m_88 == 1)
    {
        switch (*(volatile int*)&m_adhoc.m_state)
        {
        case 3:
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: starting engine" << sbi::endl;
            net->Open();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: finishing platform init" << sbi::endl;
            Next();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector success: finished platform init" << sbi::endl;
            break;
        case 2:
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector error: finishing platform init" << sbi::endl;
            Next();
            sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Adhoc connector error: finished platform init" << sbi::endl;
            break;
        case 1:
            static_cast<LbPoller*>(m_adhoc.m_platform)->Poll();
            break;
        }
    }
    u8 fin = m_548;
    bool start = false;
    u8 back = m_550;
    bool leave = false;
    bool join = false;
    bool drop = false;
    LbList* list = net->GetList();
    if (m_d1)
    {
        if ((u8)gs->GetCodeVariable(0x84E, 0, 0, 0, 0) != sel.m_0)
            gs->SetCodeVariable(0x84E, 0, sel.m_0 != 0, 0, 0, 0);
        if (sel.m_425)
        {
            int i;
            for (i = 1; i <= 8; i++)
                gs->SetCodeVariable(0x854, i, 0, 0, 0, 0);
            int top = -1;
            for (i = 0; i < 4; i++)
            {
                LbEntry* e = &sel.m_entries[i];
                if (e->m_0 && (e->m_state.m_flags & 1))
                {
                    gs->SetCodeVariable(0x854, e->m_state.m_83 + 1, 1, 0, 0, 0);
                    if ((int)e->m_state.m_83 > top)
                        top = e->m_state.m_83;
                }
            }
            if (tail.m_515)
                gs->SetCodeVariable(0xDA, 0, top + 1, 0, 0, 0);
            u8 cur = (u8)gs->GetCodeVariable(0x858, 0, 0, 0, 0);
            u8 full = !(sel.m_428 <= 0 || sel.m_42c < sel.m_428);
            if (cur != full)
                gs->SetCodeVariable(0x858, 0, full != 0, 0, 0, 0);
        }
        if (sel.m_0)
        {
            if (sel.m_425)
            {
                for (u32 i = 0; i < 4; i++)
                {
                    LbEntry* e = &sel.m_entries[i];
                    if (e->m_0 && e->m_1)
                    {
                        if (net->m_1b04->m_c)
                        {
                            NetGameEvent::Event msg(1);
                            msg.m_state = e->m_state;
                            msg.Send(net->m_1b04->m_c, LbPlayers());
                        }
                        if (i == (u32)sel.m_8)
                            gs->SetCodeVariable(0x853, 0, e->m_state.m_83 + 1, 0, 0, 0);
                        UpdatePlayer(e);
                        e->m_state.m_flags &= ~8;
                        e->m_1 = 0;
                    }
                }
                sel.Recount();
            }
            if (list)
                list->m_view->SetCount(sel.m_428);
            if (m_stateID == 4)
            {
                if (sel.m_430 >= sel.m_428)
                    start = true;
            }
            else if (m_stateID == 5 && sel.m_434 >= sel.m_428)
                back = true;
        }
        else if (sel.m_425)
        {
            for (u32 i = 0; i < 4; i++)
            {
                LbEntry* e = &sel.m_entries[i];
                if (e->m_0 && e->m_1)
                {
                    if (i == (u32)sel.m_8)
                    {
                        gs->SetCodeVariable(0x853, 0, e->m_state.m_83 + 1, 0, 0, 0);
                        if (e->m_state.m_flags & 1)
                            join = true;
                        else
                            drop = true;
                    }
                    if (e->m_state.m_flags & 8)
                        strlcpy(sel.m_entries[i].m_name, e->m_state.m_name2, 0x80);
                    e->m_state.m_flags &= ~8;
                    UpdatePlayer(e);
                    e->m_1 = 0;
                }
            }
            sel.Recount();
        }
        if (sel.m_c)
            leave = true;
    }
    if (m_516)
    {
        u8 v = (u8)gs->GetCodeVariable(0x851, 0, 0, 0, 0);
        if (v > 0)
            v--;
        LbOpts* o = reinterpret_cast<LbOpts*>(gs->m_pProfileData);
        if (o->m_2c != v)
            o->m_2c = v;
        if (sel.m_0)
        {
            if (m_stateID != 5)
            {
                LbGame info = GetSessionView();
                if (!info.Equals(tail.m_518.m_game))
                {
                    tail.m_518.Take(info);
                    if (list)
                        list->m_view->SetMode(tail.m_518.m_game.m_4);
                }
            }
            if (tail.m_515 && tail.m_518.m_dirty)
            {
                if (net->m_1b04->m_c)
                {
                    NetGameEvent::Event msg(2);
                    msg.m_game = tail.m_518.m_game;
                    msg.Send(net->m_1b04->m_c, LbPlayers());
                }
                tail.m_518.m_dirty = 0;
            }
        }
        else if (tail.m_515 && tail.m_518.m_dirty)
        {
            LbGame* g = &tail.m_518.m_game;
            m_514 = g->m_2 != 0;
            gs->SetCodeVariable(0x851, 0, g->m_3, 0, 0, 0);
            gs->SetCodeVariable(0xCD, 0, g->m_4, 0, 0, 0);
            gs->SetCodeVariable(0x7FA, 0, g->m_6, 0, 0, 0);
            gs->SetCodeVariable(0x7FC, 0, g->m_8, 0, 0, 0);
            gs->SetProgressionScriptID(g->m_a, g->m_c);
            gs->SetCodeVariable(0x7E9, 0, g->m_5, 0, 0, 0);
            gs->SetCodeVariable(0x7EC, 0, g->m_e, 0, 0, 0);
            gs->SetCodeVariable(0x7ED, 0, g->m_10, 0, 0, 0);
            gs->SetCodeVariable(0x7EA, 0, g->m_14, 0, 0, 0);
            gs->SetCodeVariable(0x7F0, 0, g->m_18, 0, 0, 0);
            gs->SetCodeVariable(0x836, 0, g->m_1c, 0, 0, 0);
            tail.m_518.m_dirty = 0;
        }
    }
    if (leave)
    {
        if (m_state->GetLeaveGroupFunc())
        {
            m_state->GetLeaveGroupFunc()->OpLeaveGroup();
            net->m_e4c = 3;
            sel.m_c = 0;
        }
        if (m_stateID == 0)
            sel.m_c = 0;
    }
    if (join && m_state->GetJoinSessionFunc())
    {
        tail.m_540 = m_510;
        m_53c = 1;
        m_stateID = 3;
        m_state = static_cast<NetState*>(session);
    }
    if (m_53c && (!m_516 || !m_514 || tail.m_540 != tail.m_518.m_game.m_0 || drop))
    {
        if (net->m_40)
            net->Shutdown();
        m_53c = 0;
        m_stateID = 2;
        m_state = static_cast<NetState*>(grouped);
    }
    if (fin)
    {
        if (m_d1 && m_stateID == 3 && !sel.m_0)
            Finish();
        m_548 = 0;
    }
    if (start)
        OpStartGame();
    if (m_549 && m_d1 && m_stateID == 4 && net->m_3c->Now() > (u32)m_54c)
    {
        m_stateID = 5;
        m_state = static_cast<NetState*>(game);
        m_549 = 0;
    }
    if (back)
    {
        if (m_d1 && m_stateID == 5)
        {
            if (sel.m_0)
                OpLeaveGame();
            else
            {
                m_stateID = 3;
                m_state = static_cast<NetState*>(session);
            }
        }
        m_550 = 0;
    }
    u32 cur = (u8)gs->GetCodeVariable(0x84D, 0, 0, 0, 0);
    u32 st = cur;
    if (m_stateID >= 0 && m_stateID <= 5)
        st = m_stateID;
    if (st != cur)
        gs->SetCodeVariable(0x84D, 0, st, 0, 0, 0);
    if (m_stateID == 2)
    {
        u8 r = (u8)gs->GetCodeVariable(0x852, 0, 0, 0, 0);
        if (grouped->IsSessionJoinable() != (r != 0))
            gs->SetCodeVariable(0x852, 0, grouped->IsSessionJoinable() != 0, 0, 0, 0);
    }
    int mode = (u8)gs->GetCodeVariable(0x84C, 0, 0, 0, 0);
    if (mode)
    {
        LbArgs a = { 0 };
        if (mode == 5)
        {
            LbList* l = net->GetList();
            int idx = gs->GetCodeVariable(0x850, 0, 0, 0, 0);
            if (idx >= 0 && idx < l->m_count)
            {
                LbDesc d;
                *(LbDesc*)&a = *l->m_entries[idx].GetDesc(&d);
            }
        }
        ProcessCommand(mode, a);
        gs->SetCodeVariable(0x84C, 0, 0, 0, 0, 0);
    }
}
#endif

int AudioLib_SetAllVoicesState(int kind, int cmd);

class CVec4
{
public:
    float x, y, z, w;
    CVec4& operator=(const CVec4& o);
};
class __declspec(align(16)) CVec4A : public CVec4 {};

// Character definition (GetElement result).
struct SuChar
{
    u8 pad0[0x20];
    CVec4 m_20;
    CVec4 m_30;
    int m_40;
    u8 pad44[0x78 - 0x44];
    u8 m_78;
    u8 m_79;
};
struct SuOptions { u8 pad0[PMR_WORLDHEADER_PACING]; int* m_c4; };
class World_Process
{
public:
    SuOptions* World_GetWorldData();
    u32 GetTotalTilesOfType(u32 key, u32 unused);
    SuChar* GetTileOfType(u32 key, u32 index, u32 unused);
};
class FileStreaming_Process { public: void GetDataPackIDs(int a, int b, u32* buf, int n, int c); };
struct SuNetInfo { u8 pad0[PMR_NETPROC_NAME]; char m_name[1]; };

class SuKartIf { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual u32 Get0C(); };
struct SuKartHolder { u8 pad0[4]; SuKartIf m_if; };
class SuPad { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void Bind(int k); };
class SuLink
{
public:
    u8 m_busy;
    u8 pad1[3];
    SuKartHolder* m_4;
    SuKartIf* Peer() { return m_4 ? &m_4->m_if : 0; }
};
class GameSettings_Process_Game
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x34BA, 0x352E)];
    u8 m_34ba;
    u8 pad34bb[PMR_GS_3BE4 - PMR_VIEW_SIZE(0x34BB, 0x352F)];
    int m_3be4;
    u8 pad3be8[PMR_GS_65B8 - PMR_GS_3BE4 - 4];
    int m_humanKarts[0x11];
    int m_aiKarts[8];
    SuLink m_661c;
    u8 pad6624[PMR_GS_GHOST - PMR_GS_GHOSTSTATE - PMR_VIEW_SIZE(8, 0x10)];
    SuPad m_8bcc;
    SuKartIf* Kart() { return m_661c.Peer(); }
    struct SuSession* GetGameData();
    void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e);
    u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(GameSettings_Process_Game, m_34ba) == 0x352E
              && __builtin_offsetof(GameSettings_Process_Game, m_3be4) == PMR_GS_3BE4
              && __builtin_offsetof(GameSettings_Process_Game, m_humanKarts) == PMR_GS_65B8
              && __builtin_offsetof(GameSettings_Process_Game, m_661c) == PMR_GS_GHOSTSTATE
              && __builtin_offsetof(SuLink, m_4) == 8 && __builtin_offsetof(SuKartHolder, m_if) == 8
              && __builtin_offsetof(GameSettings_Process_Game, m_8bcc) == PMR_GS_GHOST),
              "gs_big12.cpp: GameSettings_Process_Game view (GhostState m_dirty / m_current, GhostKartData's second vptr)");
#endif
struct SuSession { u8 pad0[0xC]; int m_c; };

class Player_Human
{
public:
#if defined(_MSC_VER)
    virtual void V00();
#else
    virtual ~Player_Human();
#endif
    virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual bool IsHuman();
    void SetLocalPlayer(int a);
    void AttachThing(u32 a);
    u8 pad4[PMR_VIEW_SIZE(0x4C - 4, 0x6C)];
    int m_4c;
    u8 pad50[PMR_VIEW_SIZE(0xC0 - 0x50, 0x88)];
    struct AI_Brain { void SetAIDifficultyScript(__w64 int a, int b, u8 c, u8 d); } m_c0;
};
class Player_Manager
{
public:
    Player_Human* CreateHumanPlayer(int id, const char* name, u8 flag);
    Player_Human* CreateAIPlayer(int id, const char* name, u8 flag);
};
// Kart (steer part types, declared here for the race setup part too).
class Matrix_Base;
extern const float g_4F84EC;
struct KsVecU { float x, y, z, w; };
class Quaternion;
struct KsHit;
struct KsQuatU { float x, y, z, w; KsQuatU& operator=(const Quaternion& o); };
class Vector; class Matrix_Base;
struct KsHitU { u8 pad[0xA0]; Vector* m_a0; Matrix_Base* m_a4; Vector* m_a8; u8 padac[PMR_KPAD(0x1FC, 0x240)]; KsHitU& operator=(const KsHit& o); };
class __declspec(align(16)) Vector
{
public:
    Vector() {}
    Vector(float x_, float y_, float z_, float w_);
    float x, y, z, w;
    Vector& operator=(const Vector& o);
    Vector& operator=(const KsVecU& o);
    void Normalize();
    void SetCross(const Vector* a, const Vector* b);
    void TransformOrientation(const Matrix_Base* m);
    float Length();
    float LenSq();
};
class __declspec(align(16)) Quaternion
{
public:
    float x, y, z, w;
    Quaternion& operator=(const Quaternion& o);
    void operator()(const Vector* axis, float angle);
    void SetProduct(const Quaternion* a, const KsQuatU* b);
};
float Dot_47A5A0(const Vector* a, const Vector* b);
inline float KsDot(const Vector& a, const Vector* b) { return Dot_47A5A0(&a, b); }
class __declspec(align(16)) Matrix_Base
{
public:
    void Set(const Matrix_Base* m);
    void SetFrom(const Matrix_Base& m) { Set(&m); }
    void FromQuaternion_(const Quaternion* q, float scale);
    Vector r0, r1, r2, pos;
};
struct __declspec(align(16)) KsHit
{
    KsHit& operator=(const KsHit& o);
    u8 pad[PMR_VIEW_SIZE(0xF0, 0x100)];
};
class Collisions_Process { public: void BuildOOBOffset(const void* box, const Matrix_Base* m, const Vector* v, KsHit* hit); };
struct KsWorld { u8 pad0[PMR_VIEW_SIZE(0xC0, 0xE8)]; Collisions_Process* m_c0; };
class KsState { public: virtual void V0(); virtual bool Is(int a, int b, int c); };
class KsCtl
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual KsState* State();
};
struct KsShape { u8 pad0[0xC]; u8 m_c; u8 padd[3]; const void* m_10; };
struct KsSteer { u8 pad0[8]; float m_8; };
struct KsGrip { u8 pad0[8]; float m_8; float m_c; };
struct KsBoost { u8 pad0[4]; float m_4; };
struct KsModel
{
    u8 pad0[PMR_KSCRIPT(0xB4)];
    struct { u8 pad0[4]; struct { u8 pad0[PMR_VIEW_SIZE(0x5C, 0x78)]; KsBoost* m_5c; }* m_4; }* m_b4;
    struct { u8 pad0[4]; struct { KsShape* m_0; KsSteer* m_4; }* m_4; }* m_b8;
    u8 padbc[PMR_KSCRIPT(0xC0) - PMR_KSCRIPT(0xBC)];
    KsGrip* m_c0;
};

class Thing_PMR_Kart
{
public:
    virtual void V0(); virtual void V1();
    virtual Matrix_Base* GetXform();
    virtual Vector* GetVelocity();
    u8 pad4[PMR_KPAD(0x4, 0x18)];
    KsWorld* m_18;
    u8 pad1c[PMR_KPAD(0x1C, 0x28)];
    KsCtl* m_28;
    u8 pad2c[5];
    u8 m_31;
    u8 pad32;
    u8 m_33;
    u8 pad34[PMR_KPAD(0x34, 0x74)];
    float m_74;
    u8 pad78[0x28];
    KsQuatU m_a0;
    u8 padb0[PMR_KPAD(0xB0, 0x134)];
    u32 m_134;
    KsModel* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    KsVecU m_140;
    KsHitU m_150;
    u8 pad240[8];
    KsModel* m_248;
    u8 pad24c[PMR_KPAD(0x24C, 0x500)];
    float m_500, m_504, m_508, m_50c;
    u8 pad510[PMR_KPAD(0x510, 0x5B8)];
    u32 m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x8D4)];
    float m_8d4;
    u8 pad8d8[PMR_KPAD(0x8D8, 0x8EC)];
    float m_8ec;
    u8 pad8f0[0x10];
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x954)];
    float m_954;
    u8 pad958[PMR_KPAD(0x958, 0x97A)];
    u8 m_97a;
    u8 pad97b[0x45];
    float m_9c0;
    u8 pad9c4[PMR_KPAD(0x9C4, 0xA10)];
    KsBoost* m_a10;
    float GetSteeringSpeedScalar(float speed);
    void SetAngularVelocity(const void* a);
    void ActiveRotation(float dt);
    void SetGhostSource(SuKartIf* p);
    void SetGhostSink(SuPad* p);
    void SetGhostKart(bool on);
};
class Thing_PMR_Kart_Manager
{
public:
    Thing_PMR_Kart* CreateKart(Player_Human* p, SuChar* c, bool shared);
    Thing_PMR_Kart* CreateLocalKart(Player_Human* p, SuChar* c, int kart, bool shared);
};
class SuNetObj { public: virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10();
    virtual int LocalCount(); };
class SuNet { public: virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16();
    virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22();
    virtual void V23(); virtual void V24();
    virtual SuNetObj* Players(); };
class SuWorld
{
public:
    u8 pad0[0x2DF6D0];
    Thing_PMR_Kart_Manager m_2df6d0;
    u8 pad2df6d1[0x2E9190 - 0x2DF6D1];
    SuNet* m_net;
};

struct SuCompE0 {}; struct SuCompE1 {}; struct SuCompE2 {}; struct SuCompE3 {};
struct SuCompE4 {}; struct SuCompE5 {}; struct SuCompE6 {};
struct SuCompB08 { int m_0; u8 pad[8]; };
struct SuCompB14 { FileStreaming_Process* m_0; u8 pad[8]; };
struct SuCompB20 { int m_0; };
struct SuCompB24 { Players_Process* m_0; u8 pad[0x18]; };
struct SuCompB40 { int m_0; u8 pad[0x10]; };
struct SuCompB54 { World_Process* m_0; u8 pad[0x1C]; };
struct SuCompB74 { GameSettings_Process_Game* m_0; u8 pad[4]; };
struct SuCompB7C { SuNetInfo* m_0; };
struct SuCompB80 { ThingManager_Process* m_0; };
class SuComp : public SuCompE0, public SuCompE1, public SuCompE2, public SuCompE3,
               public SuCompE4, public SuCompE5, public SuCompE6, public SuCompB08,
               public SuCompB14, public SuCompB20, public SuCompB24, public SuCompB40,
               public SuCompB54, public SuCompB74, public SuCompB7C, public SuCompB80
{
};
class SuCompOwner
{
public:
    u8 pad0[0x1C];
    SuComp m_1c;
    SuComp* GetComp() { return &m_1c; }
};

float Thing_PMR_Kart::GetSteeringSpeedScalar(float speed)
{
    float g;
    if (speed < 25.0f)
    {
        g = speed * 0.04f;
        g += g;
    }
    else if (speed < 90.0f)
        g = 2.0f - (speed - 25.0f) * (1.0f / 65.0f) * g_4F84EC;
    else
        g = 1.0f;
    if (g >= 1.0f)
        return 1.0f;
    if (g <= 0.4f)
        return 0.4f;
    return g;
}

// FUNCTION: PMR 0x00423C60 // PSP: Thing_PMR_Kart::ActiveRotation(float)
void Thing_PMR_Kart::ActiveRotation(float dt)
{
    Vector v;
    v = *(KsVecU*)&m_500;
    float gain = GetSteeringSpeedScalar(GetVelocity()->Length());
    KsCtl* ctl = m_28;
    float f;
    if (m_5b8 != 0) {
        float d = KsDot(GetXform()->r2, GetVelocity());
        if (m_248 == m_138 && ctl && ctl->State()->Is(5, 0, 0)) {
            float a;
            if (d > 0.0f) {
                a = d - 1.0f;
                if (a < 0.0f)
                    a = 0.0f;
            } else {
                a = d + 1.0f;
                if (a > 0.0f)
                    a = 0.0f;
            }
            f = (float)m_5b8 * (a * m_138->m_b8->m_4->m_4->m_8 + 1.5f) * (m_8d4 - m_954 * 0.9f)
                * m_138->m_c0->m_8 * gain * 0.0384f;
            goto scaled;
        }
        float a = fabsf(d);
        if (1.0f < a)
            a = 1.0f;
        f = m_138->m_c0->m_8 * m_8d4 * a * gain * 1.6f;
    } else {
        f = m_138->m_c0->m_c * m_138->m_c0->m_8 * m_8d4;
        if (f != 0.0f)
            m_134 |= 0x4000000;
        if (GetVelocity()->LenSq() > 0.001f) {
            Vector vv;
            vv = *GetVelocity();
            Vector fw;
            fw = GetXform()->r2;
            vv.y = 0.0f;
            float sp = vv.Length();
            if (sp != 0.0f) {
                vv.x = vv.x * (1.0f / sp);
                vv.z = (1.0f / sp) * vv.z;
            }
            fw.y = 0.0f;
            fw.Normalize();
            float c = Dot_47A5A0(&fw, &vv);
            if (c >= 1.0f)
                c = 1.0f;
            else if (c <= -1.0f)
                c = -1.0f;
            float ang = f * dt * 1.5f;
            if (fabsf(SafeAcos(c)) < fabsf(ang)) {
                GetVelocity()->x = fw.x * sp;
                GetVelocity()->z = fw.z * sp;
            } else {
                Vector up(0.0f, 1.0f, 0.0f, 1.0f);
                Quaternion r;
                r(&up, ang);
                Matrix_Base m;
                m.FromQuaternion_(&r, 1.0f);
                GetVelocity()->TransformOrientation(&m);
            }
        }
    }
scaled:
    if (!(u8)((m_134 >> 28) & 1) && m_5b8 == 4 && m_8ec < 0.0f)
        f = f * -2.0f;
    if ((u8)((m_134 >> 27) & 1)) {
        float s = 1.0f;
        if (m_a10)
            s = m_a10->m_4;
        f = s * f;
    } else if (m_97a) {
        f = f * m_138->m_b4->m_4->m_5c->m_4;
    }
    v.x = f * GetXform()->r1.x + v.x;
    v.y = f * GetXform()->r1.y + v.y;
    v.z = f * GetXform()->r1.z + v.z;
    m_9c0 = Dot_47A5A0(&v, &GetXform()->r1);
    Vector w;
    w = v;
    float len = w.Length();
    if (m_5b8 >= 4 || !(len > 0.0001f)) {
        if (m_900 > 0)
            return;
        if (!(len > 0.0001f))
            return;
        if (!(GetVelocity()->Length() > 0.01f)) {
            if (!ctl)
                return;
            if (!ctl->State()->Is(0, 0, 0))
                return;
        }
    }
    w.x = w.x * (1.0f / len);
    w.y = w.y * (1.0f / len);
    w.z = (1.0f / len) * w.z;
    Quaternion q2;
    q2(&w, len * dt);
    Quaternion q;
    q.SetProduct(&q2, &m_a0);
    Matrix_Base mat;
    mat.FromQuaternion_(&q, 1.0f);
    if (mat.r1.y < 0.45f) {
        Vector up(0.0f, 1.0f, 0.0f, 1.0f);
        Vector ax;
        ax.SetCross(&up, &GetXform()->r1);
        ax.Normalize();
        v.x = ax.x * -0.2f;
        v.z = ax.z * -0.2f;
        m_500 = v.x;
        m_508 = v.z;
        SetAngularVelocity(0);
        w = v;
        len = w.Length();
        if (len > 0.0001f) {
            w.x = w.x * (1.0f / len);
            w.y = w.y * (1.0f / len);
            w.z = (1.0f / len) * w.z;
        }
        q2(&w, len * dt);
        q.SetProduct(&q2, &m_a0);
        mat.FromQuaternion_(&q, 1.0f);
        if (mat.r1.y > m_74)
            mat.Set(GetXform());
    }
    mat.pos = GetXform()->pos;
    if (!m_138->m_b8->m_4->m_0->m_c) {
        const void* id = m_138->m_b8->m_4->m_0->m_10;
        Vector p;
        p = m_140;
        KsHit hit;
        m_18->m_c0->BuildOOBOffset(id, &mat, &p, &hit);
        m_a0 = q;
        GetXform()->SetFrom(mat);
        m_150 = hit;
        m_150.m_a0 = &GetXform()->r2;
        m_150.m_a4 = GetXform();
        m_150.m_a8 = &GetXform()->r1;
        m_31 &= ~0x40;
    }
}

PMR_KOFFSET(Thing_PMR_Kart, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_50c, 0x50C); PMR_KOFFSET(Thing_PMR_Kart, m_a10, 0xA10);

#if !defined(_MSC_VER)
KsHitU& KsHitU::operator=(const KsHit& o) { __builtin_memcpy((void*)this, (const void*)&o, PMR_VIEW_SIZE(0xF0, 0x100)); return *this; }
static_assert(sizeof(KsHitU) == PMR_VIEW_SIZE(0xF0, 0x100), "KsHitU (CollisionLib::OBox)");
#endif
