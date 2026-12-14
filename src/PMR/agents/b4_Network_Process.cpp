#include "pmr/types.h"
#include "pmr/VSlots.h"
#define PMR_MEMORY_HEAP_API
#include "pmr/Memory.h"
#include "pmr/NetTrace.h"
#include "pmr/SignalConnection.h"
#include <new>
#include "pmr/MatchMaker.h"
#include "pmr/NetworkProcessView.h"

class ProcessManager;
class Process_Base
{
public:
    virtual ~Process_Base() {}
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
#if !defined(_MSC_VER)
    virtual class Process_Serializer* GetSerializeInterface();
    virtual int GetRestorePriority();
    virtual void RefreshingQuadrantPack(class WGX_TileQuadrant* q);
    virtual void ReleasingQuadrantPack(class WGX_TileQuadrant* q);
#endif
    u8 m_base4[0x10];
    u32 m_id;
    u8 m_active;
};

namespace sbi { namespace net {
class MessageReader;
class MessageFormatter
{
public:
    virtual ~MessageFormatter();
#if defined(_MSC_VER)
    virtual void Read(MessageReader* r, signed char& v) = 0;
    virtual void Read(MessageReader* r, unsigned char& v) = 0;
    virtual void Read(MessageReader* r, short& v) = 0;
    virtual void Read(MessageReader* r, unsigned short& v) = 0;
    virtual void Read(MessageReader* r, int& v) = 0;
    virtual void Read(MessageReader* r, unsigned int& v) = 0;
    virtual void Read(MessageReader* r, float& v) = 0;
    virtual void Read(MessageReader* r, char* s, unsigned int size) = 0;
    virtual void Write(signed char v, char*& p) = 0;
    virtual void Write(unsigned char v, char*& p) = 0;
    virtual void Write(short v, char*& p) = 0;
    virtual void Write(unsigned short v, char*& p) = 0;
    virtual void Write(int v, char*& p) = 0;
    virtual void Write(unsigned int v, char*& p) = 0;
    virtual void Write(float v, char*& p) = 0;
    virtual void Write(const char* s, char*& p, char* const& end) = 0;
#else
    virtual void Read(MessageReader* r, char* s, unsigned int size) = 0;
    virtual void Read(MessageReader* r, float& v) = 0;
    virtual void Read(MessageReader* r, unsigned int& v) = 0;
    virtual void Read(MessageReader* r, int& v) = 0;
    virtual void Read(MessageReader* r, unsigned short& v) = 0;
    virtual void Read(MessageReader* r, short& v) = 0;
    virtual void Read(MessageReader* r, unsigned char& v) = 0;
    virtual void Read(MessageReader* r, signed char& v) = 0;
    virtual void Write(const char* s, char*& p, char* const& end) = 0;
    virtual void Write(float v, char*& p) = 0;
    virtual void Write(unsigned int v, char*& p) = 0;
    virtual void Write(int v, char*& p) = 0;
    virtual void Write(unsigned short v, char*& p) = 0;
    virtual void Write(short v, char*& p) = 0;
    virtual void Write(unsigned char v, char*& p) = 0;
    virtual void Write(signed char v, char*& p) = 0;
#endif
};
struct ClientSet { ClientSet(int count, u32 mask) : m_count(count), m_mask(mask) {} int m_count; u32 m_mask; };
class Message
{
public:
    virtual ~Message();
    virtual void V1();
    virtual void V2();
    virtual void Send(char type, ClientSet& clients, const char* buf, unsigned int size, bool reliable);
    static MessageFormatter* GetFormatter();
};
class MessageSlot
{
public:
    virtual ~MessageSlot() {}
    virtual void OnMessage(int type, int from, MessageReader* reader) = 0;
};
class ConnectionSlot
{
public:
    virtual ~ConnectionSlot() {}
    virtual void OnRemoteConnect(int player) = 0;
    virtual void OnRemoteDisconnect(int player) = 0;
};
} }

// The platform / engine / connection objects (PC sbinet library).
class NetPlatform { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual bool IsReady(); virtual void V4(); virtual void V5(); virtual bool IsOnline(); };
class NetEngine { public: virtual void V0(); PMR_VDTOR_2ND virtual void Heartbeat(); };

struct NetworkForceShutdown {};
#if defined(_MSC_VER)
class NetworkProcessSignal { public: void Send(NetworkForceShutdown e); };
#else
class NetworkProcessSignal { public: void Send(u32 unused) PMR_NATIVE_SYMBOL("_ZN7C45B0908ActivateEj"); };
#endif

