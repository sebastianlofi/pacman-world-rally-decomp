#include "lib4ad/sbinet.hh"
#include "pmr/NetTrace.h"
#include "pmr/ViewSize.h"
#include <string.h>
#include <utility>

#if defined(_MSC_VER)
extern "C" void* __cdecl malloc(unsigned int size);
extern "C" void __cdecl free(void* p) throw();
#else
#include <stdlib.h>   // the C library's malloc / free
#endif
inline void* __cdecl operator new(size_t, void* where) throw() { return where; }
inline void __cdecl operator delete(void*, void*) throw() {}

unsigned int strlcpy(char* dst, const char* src, unsigned int size) throw();

template <class T> struct Deleter {
    void* m_owner;
    Deleter() {}
    Deleter(const Deleter& o) : m_owner(o.m_owner) {}
    void Destroy(T* p);
};

// FUNCTION: PMR 0x004AFE40 sym=?Destroy@?$Deleter@URegistration@impl@net@sbi@@@@QAEXPAURegistration@impl@net@sbi@@@Z // STANDIN: dead owner read (callers keep their stores)
// FUNCLET: PMR 0x004AFE82 parent=?Destroy@?$Deleter@URegistration@impl@net@sbi@@
template <class T> void Deleter<T>::Destroy(T* p)
{
    if (m_owner) {}
    try {
        p->~T();
    } catch (...) {
        throw;
    }
}

// Owner plus object, destroyed in place.
template <class T> struct Holder {
    Deleter<T> m_del;
    T* m_p;
    Holder() { m_del.m_owner = 0; m_p = 0; }
    Holder(void* owner, T* p) { m_del.m_owner = owner; m_p = p; }
    ~Holder()
    {
        if (m_p)
            m_del.Destroy(m_p);
    }
    void operator=(Holder& o)    // takes over o's object (o gets the old one)
    {
        std::swap(o.m_p, m_p);
        std::swap(o.m_del.m_owner, m_del.m_owner);
    }
    void Reset()
    {
        if (m_p)
            m_del.Destroy(m_p);
        m_p = 0;
    }
};

// In-place construction (the services the engine owns).
template <class T> T* ConstructAt(void* mem)
{
    T* p = (T*)mem;
    if (p) {
        try {
            new (p) T;
        } catch (...) {
            throw;
        }
    }
    return p;
}
// In-place construction with one constructor argument.
template <class T, class A> T* ConstructWith(const A& arg, void* mem)
{
    T* p = (T*)mem;
    if (p) {
        try {
            new (p) T(arg);
        } catch (...) {
            throw;
        }
    }
    return p;
}

struct ConstructGuard {
    void* m_p;
    ConstructGuard() : m_p(0) {}
    ~ConstructGuard() {}
};
// Holder makers: construct the object in the given memory and return it owned by that memory.
template <class T> Holder<T> MakeHolderAt(void* mem)
{
    ConstructGuard g;
    T* p = ConstructAt<T>(mem);
    return Holder<T>(mem, p);
}
template <class T, class A> Holder<T> MakeHolderWith(const A& arg, void* mem)
{
    ConstructGuard g;
    T* p = ConstructWith<T>(arg, mem);
    return Holder<T>(mem, p);
}

template <class T> struct SlotIter {
    T** m_p;
    Deleter<T> m_del;
    SlotIter(T** p, Deleter<T> d) : m_p(p), m_del(d) {}
    SlotIter(const SlotIter& o) { m_del = o.m_del; m_p = o.m_p; }
    T*& operator*() const { return *m_p; }
    SlotIter& operator++() { ++m_p; return *this; }
    bool operator!=(const SlotIter& o) const { return m_p != o.m_p; }
};

template <class T> struct SlotRef {
    T** m_slot;
    Deleter<T> m_del;
    SlotRef(T** s, Deleter<T> d) : m_slot(s), m_del(d) {}
    SlotRef(const SlotIter<T>& it) : m_slot(it.m_p), m_del(it.m_del) {}
    void Reset(T* p);
};

// FUNCTION: PMR 0x004AFF80 sym=?Reset@?$SlotRef@UConnection@impl@net@sbi@@@@QAEXPAUConnection@impl@net@sbi@@@Z
template <class T> void SlotRef<T>::Reset(T* p)
{
    if (*m_slot) {
        m_del.Destroy(*m_slot);
        *m_slot = 0;
    }
    *m_slot = p;
}

