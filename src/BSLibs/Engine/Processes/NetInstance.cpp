#include "pmr/types.h"
#include "pmr/NetTrace.h"
#include "pmr/NetInstance.h"
#line 5 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\NetInstance.cpp"

namespace sbi { namespace net {
class Session; class NetClass; class Message; class SessionToken; class ClientSet; class Client;
class Connection
{
public:
    virtual ~Connection();
    virtual u32 GetTime();
    virtual Client* GetSelf() const;
    virtual ClientSet* GetClientSet() const;
    virtual int CreateSession(const char* name, SessionToken& token);
#if defined(_MSC_VER)
    virtual void Free(Session* session);
    virtual void Free(NetClass* netClass);
    virtual void Free(Message* message);
    virtual void Free(NetObject* object);
#else
    virtual void Free(NetObject* object);
    virtual void Free(Message* message);
    virtual void Free(NetClass* netClass);
    virtual void Free(Session* session);
#endif
};
} }

class Network_Process { public: void Free(NetInstance* instance); };

// FUNCTION: PMR 0x0045BF40 // PSP: NetInstance::NetInstance()
NetInstance::NetInstance()
{
    m_key = -1;
    m_type = -1;
    m_local = 0;
    m_remote = 0;
    m_source = 0;
    m_next = 0;
}

// FUNCTION: PMR 0x0045BF60 // PSP: NetInstance::Create(int, NetSourceBase*, int)
void NetInstance::Create(int key, NetSourceBase* source, int type)
{
    m_key = key;
    m_source = source;
    m_type = type;
    m_local = 0;
    m_remote = 0;
    m_next = 0;
}

// FUNCTION: PMR 0x0045BF90 // PSP: NetInstance::SetLocal(NetInstantiable*)
void NetInstance::SetLocal(NetInstantiable* local)
{
    m_local = local;
    if (local)
        local->OnNetDataChange();
}

// FUNCTION: PMR 0x0045BFB0 // PSP: NetInstance::SetRemote(sbi::net::NetObject*)
void NetInstance::SetRemote(sbi::net::NetObject* remote)
{
    m_remote = remote;
    NetTrace("Associating sbinet object 0x%x to key %i\n", remote, m_key);
    if (m_local)
        m_local->OnNetDataChange();
}

// FUNCTION: PMR 0x0045BFD0 // PSP: NetInstantiable::Destroy(Network_Process*)
void NetInstantiable::Destroy(Network_Process* network)
{
    if (m_netInstance) {
        m_netInstance->SetLocal(0);
        network->Free(m_netInstance);
        m_netInstance = 0;
    }
}

// FUNCTION: PMR 0x0045C000 // PSP: NetInstance::Destroy(sbi::net::Connection*)
void NetInstance::Destroy(sbi::net::Connection* connection)
{
    if (m_key != -1) {
        NetInstantiable* local = m_local;
        if (local) {
            local->m_netInstance = 0;
            SetLocal(0);
            local->OnNetInstanceDestroy(this);
        }
        if (m_remote && connection) {
            connection->Free(m_remote);
            SetRemote(0);
        }
        m_key = -1;
    }
}
