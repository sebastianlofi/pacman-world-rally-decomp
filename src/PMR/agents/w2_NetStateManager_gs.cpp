#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/VSlots.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/NetStateManager.h"
#include "pmr/NetworkProcessView.h"

namespace sbi { namespace net {
class Connection { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual int GetLocalIndex(); };
class Session;
class MessageSignal { public: virtual void V0(); PMR_VDTOR_2ND virtual void Connect(SignalConnection* connection, MessageSlot* slot); };
class Message { public: virtual void V0(); PMR_VDTOR_2ND virtual MessageSignal* GetSignal(); };
class ConnectionToken { public: u8 pad0[4]; int m_result; u8 pad8[PMR_VIEW_SIZE(8, 0x10)]; Connection* m_connection; };
class SessionToken { public: u8 pad0[4]; int m_result; u8 pad8[PMR_VIEW_SIZE(8, 0x10)]; Session* m_session; };
struct ClientSet { ClientSet() : m_count(0), m_mask(0) {} int m_count; u32 m_mask; };
} }

struct NetPlayerInfo
{
    u8 m_playerIndex;
    u8 m_team;
    u8 m_character;
    char m_name[0x80];
    u8 m_flags;
};
struct NetGroupMemberView      // NetGroupMember
{
    u8 m_used;
    u8 m_changed;
    char m_name[0x80];
    NetPlayerInfo m_info;
};
class NetGroupView
{
public:
    void InitMember(int i, int index)
    {
        NetGroupMemberView& member = m_members[i];
        member.m_used = 1;
        member.m_info.m_playerIndex = index;
        member.m_info.m_team = 0;
        member.m_info.m_character = 0;
        member.m_info.m_flags = 0;
    }
    bool m_active;
    int m_localIndex;
    int m_playerIndex;
    u8 m_c;
    NetGroupMemberView m_members[4];
    u8 m_changed;
    u8 pad426[0x43C - 0x426];
};
#define PMR_GROUP ((NetGroupView&)m_group)

struct GameSettings_Difficulty { u8 pad0[0x2C]; int m_difficulty; };
struct GameSettings_Data
{
    u8 pad0[PMR_GS_PROFILEDATA];
    GameSettings_Difficulty* m_difficulty;
    u8 pad20ec[PMR_GS_STATE(0x34B7) - PMR_GS_PROFILEDATA - sizeof(void*)];
    u8 m_interfaceState;
    u8 pad34b8[2];
    u8 m_difficultyLevel;
};
struct NetMessageHolder { u8 pad0[PMR_NETTYPEPAIR_C]; sbi::net::Message* m_message; };
class NetSessionHolder { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Close(int a); };
struct NetSessionRef { u8 pad0[PMR_MATCHMAKER_ACTIVE]; NetSessionHolder* m_holder; };
class Network_Process_Game
{
public:
    void StoreConnection(sbi::net::Connection* connection);
    void StoreSession(sbi::net::Session* session);
    NetSessionRef* GetSession() { return m_session.m_holder ? &m_session : 0; }
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    NetSessionRef m_session;
    u8 pad58[PMR_NETPROC_SHUTDOWN - PMR_NETPROC_MATCHMAKER - sizeof(NetSessionRef)];
    int m_e4c;
    u8 pade50[PMR_NETPROC_GAME_MESSAGEPAIRS - PMR_NETPROC_SHUTDOWN - 4];
    NetMessageHolder* m_messages;
};

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(GameSettings_Data, m_difficulty) == PMR_GS_PROFILEDATA && __builtin_offsetof(GameSettings_Data, m_difficultyLevel) == PMR_GS_STATE(0x34BA)
              && __builtin_offsetof(Network_Process_Game, m_session) == PMR_NETPROC_MATCHMAKER && __builtin_offsetof(Network_Process_Game, m_e4c) == PMR_NETPROC_SHUTDOWN
              && __builtin_offsetof(Network_Process_Game, m_messages) == PMR_NETPROC_GAME_MESSAGEPAIRS && __builtin_offsetof(NetSessionRef, m_holder) == PMR_MATCHMAKER_ACTIVE
              && __builtin_offsetof(sbi::net::ConnectionToken, m_connection) == 0x18, "w2's views at the native offsets (pmr/ViewSize.h, pmr/NetworkProcessView.h)");