template <class T, int N> struct SlotTable {
    Deleter<T> m_del;
    T* m_slots[N];
    SlotTable(void* owner)
    {
        m_del.m_owner = owner;
        for (int i = 0; i < N; i++)
            m_slots[i] = 0;
    }
    ~SlotTable();
    SlotRef<T> FindFree();
    SlotIter<T> begin() { return SlotIter<T>(m_slots, m_del); }
    SlotIter<T> end() { return SlotIter<T>(m_slots + N, m_del); }
    SlotIter<T> find(T* p)
    {
        for (SlotIter<T> it = begin(); it != end(); ++it)
            if (*it == p)
                return it;
        return end();
    }
    T** last() { return m_slots + N; }
    bool first(T**& it) { it = m_slots; return it != m_slots + N; }
};

// FUNCTION: PMR 0x004AFFC0 sym=??1?$SlotTable@UConnection@impl@net@sbi@@$00@@QAE@XZ
template <class T, int N> SlotTable<T, N>::~SlotTable()
{
    T** end = m_slots + N;
    SlotRef<T> r(m_slots, m_del);
    for (T** p = m_slots; p != end; r.m_slot = ++p) {
        if (*p) {
            r.m_del.Destroy(*p);
            *p = 0;
        }
    }
}

// FUNCTION: PMR 0x004B0040 sym=?FindFree@?$SlotTable@UConnection@impl@net@sbi@@$00@@QAE?AU?$SlotRef@UConnection@impl@net@sbi@@@@XZ
template <class T, int N> SlotRef<T> SlotTable<T, N>::FindFree()
{
    Deleter<T> d = m_del;
    T** p = m_slots;
    T** end = m_slots + N;
    for (; p != end; p++) {
        if (*p == 0)
            return SlotRef<T>(p, d);
    }
    return SlotRef<T>(end, d);
}

template <class T> struct ListNode {
    ListNode* m_next;
    ListNode* m_prev;
    T m_value;
};
template <class T> class List {
public:
    typedef ListNode<T> Node;
    List()
    {
        m_head = (Node*)malloc(sizeof(Node));
        m_head->m_next = m_head;
        m_head->m_prev = m_head;
    }
    ~List();
    void PushBack(const T& v)
    {
        Node* head = m_head;
        Node* n = BuyNode(v);
        n->m_next = head;
        n->m_prev = head->m_prev;
        head->m_prev->m_next = n;
        head->m_prev = n;
    }
    void Remove(const T& v);
    __declspec(noinline) Node* BuyNode(const T& v);
    __declspec(noinline) void FreeNode(Node* n);
    static void Deallocate(Node* n) { free(n); }

    Node* m_head;
};

// FUNCTION: PMR 0x004AFEE0 sym=?BuyNode@?$List@PAUNetworkService@net@sbi@@@@QAEPAU?$ListNode@PAUNetworkService@net@sbi@@@@ABQAUNetworkService@net@sbi@@@Z
template <class T> ListNode<T>* List<T>::BuyNode(const T& v)
{
    Node* n = (Node*)malloc(sizeof(Node));
    new (&n->m_value) T(v);
    return n;
}

// FUNCTION: PMR 0x004AFE90 sym=?FreeNode@?$List@PAUNetworkService@net@sbi@@@@QAEXPAU?$ListNode@PAUNetworkService@net@sbi@@@@@Z
template <class T> void List<T>::FreeNode(Node* n)
{
    free(n);
}

// FUNCTION: PMR 0x004AFF00 sym=?Remove@?$List@PAUNetworkService@net@sbi@@@@QAEXABQAUNetworkService@net@sbi@@@Z
template <class T> void List<T>::Remove(const T& v)
{
    Node* head = m_head;
    Node* n = head->m_next;
    while (n != head) {
        Node* next = n->m_next;
        if (n->m_value == v) {
            Node* prev = n->m_prev;
            prev->m_next = next;
            next->m_prev = prev;
            FreeNode(n);
        }
        n = next;
    }
}