class Network_Process : public Process_Base, public sbi::net::MessageSlot, public sbi::net::ConnectionSlot
{
public:
#if !defined(_MSC_VER)
    virtual bool Create();
    virtual bool IsValid() const;
#endif
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
    virtual void OnRemoteConnect(int player);
    virtual void OnRemoteDisconnect(int player);

    void ForceDisconnect(int player);
    void StopConnection();
    void StopPlatform();

    u8 pad24[PMR_NETPROC_PLATFORM - PMR_NETPROC_OWN];
    NetPlatform* m_platform;
    u8 pad34[PMR_NETPROC_ENGINE - PMR_NETPROC_PLATFORM - sizeof(void*)];
    NetEngine* m_engine;
    void* m_connection;
    u8 pad40[PMR_NETPROC_SIGNAL - PMR_NETPROC_CONNECTION - sizeof(void*)];
    NetworkProcessSignal m_signal;
    u8 pade35[PMR_NETPROC_ADDED - PMR_NETPROC_SIGNAL - 1];
    char m_added;
    u8 pade49[3];
    int m_shutdownReason;
    u8 pade50[PMR_NETPROC_MESSAGEPAIRS - PMR_NETPROC_SHUTDOWN - 4];
    struct NetMessageHolder* m_messages;
    u8 pade84[PMR_NETPROC_DISCONNECT - PMR_NETPROC_MESSAGEPAIRS - sizeof(void*)];
    char m_disconnectRequested;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Network_Process, m_platform) == PMR_NETPROC_PLATFORM
              && __builtin_offsetof(Network_Process, m_engine) == PMR_NETPROC_ENGINE
              && __builtin_offsetof(Network_Process, m_connection) == PMR_NETPROC_CONNECTION
              && __builtin_offsetof(Network_Process, m_signal) == PMR_NETPROC_SIGNAL
              && __builtin_offsetof(Network_Process, m_added) == PMR_NETPROC_ADDED
              && __builtin_offsetof(Network_Process, m_shutdownReason) == PMR_NETPROC_SHUTDOWN
              && __builtin_offsetof(Network_Process, m_messages) == PMR_NETPROC_MESSAGEPAIRS
              && __builtin_offsetof(Network_Process, m_disconnectRequested) == PMR_NETPROC_DISCONNECT,
              "b4's Network_Process view: pmr/NetworkProcessView.h");
#endif

struct NetMessageHolder { u8 pad0[PMR_NETTYPEPAIR_C]; sbi::net::Message* m_message; };

class NetProcessEvent
{
public:
    u8 m_type;
    void Send(sbi::net::Message* message, sbi::net::ClientSet clients);
};
// FUNCTION: PMR 0x0045A2A0
void NetProcessEvent::Send(sbi::net::Message* message, sbi::net::ClientSet clients)
{
    char type = 0;
    char buf[1];
    char* p = buf;
    sbi::net::Message::GetFormatter()->Write(m_type, p);
    if (m_type == 0)
        type = 2;
#if defined(_MSC_VER)
    message->Send(type, clients, buf, p - buf, true);
#else
    message->Send(type, clients, buf, (unsigned int)(p - buf), true);
#endif
}

// FUNCTION: PMR 0x0045A420 // PSP: Network_Process::ForceDisconnect(int)
void Network_Process::ForceDisconnect(int player)
{
    NetTrace("Forcing peer %i to disconnect\n", player);
    NetProcessEvent e;
    e.m_type = 0;
    if (m_messages->m_message)
        e.Send(m_messages->m_message, sbi::net::ClientSet(1, 1 << player));
}

// FUNCTION: PMR 0x0045A390 // PSP: Network_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Network_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_added = 1;
}

// FUNCTION: PMR 0x0045A3A0 // PSP: Network_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Network_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_added = 0;
}

// FUNCTION: PMR 0x0045A460 // PSP: Network_Process::OnMessage(int, int, sbi::net::MessageReader*) // STANDIN: 4-byte local read through an unsigned char& cast
void Network_Process::OnMessage(int type, int from, sbi::net::MessageReader* reader)
{
    u32 ok;
    sbi::net::Message::GetFormatter()->Read(reader, (unsigned char&)ok);
    if (!(unsigned char)ok) {
        m_shutdownReason = 3;
        m_disconnectRequested = 1;
    }
}

