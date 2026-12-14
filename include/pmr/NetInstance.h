#ifndef PMR_NETINSTANCE_H
#define PMR_NETINSTANCE_H

#include "pmr/types.h"

class NetInstance;
class NetSourceBase;
class Network_Process;
namespace sbi { namespace net { class NetObject; class Connection; } }

class NetInstantiable
{
public:
    NetInstantiable() : m_netInstance(0) {}
    virtual ~NetInstantiable() {}
    virtual void OnNetDataChange() {}
    virtual void OnNetEvent(int event, const void* data) {}
    virtual void OnNetInstanceDestroy(NetInstance* instance) {}
    void Destroy(Network_Process* network);
    inline void Attach(NetInstance* instance);
    NetInstance* m_netInstance;
};

class NetInstance
{
public:
    NetInstance();
    void Create(int key, NetSourceBase* source, int type);
    void SetLocal(NetInstantiable* local);
    void SetRemote(sbi::net::NetObject* remote);
    void Destroy(sbi::net::Connection* connection);

    int m_key;
    int m_type;
    NetInstantiable* m_local;
    sbi::net::NetObject* m_remote;
    NetSourceBase* m_source;
    NetInstance* m_next;
};

#endif