// FUNCTION: PMR 0x004AFF40 sym=??1?$List@PAUNetworkService@net@sbi@@@@QAE@XZ
template <class T> List<T>::~List()
{
    Node* n = m_head->m_next;
    while (n != m_head) {
        Node* dead = n;
        n = n->m_next;
        free(dead);
    }
    m_head->m_next = m_head;
    m_head->m_prev = m_head;
    Deallocate(m_head);
}

namespace sbi { namespace net { namespace impl { struct Session; } } }
struct sbi::net::impl::Session {
    void UpdateLatencyMetrics();
};
struct sbi::net::impl::Connection {
    Connection(u32 handle);
    virtual ~Connection();
    virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual sbi::net::impl::NetClass* GetClass(int type);
    virtual void V11();
    virtual sbi::net::impl::Message* GetMessage(int kind);
    u8 m_4[PMR_VIEW_SIZE(0x104 - 4, 0x17C)];
    u32 m_handle;
    u8 m_108[PMR_VIEW_SIZE(0x140 - 0x108, 0x6C)];
    sbi::net::impl::Session* m_session;
    u8 m_144[PMR_VIEW_SIZE(0x164 - 0x144, 0x38)];
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(sbi::net::impl::Connection, m_session) == 0x1F8 && sizeof(sbi::net::impl::Connection) == 0x238, "sbinet_connection.cpp's Connection natively");
#endif

extern "C" int SdkSessionStartup();
struct BroadcastSchedule;
struct sbi::net::impl::Registration : sbi::net::NetManaged {
    Registration(const NetAddress& addr) : m_4(addr.m_port), m_8(addr.m_host)
    {
        SdkSessionStartup();
    }
    virtual ~Registration() {}
    virtual int RegisterMember(int type, int offset, int count, const BroadcastSchedule& schedule);
    virtual int RegisterCustomMember(int type, int offset, int size, int count);
    int CreateType();
    u32 m_4;
    __w64 unsigned int m_8;   // the connection (NetAddress::m_host)
};

struct NetRegistryRequest : NetOperation {
    sbi::net::impl::Connection* m_result;
    NetRegistryRequest() : m_result(0) {}
};

struct SdkConnectResult {
    u32 m_handle;
    int m_status;
    u32 m_8[2];
    sbi::net::impl::ConnectionContext* m_host;
};

struct sbi::net::impl::ConnectionContext {
    ConnectionContext();
    ~ConnectionContext();
    void* Start();
    sbi::net::impl::Connection* Terminate(u32 handle);
    static void ConnectCallback(SdkConnectResult* r);
    u8 m_0[PMR_VIEW_SIZE(0x164, 0x238)];
    u32 m_state;
    NetRegistryRequest m_request;
    SlotTable<sbi::net::impl::Connection, 1> m_protocols;
    void* m_buffer;
};

extern "C" void SdkSessionShutdown();
extern "C" void SdkPoll();
extern "C" int SdkGetTime(u32* t);
typedef int (*EngineEventFn)(u32 protocol, u32 unused, u32 arg, u8* buf);
extern "C" int SdkRegisterCallback(u32* id, EngineEventFn cb);
struct SdkBandwidthInfo;
extern "C" int SdkGetBandwidthInfo(SdkBandwidthInfo* info);

struct SdkSessionId {
    u32 m_0;
    u32 m_4[2];
};
struct SdkSessionEvent;
struct SdkHostParams {
    u32 m_0;
    void (*m_onCreated)(SdkConnectResult* r);
    void* m_createdArg;
    u32 m_c[2];
    void (*m_onEvent)(SdkSessionEvent* e);
    void* m_eventArg;
    void (*m_onPacket)(SdkSessionEvent* e);
    void* m_packetArg;
    u32 m_24[2];
    int m_maxPlayers;
    u32 m_30[0x1D];
    u32 m_a4;
    u32 m_a8[6];
};
struct SdkJoinParams {
    u32 m_0;
    int m_maxPlayers;
    u32 m_mode;
    SdkAddr m_addr;
    char m_24[0x80];
    void (*m_onCreated)(SdkConnectResult* r);
    void* m_createdArg;
    u32 m_ac[2];
    void (*m_onEvent)(SdkSessionEvent* e);
    void* m_eventArg;
    void (*m_onPacket)(SdkSessionEvent* e);
    void* m_packetArg;
    u32 m_c4[0x28];
};
extern "C" void SdkSetLocalName(const char* name, size_t len);
extern "C" void SdkInitHostParams(SdkHostParams* p);
extern "C" int SdkHostSession(SdkHostParams* p, SdkSessionId* id);
extern "C" void SdkInitJoinParams(SdkJoinParams* p);
extern "C" int SdkJoinSession(SdkJoinParams* p, SdkSessionId* id);
void SessionEventCallback(SdkSessionEvent* e);
void SessionPacketCallback(SdkSessionEvent* e);