// FUNCTION: PMR 0x0045A4A0 // PSP: Network_Process::Shutdown(ProcessManager*)
bool Network_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045A4B0 // PSP: Network_Process::Startup(ProcessManager*)
bool Network_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045AD80 // PSP: Network_Process::Heartbeat(ProcessManager*)
void Network_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_added) {
        if (m_engine)
            m_engine->Heartbeat();
        if (m_connection && m_disconnectRequested)
            StopConnection();
        if (m_shutdownReason == 0) {
            if (m_platform) {
                if (!m_platform->IsReady())
                    m_shutdownReason = 2;
                else if (m_engine && !m_platform->IsOnline())
                    m_shutdownReason = 3;
            }
            if (m_shutdownReason) {
                StopPlatform();
#if defined(_MSC_VER)
                m_signal.Send(NetworkForceShutdown());
#else
                m_signal.Send(0);
#endif
            }
        }
    }
}

extern "C" void* C45A9D0_Alloc(u32 size);
#if defined(_MSC_VER) && !defined(__clang__)
namespace {
#else
namespace NetworkProcessAlloc {
#endif
// FUNCTION: PMR 0x0045A360 sym=?net_malloc@?A0x // PSP: (anonymous namespace)::net_malloc(unsigned int)
void* net_malloc(unsigned int size)
{
    return C45A9D0_Alloc(size);
}

// FUNCTION: PMR 0x0045A370 sym=?net_realloc@?A0x // PSP: (anonymous namespace)::net_realloc(void*, unsigned int)
void* net_realloc(void* p, unsigned int size)
{
    return 0;
}

// FUNCTION: PMR 0x0045A380 sym=?net_free@?A0x // PSP: (anonymous namespace)::net_free(void*)
void net_free(void* p)
{
    operator delete[](p);
}

// FUNCTION: PMR 0x0045A4C0 sym=?CreatePool@?A0x // PSP: (anonymous namespace)::CreatePool(const unsigned int, void*&, const unsigned int)
void CreatePool(const unsigned int pool, void*& buf, const unsigned int size)
{
    buf = C45A9D0_Alloc(size);
    if (!buf)
        NetTrace("Could not create network pool ");
    else {
        NetTrace("Network pool ", size, " bytes is available");
        sbi::Memory::InitHeap((sbi::Memory::Heap)pool, buf, size);
    }
}

// FUNCTION: PMR 0x0045A4F0 sym=?DestroyPool@?A0x // PSP: (anonymous namespace)::DestroyPool(const unsigned int, void*&)
void DestroyPool(const unsigned int pool, void*& buf)
{
    if (buf) {
        NetTrace("Destroying network pool");
        sbi::Memory::ReleaseHeap((sbi::Memory::Heap)pool);
        operator delete[](buf);
        buf = 0;
    }
}
}

// FUNCTION: PMR 0x0045AF70 // PSP: GameSession::GetEndPoint() const
sbi::net::EndPoint GameSession::GetEndPoint() const
{
    return m_endPoint;
}

// FUNCTION: PMR 0x0045AF90 // PSP: GameSession::GetName() const
const char* GameSession::GetName() const
{
    return &m_name[0].m_c;
}

// FUNCTION: PMR 0x0045AFA0 // PSP: GameSession::GetLevel() const
u32 GameSession::GetLevel() const
{
    return m_level;
}

// FUNCTION: PMR 0x0045AFB0 // PSP: GameSession::GetGameType() const
u32 GameSession::GetGameType() const
{
    return m_gameType;
}

// FUNCTION: PMR 0x0045AFC0 // PSP: GameSession::GetJoinedPlayers() const
u32 GameSession::GetJoinedPlayers() const
{
    return m_joinedPlayers;
}

// FUNCTION: PMR 0x0045AFD0 // PSP: GameSession::GetMaxPlayers() const
u32 GameSession::GetMaxPlayers() const
{
    return m_maxPlayers;
}

// FUNCTION: PMR 0x0045AFE0 // PSP: GameSession::GetLatency() const
int GameSession::GetLatency() const
{
    return m_latency;
}

class NetworkProcessSlot;
// FUNCTION: PMR 0x0045B040 sym=?Connect@?$SingleSlotSignal@VNetworkProcessSlot@@@sbi@@UAE_NPAVSignalConnectionBase@2@PAVNetworkProcessSlot@@@Z // PSP: bool sbi::SingleSlotSignal<NetworkProcessSlot>::Connect(sbi::SignalConnectionBase*, NetworkProcessSlot*)
template bool sbi::SingleSlotSignal<NetworkProcessSlot>::Connect(sbi::SignalConnectionBase* c, NetworkProcessSlot* slot);
