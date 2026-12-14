#ifndef PMR_NETSOURCE_H
#define PMR_NETSOURCE_H
#include "pmr/types.h"
#include "pmr/SignalConnection.h"

class NetInstance;
class NetInstantiable;
class Thing_Base;
class Player_Base;
class Network_Process;

#include "pmr/sbinet_slots.h"

class NetSourceBase
{
public:
    virtual ~NetSourceBase() {}
    virtual sbi::net::Message* GetNetMessage() { return 0; }
    virtual Thing_Base* GetThing(NetInstance* instance) { return 0; }
    virtual Player_Base* GetPlayer(NetInstance* instance) { return 0; }
    void Link(NetInstance* instance, NetInstantiable* local, sbi::net::NetObject* remote);
};

template <int N> class NetMessageSource : public sbi::net::MessageSlot
{
public:
    void NetInit(Network_Process* network);
    void Detach()
    {
        m_connection.Disconnect();
        m_message = 0;
    }
    sbi::net::Message* m_message;
    NetSignalConnection m_connection;
};
template <int N> class NetMessageSource_Game : public sbi::net::MessageSlot
{
public:
    void Detach()
    {
        m_connection.Disconnect();
        m_message = 0;
    }
    sbi::net::Message* m_message;
    NetSignalConnection m_connection;
};

template <class T> class NetObjectBinder : public sbi::net::NetClassSlot
{
public:
    virtual void OnCreate(sbi::net::NetObject* object);
    virtual void OnDestroy(sbi::net::NetObject* object);
    Network_Process* m_network;
    NetSourceBase* m_source;
    sbi::net::NetClass* m_class;
};

template <class T, int N> class NetObjectSource : public NetObjectBinder<T>
{
public:
    void NetInit(Network_Process* network, NetSourceBase* source);
    void Detach()
    {
        m_connection.Disconnect();
        this->m_class = 0;
    }
    NetSignalConnection m_connection;
};
template <class T, int N> class NetObjectSource_Game : public NetObjectBinder<T>
{
public:
    void Detach()
    {
        m_connection.Disconnect();
        this->m_class = 0;
    }
    NetSignalConnection m_connection;
};

class NetEmptySource {};

template <class M, class O> class NetSource : public NetSourceBase, public M, public O
{
public:
    void NetInit(Network_Process* network);
    virtual sbi::net::Message* GetNetMessage() { return this->m_message; }
};
template <class M, class O> class NetSource_Game : public NetSourceBase, public M, public O
{
public:
    virtual sbi::net::Message* GetNetMessage() { return this->m_message; }
};

#endif