namespace sbi { namespace net { namespace impl {
template <int N> int ParseMessage(u32 protocol, u32 unused, u32 arg, u8* buf)
{
    return Message::Parse(N, protocol, unused, arg, buf);
}
} } }
// FUNCTION: PMR 0x004AFC60 sym=??$ParseMessage@$0A@@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFDA0 sym=??$ParseMessage@$00@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFD80 sym=??$ParseMessage@$01@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFD60 sym=??$ParseMessage@$02@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFD40 sym=??$ParseMessage@$03@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFD20 sym=??$ParseMessage@$04@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFD00 sym=??$ParseMessage@$05@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFCE0 sym=??$ParseMessage@$06@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFCC0 sym=??$ParseMessage@$07@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFCA0 sym=??$ParseMessage@$08@impl@net@sbi@@YAHIIIPAE@Z
// FUNCTION: PMR 0x004AFC80 sym=??$ParseMessage@$09@impl@net@sbi@@YAHIIIPAE@Z

// Callback table. Its constructor fills one entry more than it has: the last store lands on
// the engine's callback count, which the engine constructor then clears.
struct EngineCallbacks {
    EngineEventFn m_entries[10];
    EngineCallbacks()
    {
        m_entries[0] = sbi::net::impl::ParseMessage<0>;
        m_entries[1] = sbi::net::impl::ParseMessage<1>;
        m_entries[2] = sbi::net::impl::ParseMessage<2>;
        m_entries[3] = sbi::net::impl::ParseMessage<3>;
        m_entries[4] = sbi::net::impl::ParseMessage<4>;
        m_entries[5] = sbi::net::impl::ParseMessage<5>;
        m_entries[6] = sbi::net::impl::ParseMessage<6>;
        m_entries[7] = sbi::net::impl::ParseMessage<7>;
        m_entries[8] = sbi::net::impl::ParseMessage<8>;
        m_entries[9] = sbi::net::impl::ParseMessage<9>;
        m_entries[10] = sbi::net::impl::ParseMessage<10>;
    }
};

struct ClientMetric {
    float m_0;
    u32 m_4;
    ClientMetric& operator=(const ClientMetric& o)
    {
        m_0 = o.m_0;
        m_4 = o.m_4;
        return *this;
    }
};
struct SdkBandwidthInfo {
    ClientMetric m_metrics[4];
};