#endif

namespace NetGameEvent {
class Event
{
public:
    Event(u8 type) { m_type = type; }
    void Send(sbi::net::Message* message, sbi::net::ClientSet clients) PMR_NATIVE_SYMBOL("_ZN12NetGameEvent5Event4SendEP14C435BD0_Socket15S435BD0_Players");
    u8 m_type;
    u8 m_data[0x113];
};
}

// FUNCTION: PMR 0x00432E00
void NetGroup::Destroy()
{
    m_0 = false;
}

// FUNCTION: PMR 0x00432E10
void NetStateManager::PowerLock()
{
}

// FUNCTION: PMR 0x00432E20
void NetStateManager::PowerUnlock()
{
}

// FUNCTION: PMR 0x00432E30
int NetStateManager::GetInterfaceState() const
{
    int state = ((GameSettings_Data*)m_settings)->m_interfaceState;
    switch (m_stateID)
    {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    }
    return state;
}

// FUNCTION: PMR 0x004332F0
void NetStateManager::UpdateDifficulty()
{
    GameSettings_Data* settings = ((GameSettings_Data*)m_settings);
    u8 difficulty = settings->m_difficultyLevel;
    if (difficulty > 0)
        difficulty--;
    if (settings->m_difficulty->m_difficulty != difficulty)
        settings->m_difficulty->m_difficulty = difficulty;
}

// FUNCTION: PMR 0x00433C40
void NetStateManager::DoLeaveGame()
{
    SetState<NetGameSessionState>(3);
}

// FUNCTION: PMR 0x00433B80 sym=?OnComplete@NetStateManager@@UAEXABVSessionToken@net@sbi@@@Z
void NetStateManager::OnComplete(const sbi::net::SessionToken& token)
{
    Network_Process_Game* network = m_network;
    m_88 = 0;
    if (token.m_result == 0)
    {
        network->StoreSession(token.m_session);
        SetState<NetGameLoadingState>(4);
        if (m_group.m_0)
        {
            if (m_network->m_messages->m_message)
            {
                NetGameEvent::Event event(3);
                event.Send(m_network->m_messages->m_message, sbi::net::ClientSet());
            }
        }
    }
    else
    {
        network->m_e4c = 1;
        OpLeaveGroup();
    }
}

// FUNCTION: PMR 0x00433E00 sym=?OnComplete@NetStateManager@@UAEXABVConnectionToken@net@sbi@@@Z
void NetStateManager::OnComplete(const sbi::net::ConnectionToken& token)
{
    m_88 = 0;
    if (token.m_result == 0)
    {
        sbi::net::Connection* connection = token.m_connection;
        m_network->StoreConnection(connection);
        m_network->m_messages->m_message->GetSignal()->Connect(&m_9c, this);
        PMR_GROUP.m_playerIndex = connection->GetLocalIndex();
        SetState<NetGroupedState>(2);
        NetGroupView* group = &PMR_GROUP;
        if (group->m_active)
        {
            PMR_GROUP.m_localIndex = PMR_GROUP.m_playerIndex;
            NetGroupMemberView& member = group->m_members[group->m_playerIndex];
            group->InitMember(group->m_playerIndex, PMR_GROUP.m_localIndex);
            member.m_changed = 1;
            int start = ((GameSettings_Process*)m_settings)->GetCodeVariable(0x19D, member.m_info.m_team + 1, 0, 0, 0);
            if (start <= 0)
                start = 1;
            member.m_info.m_character = (u8)((NetGroup*)group)->NextFree(start, false, GetUnlockedCharacters());
            ((NetGroup*)group)->UpdateMemberCounts();
            group->m_changed = 1;
        }
        else
            PMR_GROUP.m_localIndex = 0;
        m_510 = 0;
        m_540 = 0;
        m_544 = 0;
        ((GameSettings_Process*)m_settings)->SetCodeVariable(0x7F9, 0, 1, 0, 0, 0);
    }
    else
    {
        m_group.Destroy();
        m_d1 = 0;
        m_network->GetSession()->m_holder->Close(0);
        m_network->m_e4c = 1;
        SetState<NetReadyState>(1);
    }
}
