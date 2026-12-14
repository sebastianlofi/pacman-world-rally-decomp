#ifndef LIB4AD_SBINET_HH
#define LIB4AD_SBINET_HH

#include "pmr/types.h"

struct SdkFindExchangeIn;
struct SdkPacket;
struct SdkTarget;
struct SdkFindExchangeOut;

namespace sbi {
namespace net {
struct Signal;
struct SignalConnection;
struct MessageSignal;
struct LobbySignal;
struct NetClassSignal;
struct PeerSignal;
struct ConnectionSignal;
class MessageSlot;
class LobbySlot;
class NetClassSlot;
class ConnectionSlot;
class PeerSlot;
class NetObjectUpdateSlot;
class NetObjectManagementSlot;
struct NetManaged;
struct NetworkService;
struct LobbyService;
struct ClientSet;
struct Engine;
class MessageReader;
namespace impl {
template <class I, class Slot> struct SingleSlotSignal;
struct MessageSignal;
struct LobbySignal;
struct NetClassSignal;
struct ConnectionSignal;
class MessageFormatter;
struct Message;
struct NetClass;
struct LobbyService;
struct GameSession;
struct Registration;
struct Engine;
struct Connection;
struct ConnectionContext;
namespace scert {
SdkTarget GetClientList(const ClientSet& set);
ClientSet GetClientSet(const SdkTarget& list);
} // namespace scert
} // namespace impl
} // namespace net
} // namespace sbi

struct sbi::net::Engine {
    virtual ~Engine();
};

// Owner of the active engine; destroys it in place (the engine's memory is not freed here).
struct EngineHolder {
    void* m_owner;
    sbi::net::Engine* m_engine;
    EngineHolder() : m_owner(0), m_engine(0) {}
    EngineHolder(void* owner, sbi::net::Engine* e) : m_owner(owner), m_engine(e) {}
    EngineHolder(EngineHolder& o) : m_owner(o.m_owner), m_engine(o.m_engine) { o.m_engine = 0; }
    ~EngineHolder()
    {
        if (m_engine)
            Destroy(m_engine);
    }
    void Destroy(sbi::net::Engine* e);
    EngineHolder& operator=(EngineHolder o);
    void Reset()
    {
        if (m_engine)
            Destroy(m_engine);
        m_engine = 0;
    }
};

struct sbi::net::SignalConnection {
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~SignalConnection() {}
#endif
    virtual void Track(sbi::net::Signal* signal, void* slot);
    virtual void Release();
    virtual void* GetSlot();
};
struct sbi::net::Signal {
    virtual ~Signal() {}
    virtual void Release(sbi::net::SignalConnection* connection) = 0;
};
struct sbi::net::MessageSignal {
    virtual ~MessageSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::MessageSlot* slot) = 0;
};
template <class I, class Slot> struct sbi::net::impl::SingleSlotSignal : I, sbi::net::Signal {
    sbi::net::SignalConnection* m_target;
    SingleSlotSignal() : m_target(0) {}
    ~SingleSlotSignal();
    virtual void Release(sbi::net::SignalConnection* connection)
    {
        if (m_target == connection)
            m_target = 0;
    }
    virtual bool Connect(sbi::net::SignalConnection* connection, Slot* slot)
    {
        if (m_target)
            return false;
        m_target = connection;
        connection->Track(this, slot);
        return true;
    }
    Slot* GetSlot() const { return m_target ? (Slot*)m_target->GetSlot() : 0; }
    bool HasSlot() const { return m_target && m_target->GetSlot(); }
};
struct sbi::net::impl::MessageSignal : sbi::net::impl::SingleSlotSignal<sbi::net::MessageSignal, sbi::net::MessageSlot> {
};

struct sbi::net::LobbySignal {
    virtual ~LobbySignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::LobbySlot* slot) = 0;
};
namespace sbi { namespace net { class GameSession; } }
struct sbi::net::impl::LobbySignal : sbi::net::impl::SingleSlotSignal<sbi::net::LobbySignal, sbi::net::LobbySlot> {
    inline void EmitGameSessionFound(const sbi::net::GameSession& session);
};
struct sbi::net::NetClassSignal {
    virtual ~NetClassSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::NetClassSlot* slot) = 0;
};
struct sbi::net::impl::NetClassSignal : sbi::net::impl::SingleSlotSignal<sbi::net::NetClassSignal, sbi::net::NetClassSlot> {
};