struct sbi::net::impl::Engine : sbi::net::NetManaged {
    Engine();
    virtual ~Engine();
    virtual void Heartbeat();
    virtual NetRegistryRequest* CreateHostConnection(const char* name, int maxPlayers, NetRegistryRequest* req);
    virtual NetRegistryRequest* CreateConnection(NetPeerAddr addr, int maxPlayers, NetRegistryRequest* req);
#if defined(_MSC_VER)
    virtual void Free(sbi::net::impl::Connection* r);
    virtual int Free(sbi::net::impl::Registration* r);
    virtual void Free(sbi::net::impl::LobbyService* l);
#else
    virtual void Free(sbi::net::impl::LobbyService* l);
    virtual int Free(sbi::net::impl::Registration* r);
    virtual void Free(sbi::net::impl::Connection* r);
#endif
    virtual sbi::net::impl::Registration* CreateRegistration(const char* name, unsigned int id);
    virtual int CreateMessageType();
    virtual void GetBandwidthInfo(ClientMetric& a, ClientMetric& b, ClientMetric& c, ClientMetric& d);
    virtual bool StartService(sbi::net::NetworkService* s);
    virtual void StopService(sbi::net::NetworkService* s);
    virtual sbi::net::impl::LobbyService* CreateLobbyService();
    sbi::net::impl::Connection* GetConnection(u32 handle);
    sbi::net::impl::NetClass* GetClass(int type);
    void RegisterNextCallback()
    {
        if (m_callbackCount < 10) {
            EngineEventFn cb = m_callbacks.m_entries[m_callbackCount];
            u32 id;
            if (SdkRegisterCallback(&id, cb) == 0)
                m_callbackCount++;
        }
    }
    u8 m_4[PMR_VIEW_SIZE(0x250 - 4, 0x18 + 0x258)];
    Holder<sbi::net::impl::Registration> m_session;
    Holder<sbi::net::impl::LobbyService> m_pending;
    EngineCallbacks m_callbacks;
    u32 m_callbackCount;
    sbi::net::impl::ConnectionContext m_host;
    u32 m_opState;
    NetOperation m_op;
    __w64 unsigned int m_428;
    __w64 unsigned int m_42c;
    List<sbi::net::NetworkService*> m_sessions;
    u32 m_lastTick;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (sizeof(sbi::net::impl::Engine) == PMR_SIZEOF_SbinetEngine
              && __builtin_offsetof(sbi::net::impl::Engine, m_opState) == PMR_SBINET_ENGINE_PENDING
              && __builtin_offsetof(sbi::net::impl::Engine, m_42c) == PMR_SBINET_ENGINE_PENDING + 0x28
              && sizeof(sbi::net::impl::Registration) == 0x18 && sizeof(sbi::net::impl::LobbyService) == 0x258
              && __builtin_offsetof(sbi::net::impl::Engine, m_4) % 8 == 0
              && sizeof(sbi::net::impl::Connection) <= sizeof(((sbi::net::impl::ConnectionContext*)0)->m_0)),
              "sbinet_engine.cpp: the engine's in-place registration / lobby service / connection memory and its size natively (pmr/ViewSize.h)");
#endif

// FUNCTION: PMR 0x004AF340
sbi::net::impl::ConnectionContext::ConnectionContext() : m_state(0), m_protocols(this), m_buffer(0) {}

// FUNCTION: PMR 0x004AF380
sbi::net::impl::ConnectionContext::~ConnectionContext() {}

// FUNCTION: PMR 0x004AF200
void* sbi::net::impl::ConnectionContext::Start()
{
    void* buf = 0;
    if (m_state == 0 && m_buffer == 0) {
        m_buffer = this;
        m_state = 1;
        buf = this;
    }
    return buf;
}

// FUNCTION: PMR 0x004AF390
// FUNCLET: PMR 0x004AF424 parent=?Terminate@ConnectionContext@impl@net@sbi@@
sbi::net::impl::Connection* sbi::net::impl::ConnectionContext::Terminate(u32 handle)
{
    sbi::net::impl::Connection* reg = 0;
    if (m_state == 1 && m_buffer) {
        if (handle) {
            try {
                reg = new (m_buffer) sbi::net::impl::Connection(handle);
                m_protocols.FindFree().Reset(reg);
            } catch (...) {
                throw;
            }
            m_request.m_result = reg;
            m_request.Complete(0);
        } else {
            m_request.m_result = 0;
            m_request.Complete(-1);
        }
        m_buffer = 0;
        m_state = 0;
    }
    return reg;
}

// FUNCTION: PMR 0x004AF480
void sbi::net::impl::ConnectionContext::ConnectCallback(SdkConnectResult* r)
{
    sbi::net::impl::ConnectionContext* host = r->m_host;
    if (r->m_status == 1)
        host->Terminate(r->m_handle);
    else
        host->Terminate(0);
}

// FUNCTION: PMR 0x004AF160
int sbi::net::impl::Engine::CreateMessageType()
{
    int type;
    if (m_callbackCount >= 10) {
        type = -1;
    } else {
        EngineEventFn cb = m_callbacks.m_entries[m_callbackCount];
        u32 id;
        if (SdkRegisterCallback(&id, cb) != 0)
            type = -1;
        else
            type = m_callbackCount++;
    }
    return type;
}

// FUNCTION: PMR 0x004AFB10
sbi::net::impl::Engine::Engine() : m_callbackCount(0), m_opState(0)
{
    NetTrace("SBINET: engine start\n");
    m_lastTick = 0;
    RegisterNextCallback();
}

