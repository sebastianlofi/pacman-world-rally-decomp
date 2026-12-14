#ifndef PMR_NETSTATEMANAGER_H
#define PMR_NETSTATEMANAGER_H
#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/SignalConnection.h"
#include "pmr/NetSource.h"      // sbi::net::MessageSlot
#include "pmr/MatchMaker.h"     // sbi::net::EndPoint
#include "pmr/NetGroup.h"

namespace sbi { namespace net {
class MessageReader;
class ConnectionToken;
class SessionToken;
class AdhocScanToken;
class AdhocConnectionToken;
template <class Token> class CompletionHandler
{
public:
    virtual void OnComplete(const Token& token) = 0;
    virtual ~CompletionHandler() {}
};
} }

#include "pmr/NetworkProcessSlot.h"

class Network_Process_Game;
class GameSettings_Process_Game;
class TimeService;
#if !(defined(_MSC_VER) && !defined(__clang__))
struct LbEntry;
struct LbGame;
struct LbArgs;
#endif

class NetOperations
{
public:
    virtual ~NetOperations() {}
    virtual void OpStartPlatform() = 0;
    virtual void OpStopPlatform() = 0;
    virtual void OpRefreshGroups() = 0;
    virtual void OpHostGroup(const char* name, int maxPlayers) = 0;
    virtual void OpJoinGroup(sbi::net::EndPoint host) = 0;
    virtual void OpLeaveGroup() = 0;
    virtual void OpCreateSession() = 0;
    virtual void OpJoinSession() = 0;
    virtual void OpLeaveSession() = 0;
    virtual void OpSelectCharacter(bool next) = 0;
    virtual int OpGetPlayerIndex() const = 0;
    virtual int OpGetSessionPlayers() const = 0;
    virtual void OpSetSessionLocked(bool locked) = 0;
    virtual void OpStartGameLoading() = 0;
    virtual void OpSetLoadingComplete() = 0;
    virtual void OpStartGame() = 0;
    virtual void OpSetGameComplete() = 0;
};

class NetEnableFunc : public NetOperations {};
class NetDisableFunc : public NetOperations {};
class NetGroupFunc : public NetOperations {};
class NetLeaveGroupFunc : public NetOperations {};
class NetCreateSessionFunc : public NetOperations {};
class NetJoinSessionFunc : public NetOperations {};
class NetSessionFunc : public NetOperations {};
class NetSetSessionFunc : public NetOperations {};
class NetLeaveSessionFunc : public NetOperations {};
class NetGameLoadingFunc : public NetOperations {};
class NetLeaveGameFunc : public NetOperations {};

class NetState : public NetOperations
{
public:
    virtual bool IsHost() const = 0;
    virtual NetEnableFunc* GetEnableFunc() { return 0; }
    virtual NetDisableFunc* GetDisableFunc() { return 0; }
    virtual NetGroupFunc* GetGroupFunc() { return 0; }
    virtual NetLeaveGroupFunc* GetLeaveGroupFunc() { return 0; }
    virtual NetCreateSessionFunc* GetCreateSessionFunc() { return 0; }
    virtual NetJoinSessionFunc* GetJoinSessionFunc() { return 0; }
    virtual NetSessionFunc* GetSessionFunc() { return 0; }
    virtual NetSetSessionFunc* GetSetSessionFunc() { return 0; }
    virtual NetLeaveSessionFunc* GetLeaveSessionFunc() { return 0; }
    virtual NetGameLoadingFunc* GetGameLoadingFunc() { return 0; }
    virtual NetLeaveGameFunc* GetLeaveGameFunc() { return 0; }
};

class NetDisabledState : public NetEnableFunc, public NetState
{
public:
    virtual NetEnableFunc* GetEnableFunc();
};
class NetReadyState : public NetDisableFunc, public NetGroupFunc, public NetState
{
public:
    virtual NetDisableFunc* GetDisableFunc();
    virtual NetGroupFunc* GetGroupFunc();
};
class NetGroupedState : public NetDisableFunc, public NetLeaveGroupFunc, public NetCreateSessionFunc,
                        public NetJoinSessionFunc, public NetState
{
public:
    virtual bool IsSessionJoinable() const = 0;
    virtual NetDisableFunc* GetDisableFunc();
    virtual NetLeaveGroupFunc* GetLeaveGroupFunc();
    virtual NetCreateSessionFunc* GetCreateSessionFunc();
    virtual NetJoinSessionFunc* GetJoinSessionFunc();
};
class NetGameSessionState : public NetDisableFunc, public NetLeaveGroupFunc, public NetSessionFunc,
                            public NetSetSessionFunc, public NetLeaveSessionFunc, public NetState
{
public:
    virtual NetDisableFunc* GetDisableFunc();
    virtual NetLeaveGroupFunc* GetLeaveGroupFunc();
    virtual NetSessionFunc* GetSessionFunc();
    virtual NetSetSessionFunc* GetSetSessionFunc();
    virtual NetLeaveSessionFunc* GetLeaveSessionFunc();
};
class NetGameLoadingState : public NetDisableFunc, public NetLeaveGroupFunc, public NetGameLoadingFunc,
                            public NetSessionFunc, public NetState
{
public:
    virtual NetDisableFunc* GetDisableFunc() { return this; }
    virtual NetLeaveGroupFunc* GetLeaveGroupFunc() { return this; }
    virtual NetSessionFunc* GetSessionFunc() { return this; }
    virtual NetGameLoadingFunc* GetGameLoadingFunc();
};
class NetGameState : public NetDisableFunc, public NetLeaveGroupFunc, public NetSessionFunc,
                     public NetLeaveSessionFunc, public NetLeaveGameFunc, public NetState
{
public:
    virtual NetDisableFunc* GetDisableFunc() { return this; }
    virtual NetLeaveGroupFunc* GetLeaveGroupFunc() { return this; }
    virtual NetSessionFunc* GetSessionFunc() { return this; }
    virtual NetLeaveSessionFunc* GetLeaveSessionFunc() { return this; }
    virtual NetLeaveGameFunc* GetLeaveGameFunc() { return this; }
};

