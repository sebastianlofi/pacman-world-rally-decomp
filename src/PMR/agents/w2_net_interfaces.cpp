#include "pmr/types.h"
#include <new>

namespace sbi {
class SignalConnection;
class SignalBase
{
public:
    virtual ~SignalBase() {}
    virtual void Release(SignalConnection* connection) = 0;
};
namespace net {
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
class NetObject;
class NetClassSlot
{
public:
    virtual ~NetClassSlot() {}
    virtual void OnCreate(NetObject* object) = 0;
    virtual void OnDestroy(NetObject* object) = 0;
};
}
}
class NetTypeLibBase
{
public:
    virtual ~NetTypeLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
};
struct NetTypePair { u32 m_0; u32 m_4; int m_handle; __w64 unsigned int m_c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(NetTypePair) == 0x18, "w2_net_interfaces.cpp: NetTypePair view (pmr/NetTypeLib.h)");
#endif
class NetMessageLibBase
{
public:
    virtual ~NetMessageLibBase() {}
    virtual void OnEngineStart(sbi::net::Engine* engine) = 0;
    u32 m_4;
    u32 m_8;
    NetTypePair* m_pairs;
    u32 m_count;
};

class NetMessages_Game : public NetMessageLibBase
{
public:
    virtual void OnEngineStart(sbi::net::Engine* engine)
    {
        m_pairs[0].m_handle = engine->CreateMessageType();
        m_pairs[1].m_handle = engine->CreateMessageType();
        m_pairs[2].m_handle = engine->CreateMessageType();
        m_pairs[3].m_handle = engine->CreateMessageType();
    }
};

void EmitVtables_w2_net(sbi::SignalBase* a)
{
    a->sbi::SignalBase::~SignalBase();
}
// FUNCTION: PMR 0x004060B0 sym=??_GSignalBase@sbi@@UAEPAXI@Z