// FUNCTION: PMR 0x004AF4A0
sbi::net::impl::Engine::~Engine()
{
    NetTrace("SBINET: engine shutdown\n");
    for (ListNode<sbi::net::NetworkService*>* n = m_sessions.m_head->m_next; n != m_sessions.m_head; n = n->m_next)
        n->m_value->OnStop();
    SdkSessionShutdown();
}

// FUNCTION: PMR 0x004AF5A0
void sbi::net::impl::Engine::Heartbeat()
{
    SdkPoll();
    if (m_opState == 2) {
        m_428 = m_42c;
        m_op.Complete(m_op.m_result);
        m_opState = 0;
        m_42c = 0;
    }
    for (ListNode<sbi::net::NetworkService*>* n = m_sessions.m_head->m_next; n != m_sessions.m_head; n = n->m_next)
        n->m_value->Heartbeat();
    u32 now;
    SdkGetTime(&now);
    if (now > m_lastTick + 2000) {
        for (SlotIter<sbi::net::impl::Connection> it = m_host.m_protocols.begin(); it != m_host.m_protocols.end(); ++it) {
            if (*it && (*it)->m_session)
                (*it)->m_session->UpdateLatencyMetrics();
        }
        m_lastTick = now;
    }
}

// FUNCTION: PMR 0x004AF680
NetRegistryRequest* sbi::net::impl::Engine::CreateHostConnection(const char* name, int maxPlayers, NetRegistryRequest* req)
{
    m_host.m_request = *req;
    void* mem = m_host.Start();
    if (!mem) {
        req->Complete(-1);
        return req;
    }
    char buf[0x20];
    strlcpy(buf, name, sizeof(buf));
    __w64 int len = strlen(buf);
    for (int i = 0; i < len; i++)
        buf[i] &= 0x7F;
    SdkSetLocalName(buf, strlen(buf));
    SdkHostParams p;
    SdkInitHostParams(&p);
    if (maxPlayers > 8)
        maxPlayers = 8;
    p.m_maxPlayers = maxPlayers;
    p.m_a4 = 1;
    p.m_onCreated = ConnectionContext::ConnectCallback;
    p.m_createdArg = &m_host;
    p.m_onEvent = SessionEventCallback;
    p.m_eventArg = mem;
    p.m_onPacket = SessionPacketCallback;
    p.m_packetArg = mem;
    SdkSessionId id;
    if (SdkHostSession(&p, &id) != 0 && id.m_0 != 0)
        m_host.Terminate(0);
    return &m_host.m_request;
}

// FUNCTION: PMR 0x004AF820
NetRegistryRequest* sbi::net::impl::Engine::CreateConnection(NetPeerAddr addr, int maxPlayers, NetRegistryRequest* req)
{
    m_host.m_request = *req;
    void* mem = m_host.Start();
    if (!mem) {
        req->Complete(-1);
        return req;
    }
    SdkJoinParams p;
    SdkInitJoinParams(&p);
    if (maxPlayers > 8)
        maxPlayers = 8;
    p.m_maxPlayers = maxPlayers;
    p.m_mode = 2;
    p.m_addr = *(SdkAddr*)&addr;
    p.m_onCreated = ConnectionContext::ConnectCallback;
    p.m_createdArg = &m_host;
    p.m_onEvent = SessionEventCallback;
    p.m_eventArg = mem;
    p.m_onPacket = SessionPacketCallback;
    p.m_packetArg = mem;
    SdkSessionId id;
    if (SdkJoinSession(&p, &id) != 0)
        m_host.Terminate(0);
    return &m_host.m_request;
}

// FUNCTION: PMR 0x004AF9A0 // STANDIN: SlotIter copy constructor written out, deleter copied before the slot
void sbi::net::impl::Engine::Free(sbi::net::impl::Connection* r)
{
    SlotRef<sbi::net::impl::Connection> ref(m_host.m_protocols.find(r));
    sbi::net::impl::Connection** slot = ref.m_slot;
    if (slot != m_host.m_protocols.end().m_p && *slot) {
        ref.m_del.Destroy(*slot);
        *slot = 0;
    } else {
        NetTrace("SBINET: attempted to free invalid connection\n");
    }
}

// FUNCTION: PMR 0x004AFA40
sbi::net::impl::Registration* sbi::net::impl::Engine::CreateRegistration(const char* name, unsigned int id)
{
    NetAddress addr;
    addr.m_host = (__w64 unsigned int)name;
    addr.m_port = id;
    {
        Holder<sbi::net::impl::Registration> h = MakeHolderWith<sbi::net::impl::Registration>(addr, m_4);
        m_session = h;
    }
    return m_session.m_p;
}

