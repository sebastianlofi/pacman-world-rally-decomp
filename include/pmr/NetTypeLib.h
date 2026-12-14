#ifndef PMR_NETTYPELIB_H
#define PMR_NETTYPELIB_H

#include "pmr/types.h"

namespace sbi { namespace net {
class Connection;
class Engine
{
public:
    virtual ~Engine();
    virtual void Heartbeat();
    virtual void CreateHostConnection();
    virtual void CreateConnection();
    virtual void Free3();
    virtual void Free2();
    virtual void Free1();
    virtual void CreateRegistration();
    virtual int CreateMessageType();
};
} }

struct NetTypePair
{
    NetTypePair() { m_handle = -1; m_c = 0; }
    u32 m_0;
    u32 m_4;
    int m_handle;
    __w64 unsigned int m_c;
};
typedef NetTypePair NetMessagePair;

class NetTypeLibBase
{
public:
    NetTypeLibBase(NetTypePair* pairs, unsigned int count);
    virtual ~NetTypeLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
    void OnConnectionStart(sbi::net::Connection* connection);
    void OnConnectionStop();
    void OnEngineStop();
    u32 m_4;
    u32 m_8;
    NetTypePair* m_pairs;
    u32 m_count;
};

class NetMessageLibBase
{
public:
    NetMessageLibBase(NetMessagePair* pairs, unsigned int count);
    virtual ~NetMessageLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
    void OnConnectionStart(sbi::net::Connection* connection);
    void OnConnectionStop();
    void OnEngineStop();
    u32 m_4;
    u32 m_8;
    NetMessagePair* m_pairs;
    u32 m_count;
};

class NetTypes : public NetTypeLibBase
{
public:
    NetTypes() : NetTypeLibBase(m_types, 1) {}
    virtual void OnEngineStart(sbi::net::Engine* engine);
    NetTypePair m_types[1];
};

class NetMessages : public NetMessageLibBase
{
public:
    NetMessages() : NetMessageLibBase(m_messages, 4) {}
    virtual void OnEngineStart(sbi::net::Engine* engine);
    NetMessagePair m_messages[4];
};

#endif
