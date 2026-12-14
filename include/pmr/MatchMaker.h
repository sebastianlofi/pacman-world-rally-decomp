#ifndef PMR_MATCHMAKER_H
#define PMR_MATCHMAKER_H

#include "pmr/types.h"
#include "pmr/SignalConnection.h"
#include <string.h>

namespace sbi { namespace net {
struct EndPoint
{
    u8 m_bytes[0x20];
    bool operator==(const EndPoint& o) const { return memcmp(this, &o, sizeof(EndPoint)) == 0; }
};

class GameSession
{
public:
    virtual ~GameSession() {}
    virtual EndPoint GetEndPoint() const = 0;
    virtual const char* GetName() const = 0;
    virtual u32 GetLevel() const = 0;
    virtual u32 GetGameType() const = 0;
    virtual u32 GetJoinedPlayers() const = 0;
    virtual u32 GetMaxPlayers() const = 0;
    virtual const u8* GetData() const = 0;
    virtual u8 GetDataCount() const = 0;
    virtual int GetLatency() const = 0;
};

class LobbySlot
{
public:
    virtual ~LobbySlot() {}
    virtual void OnGameSessionFound(const GameSession& session) = 0;
};
} }

struct GameSessionNameChar
{
    char m_c;
    GameSessionNameChar& operator=(const GameSessionNameChar& o) { m_c = o.m_c; return *this; }
};

class GameSession : public sbi::net::GameSession
{
public:
    GameSession();
    virtual sbi::net::EndPoint GetEndPoint() const;
    virtual const char* GetName() const;
    virtual u32 GetLevel() const;
    virtual u32 GetGameType() const;
    virtual u32 GetJoinedPlayers() const;
    virtual u32 GetMaxPlayers() const;
    virtual const u8* GetData() const { return 0; }
    virtual u8 GetDataCount() const { return 0; }
    virtual int GetLatency() const;
    void Reset();
    void Update(const sbi::net::GameSession& session);
    sbi::net::EndPoint m_endPoint;
    GameSessionNameChar m_name[0x64];
    u32 m_level;
    u32 m_gameType;
    u32 m_joinedPlayers;
    u32 m_maxPlayers;
    u32 m_98;
    u32 m_9C;
    int m_latency;
    bool m_updated;
    u32 m_sampleCount;
    float m_avgLatency;
};

class MatchMaker : public sbi::net::LobbySlot
{
public:
    MatchMaker();
    virtual ~MatchMaker();
    virtual void OnGameSessionFound(const sbi::net::GameSession& session);
    void Start(void* library, void* engine);
    void Stop();
    void PackSessions();
    void* GetEngine() const { return m_engine; }
    u32 m_4;
    u32 m_8;
    void* m_engine;
    void* m_10;
    NetSignalConnection m_connection;
    GameSession m_sessions[20];
    u32 m_count;
};

#endif