// FUNCTION: PMR 0x004AF230
int sbi::net::impl::Engine::Free(sbi::net::impl::Registration* reg)
{
    int r = -1;
    if (reg == m_session.m_p) {
        r = m_session.m_p->CreateType();
        m_session.Reset();
    } else {
        NetTrace("SBINET: attempted to free invalid registration\n");
    }
    return r;
}

// FUNCTION: PMR 0x004AFA00
bool sbi::net::impl::Engine::StartService(sbi::net::NetworkService* s)
{
    if (s->OnStart(this)) {
        m_sessions.PushBack(s);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x004AF270
void sbi::net::impl::Engine::StopService(sbi::net::NetworkService* s)
{
    s->OnStop();
    m_sessions.Remove(s);
}

// FUNCTION: PMR 0x004AFAB0
sbi::net::impl::LobbyService* sbi::net::impl::Engine::CreateLobbyService()
{
    {
        Holder<sbi::net::impl::LobbyService> h = MakeHolderAt<sbi::net::impl::LobbyService>(m_4 + PMR_VIEW_SIZE(0xC, 0x18));   // after the registration
        m_pending = h;
    }
    return m_pending.m_p;
}

// FUNCTION: PMR 0x004AF290
void sbi::net::impl::Engine::Free(sbi::net::impl::LobbyService* l)
{
    if (m_pending.m_p == l)
        m_pending.Reset();
    else
        NetTrace("SBINET: attempted to free invalid lobby pointer\n");
}

// FUNCTION: PMR 0x004AF1A0
void sbi::net::impl::Engine::GetBandwidthInfo(ClientMetric& a, ClientMetric& b, ClientMetric& c, ClientMetric& d)
{
    SdkBandwidthInfo info;
    SdkGetBandwidthInfo(&info);
    a = info.m_metrics[0];
    c = info.m_metrics[2];
    b = info.m_metrics[1];
    d = info.m_metrics[3];
}

// FUNCTION: PMR 0x004AF2C0
sbi::net::impl::Connection* sbi::net::impl::Engine::GetConnection(u32 handle)
{
    Connection** p;
    if (m_host.m_protocols.first(p)) {
        Connection** end = m_host.m_protocols.last();
        do {
            if ((*p)->m_handle == handle)
                return *p;
            ++p;
        } while (p != end);
    }
    return 0;
}

// FUNCTION: PMR 0x004AF300
sbi::net::impl::NetClass* sbi::net::impl::Engine::GetClass(int type)
{
    NetClass* r = 0;
    Connection** p;
    if (m_host.m_protocols.first(p)) {
        Connection** end = m_host.m_protocols.last();
        do {
            r = (*p)->GetClass(type);
            if (r)
                break;
            ++p;
        } while (p != end);
    }
    return r;
}

// FUNCTION: PMR 0x004B00B0 sym=??_GEngine@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AFDC0 sym=??_GRegistration@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AFDE0 sym=??$ConstructAt@ULobbyService@impl@net@sbi@@@@YAPAULobbyService@impl@net@sbi@@PAX@Z
// FUNCLET: PMR 0x004AFE33 parent=??$ConstructAt@ULobbyService@impl@net@sbi@@
// FUNCTION: PMR 0x004AFEA0 sym=??$ConstructWith@URegistration@impl@net@sbi@@UNetAddress@@@@YAPAURegistration@impl@net@sbi@@ABUNetAddress@@PAX@Z
// FUNCTION: PMR 0x004B0080 sym=??$MakeHolderAt@ULobbyService@impl@net@sbi@@@@YA?AU?$Holder@ULobbyService@impl@net@sbi@@@@PAX@Z
// FUNCTION: PMR 0x004B0010 sym=??$MakeHolderWith@URegistration@impl@net@sbi@@UNetAddress@@@@YA?AU?$Holder@URegistration@impl@net@sbi@@@@ABUNetAddress@@PAX@Z
// FUNCTION: PMR 0x004AFED0 sym=??1?$Holder@URegistration@impl@net@sbi@@@@QAE@XZ
