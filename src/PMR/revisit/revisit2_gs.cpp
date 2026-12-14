#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/Log.h"
#include "pmr/NetStateManager.h"
#include "pmr/NetworkProcessView.h"   // PMR_NETPROC_CONNECTION / PMR_NETPROC_GAME_MESSAGEPAIRS

struct SelState434670
{
    u8 m_0;
    u8 m_83;
    u8 m_84;
    u8 pad[0x80];
    u8 m_flags;
    bool HasFlag(u8 f) { return (m_flags & f) != 0; }
    void ClearFlag(u8 f) { m_flags &= ~f; }
};
struct SelEntry434670 { u8 m_0; u8 m_1; char m_name[0x80]; SelState434670 m_state; };
class SelGroup434670
{
public:
    u8 m_0;
    int m_4;
    int m_8;
    u8 m_c;
    SelEntry434670 m_entries[4];
    u8 m_425;
    int m_428;
    int m_42c;
    int m_430;
    int m_434;
    u8 m_438;
    __declspec(noinline) void UpdateMemberCounts();
    void Commit() { UpdateMemberCounts(); m_425 = 1; }
};

void SelGroup434670::UpdateMemberCounts()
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

#define PMR_GROUP ((SelGroup434670&)m_group)
struct Players434670
{
    Players434670(int player) { count = 1; mask = count << player; }
    int count;
    u32 mask;
};

namespace NetGameEvent { struct Event { u8 m_code; u8 pad1[0x8B]; int m_time; u8 pad90[0x84]; void Send(void* to, Players434670 p) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players"); }; }
class Clock434670 { public: virtual void V0(); PMR_VDTOR_2ND virtual int Now(); };
struct Net434670 { u8 pad[0xC]; void* m_c; };
struct Mgr434670 { u8 pad[PMR_NETPROC_CONNECTION]; Clock434670* m_3c; u8 pad40[PMR_NETPROC_GAME_MESSAGEPAIRS - PMR_NETPROC_CONNECTION - sizeof(void*)]; Net434670* m_1b04; };
// GLOBAL: PMR 0x0050AB9C
int g_revealDelay = 2000;

// FUNCTION: PMR 0x00434670 // PSP: NetStateManager::OpStartGame()
void NetStateManager::OpStartGame()
{
    m_549 = 1;
    m_54c = ((Mgr434670*)m_network)->m_3c->Now() + g_revealDelay;
    for (u32 i = 0; i < 4; i++)
    {
        if (PMR_GROUP.m_entries[i].m_0)
        {
            NetGameEvent::Event msg;
            if (PMR_GROUP.m_entries[i].m_state.HasFlag(4))
            {
                msg.m_code = 4;
                msg.m_time = m_54c;
                PMR_GROUP.m_entries[i].m_state.ClearFlag(4);
                PMR_GROUP.m_entries[i].m_1 = 1;
            }
            else
            {
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting client " << i << " for not being ready to start game" << sbi::endl;
                msg.m_code = 0;
            }
            void* to = ((Mgr434670*)m_network)->m_1b04->m_c;
            if (to && i != (u32)PMR_GROUP.m_8)
                msg.Send(to, Players434670(i));
        }
    }
    PMR_GROUP.Commit();
}

// FUNCTION: PMR 0x00434750 // PSP: NetStateManager::OpLeaveGame()
void NetStateManager::OpLeaveGame()
{
    for (u32 i = 0; i < 4; i++)
    {
        if (PMR_GROUP.m_entries[i].m_0)
        {
            NetGameEvent::Event msg;
            if (PMR_GROUP.m_entries[i].m_state.HasFlag(0x10))
            {
                msg.m_code = 5;
                PMR_GROUP.m_entries[i].m_state.ClearFlag(0x10);
                PMR_GROUP.m_entries[i].m_1 = 1;
            }
            else
            {
                sbi::SingletonPtr<sbi::Log>() << sbi::startl << "Disconnecting client " << i << " for not having completed game" << sbi::endl;
                msg.m_code = 0;
            }
            void* to = ((Mgr434670*)m_network)->m_1b04->m_c;
            if (to && i != (u32)PMR_GROUP.m_8)
                msg.Send(to, Players434670(i));
        }
    }
    PMR_GROUP.Commit();
    m_stateID = 3;
    m_state = &static_cast<NetState&>(static_cast<NetGameSessionState&>(*this));
}
