#ifndef W8_NETWORK_PROCESS_H
#define W8_NETWORK_PROCESS_H
#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/NetTypeLib.h"
#include "pmr/NetTypes_Game.h"
#include "pmr/NetSource.h"     // sbi::net::MessageSlot
#if !defined(_MSC_VER)
#include "pmr/NetworkProcessView.h"
#endif

namespace sbi { namespace net {
class MessageReader;
class Connection;
class ConnectionSlot
{
public:
    virtual ~ConnectionSlot() {}
    virtual void OnRemoteConnect(int player) = 0;
    virtual void OnRemoteDisconnect(int player) = 0;
};
} }

class Network_Process : public Process_Base, public sbi::net::MessageSlot, public sbi::net::ConnectionSlot
{
public:
    Network_Process();
    virtual ~Network_Process();
    void Destroy();
    void StartPlatform();
    bool StartEngine();
    void StopConnection();
    void StopEngine();
    void StopPlatform();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Create();
    virtual bool IsValid() const;
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
    virtual void OnRemoteConnect(int player);
    virtual void OnRemoteDisconnect(int player);
    virtual void OnEngineStart() {}
    virtual void OnEngineStop() {}
    virtual void OnConnectionStart() {}
    virtual void OnConnectionStop() {}
    virtual void OnSessionStart() {}
    virtual void OnSessionStop() {}

    u8 pad24[0x2C - 0x24];
    void* m_2c;
    void* m_platform;
    u8 pad34[4];
    sbi::net::Engine* m_engine;
    sbi::net::Connection* m_connection;
#if defined(_MSC_VER)
    u8 pad40[0x1AC4 - 0x40];
#else
    u8 pad40[PMR_SIZEOF_Network_Process - PMR_NETPROC_SESSION];
#endif
};

class Network_Process_Game : public Network_Process
{
public:
    virtual void OnEngineStart();
    virtual void OnEngineStop();
    virtual void OnConnectionStart();
    virtual void OnConnectionStop();

    NetTypes_Game m_types;
    NetMessages_Game m_messages;
    u8 pad1b4c[8];
};

#endif