struct sbi::net::NetManaged {
    virtual ~NetManaged() {}
};

struct NetAddress {
    __w64 unsigned int m_host;   // the connection / owner (a pointer)
    u32 m_port;
};

struct sbi::net::impl::Message : sbi::net::NetManaged {
    Message(const NetAddress& addr);
    virtual ~Message();
    virtual sbi::net::MessageSignal* GetSignal() { return &m_sink; }
    virtual u32 GetID() const { return m_addr.m_port; }
    virtual int Send(char flags, sbi::net::ClientSet& clients, const char* data, unsigned int size,
                     bool reliable);
    static int Parse(int id, u32 connection, u32 unused, u32 from, u8* buf);
    NetAddress m_addr;
    sbi::net::impl::MessageSignal m_sink;
    static MessageFormatter s_formatter;
};

struct sbi::net::impl::NetClass : sbi::net::NetManaged {
    NetClass(const NetAddress& addr);
    virtual ~NetClass();
    virtual void* CreateObject(int ownership, unsigned int a, bool b, bool c, void* data,
                               const char* name);
    virtual sbi::net::impl::NetClassSignal* GetSignal() { return &m_sink; }
    virtual u32 GetType() const { return m_handle; }
    static void CreateCallback(int unused, u32 object);
    static void DestroyCallback(int unused, u32 object);
    __w64 unsigned int m_4;
    sbi::net::impl::NetClassSignal m_sink;
    u32 m_handle;
};

struct sbi::net::NetworkService {
    virtual ~NetworkService() {}
    virtual void Heartbeat() = 0;
    virtual bool OnStart(sbi::net::impl::Engine* engine) = 0;
    virtual void OnStop() = 0;
};

struct sbi::net::LobbyService : sbi::net::NetManaged, sbi::net::NetworkService {
};

struct sbi::net::impl::LobbyService : sbi::net::LobbyService {
    LobbyService();
    virtual ~LobbyService();
    static LobbyService* s_pInstance;
    virtual void Search();
    virtual void ToggleReporting(bool on) { m_140 = on; }
    virtual void SetName(const char* name);
    virtual void SetLevel(int v) { m_164 = v; }
    virtual void SetGameType(int v) { m_168 = v; }
    virtual void SetJoinedPlayers(int v) { m_16c = v; }
    virtual void SetMaxPlayers(int v) { m_170 = v; }
    virtual unsigned int SetData(const char* data, unsigned int size);
    virtual sbi::net::impl::LobbySignal* GetSignal() { return &m_sink; }
    virtual void Heartbeat() {}
    virtual bool OnStart(sbi::net::impl::Engine* engine) { return true; }
    virtual void OnStop() {}
    static void LANFindCallback(SdkPacket* pkt);
    static void LANFindExchangeCallback(const SdkFindExchangeIn* in, SdkFindExchangeOut* out);
    sbi::net::impl::LobbySignal m_sink;
    u8 m_14[0x140 - 0x14];
    bool m_140;
    char m_name[0x20];
    u32 m_164;
    u32 m_168;
    u32 m_16c;
    u32 m_170;
    u32 m_174;
    u8 m_data[200];
};

extern "C" int SdkSetHostCallback(int enable, void (*cb)(), void* arg);

extern "C" void SdkShutdown();
struct NetLocalName {
    NetLocalName();
    ~NetLocalName() { SdkShutdown(); }
    static void StartSdk();
    u8 m_0[0x10];
};

// Pending SDK operation: completion flag, result (-1 until done) and listener. Its owners keep
// a state word in front of it.
struct NetOperation;
struct NetOpListener {
    virtual void OnDone(NetOperation* op);
};
struct NetOperation {
    u8 m_done;
    int m_result;
    NetOpListener* m_listener;
    u32 m_c;
    NetOperation() : m_done(0), m_result(-1), m_listener(0), m_c(0) {}
    void Complete(int result)
    {
        m_result = result;
        m_done = 1;
        if (m_listener)
            m_listener->OnDone(this);
    }
};

struct SdkAddr {
    u32 m_0;
    u32 m_ip[4];
    u32 m_14;
};
struct NetPeerAddr {
    u8 m_bytes[0x20];
};

#endif