class AdhocConnector : public sbi::net::CompletionHandler<sbi::net::AdhocScanToken>,
                       public sbi::net::CompletionHandler<sbi::net::AdhocConnectionToken>
{
public:
    virtual void OnComplete(const sbi::net::AdhocScanToken& token);
    virtual void OnComplete(const sbi::net::AdhocConnectionToken& token);
    AdhocConnector() { m_platform = 0; m_state = 0; }
    void Invoke(void* platform);
    u8 m_8[8];
    void* m_platform;
    int m_state;
};

class NetStateManager : public NetDisabledState, public NetReadyState, public NetGroupedState,
                        public NetGameSessionState, public NetGameLoadingState, public NetGameState,
                        public NetworkProcessSlot, public sbi::net::MessageSlot,
                        public sbi::net::CompletionHandler<sbi::net::ConnectionToken>,
                        public sbi::net::CompletionHandler<sbi::net::SessionToken>
{
public:
    NetStateManager();
    void Create(Network_Process_Game* network, GameSettings_Process_Game* settings, TimeService* time);   // Game::Init
    void Heartbeat();
    void Destroy();
    void Next();
    void UpdatePlayer(NetGroupMember* member);
    void PowerLock();
    void PowerUnlock();
    int GetInterfaceState() const;
    void UpdateDifficulty();
    void DoLeaveGame();
    u32 GetUnlockedCharacters() const;
    template <class State> void SetState(int id) { m_stateID = id; m_state = static_cast<State*>(this); }
    virtual void OpStartPlatform();
    virtual void OpStopPlatform();
    virtual void OpRefreshGroups();
    virtual void OpHostGroup(const char* name, int maxPlayers);
    virtual void OpJoinGroup(sbi::net::EndPoint host);
    virtual void OpLeaveGroup();
    virtual void OpCreateSession();
    virtual void OpJoinSession();
    virtual void OpLeaveSession();
    virtual void OpSelectCharacter(bool next);
    virtual int OpGetPlayerIndex() const { return m_group.m_entries[m_group.m_8].m_83; }
    virtual int OpGetSessionPlayers() const { return m_group.m_428; }
    virtual void OpSetSessionLocked(bool locked);
    virtual void OpStartGameLoading();
    virtual void OpSetLoadingComplete();
    virtual void OpStartGame();
    virtual void OpSetGameComplete();
    virtual bool IsHost() const { return m_group.m_0; }
    virtual bool IsSessionJoinable() const;
    virtual void OpLeaveGame();
    virtual void OnComplete(const sbi::net::ConnectionToken& token);
    virtual void OnComplete(const sbi::net::SessionToken& token);
    virtual void OnRemoteConnect(int player);
    virtual void OnRemoteDisconnect(int player);
    virtual void OnForceShutdown();
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
#if !(defined(_MSC_VER) && !defined(__clang__))
    void UpdatePlayer(LbEntry* e);
    LbGame GetSessionView()
        PMR_NATIVE_SYMBOL("_ZNK17NetStateManager_214GetSessionViewEv");
    void Finish();
    void ProcessCommand(int cmd, LbArgs a)
        PMR_NATIVE_SYMBOL("_ZN17NetStateManager_314ProcessCommandEi12S432E90_Args");
#endif

    u8 pad7c[0x84 - 0x7C];
    int m_84;
    int m_88;
    Network_Process_Game* m_network;
    sbi::SignalConnection m_90;
    NetSignalConnection m_9c;
    GameSettings_Process_Game* m_settings;
    TimeService* m_time;
    int m_stateID;
    NetState* m_state;
    AdhocConnector m_adhoc;
    u8 m_d0;
    u8 m_d1;
    u8 padd2[2];
    NetGroup m_group;
    int m_510;
    u8 m_514;
    u8 pad515;
    u8 m_516;
    u8 pad517;
    u8 m_518;
    u8 pad519[3];
    u8 m_51c[0x20];
    u8 m_53c;
    u8 pad53d[0x540 - 0x53D];
    int m_540;
    int m_544;
    u8 m_548;
    u8 m_549;
    u8 pad54a[2];
    int m_54c;
    u8 m_550;
    u8 pad551[3];
};

#endif
