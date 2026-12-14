#include "lib4ad/sbinet_object.hh"
#include "pmr/VSlots.h"
#include "pmr/ViewSize.h"
#include <new>
#include <utility>
#include <string.h>
#include "pmr/NetTrace.h"

#if defined(_MSC_VER)
extern "C" void* __cdecl malloc(unsigned int size);
extern "C" void __cdecl free(void* p) throw();
#else
#include <stdlib.h>
#endif

struct SdkCloseParams {
    u32 m_handle;
    u32 m_4;
    void (*m_callback)();
    u32 m_c;
};
extern "C" int SdkInitCloseParams(SdkCloseParams* p);
extern "C" int SdkClose(SdkCloseParams* p);
void SdkNoCallback();

struct SdkHandle {
    u32 m_handle;
    bool m_open;
    SdkHandle() : m_open(false) {}
    ~SdkHandle();
    void Close(u32 handle);
    void Reset(u32 handle);
};

static __forceinline void CloseSdkHandle(u32 handle)
{
    NetTrace("SBINET: connection 0x%x has closed\n", handle);
    SdkCloseParams p;
    SdkInitCloseParams(&p);
    p.m_handle = handle;
    p.m_callback = SdkNoCallback;
    SdkClose(&p);
}

inline void SdkHandle::Reset(u32 handle)
{
    u32 old = handle;
    bool wasOpen = true;
    std::swap(wasOpen, m_open);
    std::swap(old, m_handle);
    if (wasOpen)
        CloseSdkHandle(old);
}

// FUNCTION: PMR 0x004B10B0
void SdkNoCallback()
{
}

// FUNCTION: PMR 0x004B10C0
void SdkHandle::Close(u32 handle)
{
    CloseSdkHandle(handle);
}

// FUNCTION: PMR 0x004B1F90
SdkHandle::~SdkHandle()
{
    if (m_open)
        CloseSdkHandle(m_handle);
}

struct NetHandler;
struct NetHandlerTarget {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1();
    virtual void Unregister(NetHandler* h);
};
struct NetHandlerSource {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
    virtual NetHandlerTarget* GetTarget();
};
struct NetHandlerRoute {
    u8 m_0[PMR_VIEW_SIZE(8, 0x10)];
    NetHandlerSource* m_source;
    NetHandlerTarget* GetTarget() { return m_source ? m_source->GetTarget() : 0; }
    void Unregister(NetHandler* h)
    {
        if (GetTarget())
            GetTarget()->Unregister(h);
    }
};
struct NetHandlerOwner {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1();
    virtual NetHandlerRoute* GetRoute();
};
struct NetHandler {
    virtual ~NetHandler();
    virtual void V1();
    virtual u32 GetAddressId();
    virtual u32 GetSessionId();
    virtual void V4(); virtual void V5();
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual NetHandlerOwner* GetOwner();
};

// Destroys and frees a heap object; frees it as well when the destructor throws.
template <class T> struct HeapDeleter {
    void Destroy(T* p);
};

// FUNCTION: PMR 0x004B1CB0 sym=?Destroy@?$HeapDeleter@UNetHandler@@@@QAEXPAUNetHandler@@@Z
// FUNCLET: PMR 0x004B1CFD parent=?Destroy@?$HeapDeleter@UNetHandler@@
template <class T> void HeapDeleter<T>::Destroy(T* p)
{
    try {
        p->~T();
    } catch (...) {
        free(p);
        throw;
    }
    free(p);
}

template <class T> struct HeapRef {
    T** m_slot;
    HeapDeleter<T> m_del;
    HeapRef(T** s) : m_slot(s) {}
    void Release()
    {
        if (*m_slot) {
            m_del.Destroy(*m_slot);
            *m_slot = 0;
        }
    }
    T*& Slot() { return *m_slot; }
    template <class P> void Take(P& p)
    {
        if (*m_slot) {
            m_del.Destroy(*m_slot);
            Slot() = 0;
        }
        T* v = p.Release();
        T** s = m_slot;
        *s = v;
    }
};

template <class T> struct HeapPtr : HeapDeleter<T> {
    T* m_p;
    HeapPtr(T* p) : m_p(p) {}
    ~HeapPtr()
    {
        if (m_p)
            this->Destroy(m_p);
    }
    T* Get() const { return m_p; }
    T* Release()
    {
        T* p = m_p;
        m_p = 0;
        return p;
    }
};
// FUNCTION: PMR 0x004B1FE0 sym=??1?$HeapPtr@UNetHandler@@@@QAE@XZ

struct HandlerFactory {
    HandlerFactory() {}
    HandlerFactory(const HandlerFactory&) {}
    ~HandlerFactory() {}
};

struct HandlerSource {
    HandlerFactory Copy() const { return HandlerFactory(); }
};
// FUNCTION: PMR 0x004B1CA0 sym=?Copy@HandlerSource@@QBE?AUHandlerFactory@@XZ

template <class T> struct SListNode {
    T* m_value;
    SListNode* m_next;
    SListNode() : m_value(0), m_next(0) {}
};

template <class T> struct SList {
    u32 m_0;
    SListNode<T>* m_first;
    SListNode<T>* m_last;

    SList() : m_first(0), m_last(0) {}
    __forceinline ~SList()
    {
        ReleaseAll();
        SListNode<T>* n = m_first;
        SListNode<T>* dead;
        while ((dead = n) != 0) {
            n = n->m_next;
            FreeNode(dead);
        }
        m_last = 0;
        m_first = 0;
    }
    void ReleaseAll()
    {
        for (SListNode<T>* n = m_first; n; n = n->m_next) {
            HeapRef<T> r(&n->m_value);
            r.Release();
        }
    }
    void FreeNode(SListNode<T>* n);

    __forceinline SListNode<T>* Find(T* v)
    {
        SListNode<T>* n;
        for (n = m_first; n; n = n->m_next) {
            if (n->m_value == v)
                break;
        }
        return n;
    }
    // Destroys the handler v but keeps its (now empty) node.
    __forceinline void Release(T* v)
    {
        SListNode<T>* n = Find(v);
        if (n) {
            HeapRef<T> r(&n->m_value);
            r.Release();
        }
    }
    __forceinline SListNode<T>* FindFree()
    {
        SListNode<T>* n;
        for (n = m_first; n; n = n->m_next) {
            if (n->m_value == 0)
                break;
        }
        return n;
    }
    HeapRef<T> Append(SListNode<T>* added)
    {
        if (added) {
            if (m_first == 0) {
                m_first = added;
                m_last = added;
                return HeapRef<T>(&added->m_value);
            }
            m_last->m_next = added;
            m_last = added;
        }
        return HeapRef<T>(&added->m_value);
    }
    SListNode<T>* NewNode();
    HeapRef<T> Acquire();           // a free node or a new one at the end
};
// FUNCTION: PMR 0x004B2100 sym=??1?$SList@UNetHandler@@@@QAE@XZ
// FUNCTION: PMR 0x004B2020 sym=?ReleaseAll@?$SList@UNetHandler@@@@QAEXXZ

// FUNCTION: PMR 0x004B1FF0 sym=?NewNode@?$SList@UNetHandler@@@@QAEPAU?$SListNode@UNetHandler@@@@XZ
template <class T> SListNode<T>* SList<T>::NewNode()
{
    SListNode<T>* n = (SListNode<T>*)malloc(sizeof(SListNode<T>));
    if (n) {
        try {
            new (n) SListNode<T>();
        } catch (...) {
            free(n);
            throw;
        }
    }
    return n;
}

// FUNCTION: PMR 0x004B2090 sym=?Acquire@?$SList@UNetHandler@@@@QAE?AU?$HeapRef@UNetHandler@@@@XZ
template <class T> HeapRef<T> SList<T>::Acquire()
{
    SListNode<T>* n = FindFree();
    if (n)
        return HeapRef<T>(&n->m_value);
    return Append(NewNode());
}

template struct HeapDeleter<NetHandler>;
template struct SList<NetHandler>;

struct sbi::net::ConnectionSignal {
    virtual ~ConnectionSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::ConnectionSlot* slot) = 0;
};

template <> sbi::net::impl::SingleSlotSignal<sbi::net::ConnectionSignal, sbi::net::ConnectionSlot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}

struct sbi::net::impl::ConnectionSignal : sbi::net::impl::SingleSlotSignal<sbi::net::ConnectionSignal, sbi::net::ConnectionSlot> {
};
// FUNCTION: PMR 0x004B1C00 sym=??1?$SingleSlotSignal@UConnectionSignal@net@sbi@@VConnectionSlot@23@@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B1080 sym=??1ConnectionSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B1090 sym=??_GConnectionSignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B1C60 sym=??_G?$SingleSlotSignal@UConnectionSignal@net@sbi@@VConnectionSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B1C80 sym=??_E?$SingleSlotSignal@UConnectionSignal@net@sbi@@VConnectionSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B1F60 sym=??_EConnectionSignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B1C90 sym=??1ConnectionSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B1F70 sym=??_GConnectionSignal@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B1BF0 sym=??1NetManaged@net@sbi@@UAE@XZ

struct SdkCreateParams {
    void (*m_callback)(NetObjectFilterData* data);
    u32 m_4;
};
extern "C" int SdkInitCreateParams(SdkCreateParams* p);
struct SdkId {
    u32 m_0;
    u32 m_4;
};
extern "C" int SdkCreate(SdkCreateParams* p, SdkId* id);

template <class T> struct Deleter {
    void* m_owner;
    void Destroy(T* p);
};

struct NetRegistryEntry {
    virtual ~NetRegistryEntry();
};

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
};
// FUNCTION: PMR 0x004B1FD0 sym=??1?$Holder@UNetRegistryEntry@@@@QAE@XZ

struct NetRegistryStorage {
#if defined(_MSC_VER)
    u8 m_bytes[0x100 - 4];
#else
    alignas(sbi::net::impl::Session) u8 m_bytes[sizeof(sbi::net::impl::Session) > 0x100 - 4 ? sizeof(sbi::net::impl::Session) : 0x100 - 4];
#endif
};

namespace sbi { namespace net {
struct Session;
struct NetClass;
struct Message;
struct NetObject;
struct SessionToken {
    NetOperation m_op;
    NetRegistryEntry* m_result;
};
} }

struct sbi::net::impl::Connection : sbi::net::NetManaged, NetRegistryStorage {
    Connection(u32 handle);
    virtual ~Connection();
    virtual u32 GetTime();
    virtual int GetSelf() const;
    virtual sbi::net::ClientSet GetClientSet() const;
    virtual sbi::net::SessionToken* CreateSession(const char* name, sbi::net::SessionToken& token);
#if defined(_MSC_VER)
    virtual void Free(sbi::net::Session* session);
    virtual void Free(sbi::net::NetClass* c);
    virtual void Free(sbi::net::Message* m);
    virtual void Free(sbi::net::NetObject* o);
#else
    virtual void Free(sbi::net::NetObject* o);
    virtual void Free(sbi::net::Message* m);
    virtual void Free(sbi::net::NetClass* c);
    virtual void Free(sbi::net::Session* session);
#endif
    virtual NetHandler* CreateClass(int id);
    virtual NetHandler* GetClass(int id);
    virtual NetHandler* CreateMessage(int id);
    virtual NetHandler* GetMessage(int id);
    virtual int GetBufferStatus(unsigned int& a, unsigned int& b, unsigned int& c, unsigned int& d);
    virtual sbi::net::impl::NetObject* GetObject(int id);
    virtual sbi::net::ConnectionSignal* GetSignal();
    HandlerSource m_factory0;
    HandlerSource m_factoryA;
    HandlerSource m_factoryB;
    HandlerSource m_factoryC;
    SdkHandle m_handle;
    sbi::net::impl::ConnectionSignal m_sink;
    SList<NetHandler> m_listA;
    SList<NetHandler> m_listB;
    SList<NetHandler> m_listC;
    Holder<NetRegistryEntry> m_entry;
    u32 m_opState;
    sbi::net::SessionToken m_request;
    sbi::net::impl::Connection* m_self;
    u32 m_sdk;

    NetHandler* CreateObject(sbi::net::impl::NetClass* c, int id);
};
#if !defined(_MSC_VER)
static_assert(sizeof(NetRegistryStorage) >= sizeof(sbi::net::impl::Session) && alignof(NetRegistryStorage) >= alignof(sbi::net::impl::Session),
              "NetRegistryStorage holds sbi::net::impl::Session natively");
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(sbi::net::impl::Connection, m_handle) == 0x184
              && __builtin_offsetof(sbi::net::impl::Connection, m_entry) + sizeof(void*) == 0x1F8 && sizeof(sbi::net::impl::Connection) == 0x238),
              "sbi::net::impl::Connection natively: update sbinet_session.cpp's / sbinet_engine.cpp's views");
#endif

// FUNCTION: PMR 0x004B1900
sbi::net::impl::Connection::Connection(u32 handle) : m_opState(0)
{
    m_handle.Reset(handle);
    SdkCreateParams p;
    SdkInitCreateParams(&p);
    p.m_callback = sbi::net::impl::NetObject::FilterCallback;
    SdkId id;
    SdkCreate(&p, &id);
    m_sdk = id.m_0;
    NetTrace("SBINET: connection 0x%x has opened\n", this);
}

// FUNCTION: PMR 0x004B1350
sbi::net::impl::Connection::~Connection()
{
    for (SListNode<NetHandler>* n = m_listC.m_first; n; n = n->m_next) {
        if (n->m_value)
            n->m_value->GetOwner()->GetRoute()->Unregister(n->m_value);
    }
}

struct NetRegistryRequest {
    u32 m_state;
    NetOperation m_op;
    NetRegistryEntry* m_result;
    sbi::net::impl::Connection* m_registry;
    void Finish(int result);
};

// FUNCTION: PMR 0x004B1120
void NetRegistryRequest::Finish(int result)
{
    m_state = 0;
    m_op.Complete(result);
}

struct Object435E30 {
    Object435E30();
    u32 m_data[4];
};
struct Pair4B11F0 {
    u32 m_0;
    Object435E30 m_4;
    Pair4B11F0() : m_0(0) {}
};

// FUNCTION: PMR 0x004B11F0 sym=??0Pair4B11F0@@QAE@XZ
Pair4B11F0* MakePair4B11F0(void* p)
{
    return new (p) Pair4B11F0;
}

struct SdkRegistryResult {
    int m_error;
    NetRegistryRequest* m_request;
};
template <class T> Holder<T> MakeRegistryEntry(sbi::net::impl::Connection* const& owner, NetRegistryStorage* mem);

// FUNCTION: PMR 0x004B1A10
void OnRegistryEntryCreated(SdkRegistryResult* r)
{
    NetRegistryRequest* req = r->m_request;
    {
        Holder<NetRegistryEntry> entry = MakeRegistryEntry<NetRegistryEntry>(req->m_registry, req->m_registry);
        req->m_registry->m_entry = entry;
    }
    req->m_result = req->m_registry->m_entry.m_p;
    req->Finish(r->m_error != 0 ? -1 : 0);
}

struct EventFactory {                   // the same factory rebound to one event type
    EventFactory() {}
    EventFactory(const EventFactory&) {}
    ~EventFactory() {}
};
struct EventAllocator {                 // what NewObject allocates with
    EventAllocator() {}
    EventAllocator(const EventAllocator&) {}
    EventAllocator(const EventFactory&) {}
    ~EventAllocator() {}
};

// FUNCTION: PMR 0x004B2010 sym=??$Rebind@UNetHandler@@@@YA?AUEventFactory@@UHandlerFactory@@@Z
template <class T> EventFactory Rebind(HandlerFactory f)
{
    return EventFactory();
}

NetHandler* NewAddressEvent(const NetAddress& a, EventAllocator alloc);
NetHandler* NewSessionEvent(const NetAddress& a, EventAllocator alloc);

// Allocates and constructs a T; frees the memory again if the constructor throws.
template <class T, class A> T* NewObject(const A& arg)
{
    T* p = (T*)malloc(sizeof(T));
    if (p) {
        try {
            new (p) T(arg);
        } catch (...) {
            free(p);
            throw;
        }
    }
    return p;
}

// FUNCTION: PMR 0x004B1D70 sym=??$NewObject@UMessage@impl@net@sbi@@UNetAddress@@@@YAPAUMessage@impl@net@sbi@@ABUNetAddress@@@Z
// FUNCLET: PMR 0x004B1DD0 parent=??$NewObject@UMessage@impl@net@sbi@@
template sbi::net::impl::Message* NewObject<sbi::net::impl::Message, NetAddress>(const NetAddress&);

// FUNCTION: PMR 0x004B1DF0 sym=??$NewObject@UNetClass@impl@net@sbi@@UNetAddress@@@@YAPAUNetClass@impl@net@sbi@@ABUNetAddress@@@Z
// FUNCLET: PMR 0x004B1E50 parent=??$NewObject@UNetClass@impl@net@sbi@@
template sbi::net::impl::NetClass* NewObject<sbi::net::impl::NetClass, NetAddress>(const NetAddress&);

struct NetConnectParams {
    __w64 unsigned int m_0;
    __w64 unsigned int m_4;
    u32 m_8;
};

struct NetConnectEvent {
    NetConnectEvent(const NetConnectParams& p);
    u8 m_0[sizeof(sbi::net::impl::NetObject)];
};
NetHandler* NewConnectEvent(const NetConnectParams& p, EventAllocator alloc);

// FUNCTION: PMR 0x004B1E70 sym=??$NewObject@UNetConnectEvent@@UNetConnectParams@@@@YAPAUNetConnectEvent@@ABUNetConnectParams@@@Z
// FUNCLET: PMR 0x004B1ED0 parent=??$NewObject@UNetConnectEvent@@
template NetConnectEvent* NewObject<NetConnectEvent, NetConnectParams>(const NetConnectParams&);

struct RegistryAddress : NetAddress {
    RegistryAddress(void* owner, u32 id)
    {
        m_host = (__w64 unsigned int)owner;
        m_port = id;
    }
};
struct RegistryConnectParams : NetConnectParams {
    RegistryConnectParams(void* owner, __w64 unsigned int a, u32 b)
    {
        m_0 = (__w64 unsigned int)owner;
        m_4 = a;
        m_8 = b;
    }
};

HeapPtr<NetHandler> MakeAddressHandler(const NetAddress& a, HandlerFactory f);
HeapPtr<NetHandler> MakeConnectHandler(const NetConnectParams& p, HandlerFactory f);
HeapPtr<NetHandler> MakeSessionHandler(const NetAddress& a, HandlerFactory f);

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

struct NetPeer {
    NetPeer(__w64 unsigned int id);
    u8 m_0[0x50];
};

// FUNCTION: PMR 0x004B1EF0 sym=??$ConstructWith@UNetPeer@@I@@YAPAUNetPeer@@ABIPAX@Z
// FUNCLET: PMR 0x004B1F49 parent=??$ConstructWith@UNetPeer@@
template NetPeer* ConstructWith<NetPeer, u32>(const u32&, void*);

struct NetSessionTarget {
    virtual void V0(); PMR_VDTOR_2ND
    virtual void OnEvent(u32 arg);
    virtual void OnPacket(u32 arg);
};
template <class T> struct NetEventSource {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
    virtual T* GetTarget();
};
template <class T> struct NetEventRoute {
    u8 m_0[PMR_VIEW_SIZE(8, 0x10)];
    NetEventSource<T>* m_source;
    T* GetTarget() { return m_source ? m_source->GetTarget() : 0; }
};
template <class T> struct NetRoutedObject {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual NetEventRoute<T>* GetRoute();
};
typedef NetRoutedObject<NetSessionTarget> NetSessionObject;
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(NetEventRoute<NetSessionTarget>, m_source) == __builtin_offsetof(sbi::net::impl::ConnectionSignal, m_target)
              && __builtin_offsetof(NetHandlerRoute, m_source) == __builtin_offsetof(sbi::net::impl::ConnectionSignal, m_target),
              "the route views differ from SingleSlotSignal natively");
#pragma clang diagnostic pop
#endif

struct SdkSessionEvent {
    u32 m_kind;
    u32 m_arg;
    u8 m_8[0xC];
    NetSessionObject* m_owner;
};

// FUNCTION: PMR 0x004B1150
void SessionEventCallback(SdkSessionEvent* e)
{
    NetSessionObject* o = e->m_owner;
    u32 arg = e->m_arg;
    NetEventRoute<NetSessionTarget>* r = o->GetRoute();
    if (r->GetTarget())
        r->GetTarget()->OnEvent(arg);
}

// FUNCTION: PMR 0x004B11A0
void SessionPacketCallback(SdkSessionEvent* e)
{
    NetSessionObject* o = e->m_owner;
    u32 arg = e->m_arg;
    NetEventRoute<NetSessionTarget>* r = o->GetRoute();
    if (r->GetTarget())
        r->GetTarget()->OnPacket(arg);
}

extern "C" int SdkGetSessionInfo4E74F0(u32 handle, SdkTarget* list);
extern "C" int SdkSend4E2A30(u32 handle, unsigned int* a, unsigned int* b, unsigned int* c, unsigned int* d);
extern "C" void SdkGetLocalId4E2CE0(u32 handle, u32* time);
extern "C" int SdkGetHostId4E2C80(u32* index, u32 handle);

struct SdkTarget { int m_kind; u32 m_group[10]; };
struct sbi::net::ClientSet {
    u32 m_valid, m_mask;
    ClientSet() {}
    ClientSet(u32 valid, u32 bits) : m_valid(valid), m_mask(bits) {}
};

// FUNCTION: PMR 0x004B2200
u32 sbi::net::impl::Connection::GetTime()
{
    u32 time;
    SdkGetLocalId4E2CE0(m_handle.m_handle, &time);
    return time;
}

// FUNCTION: PMR 0x004B2220
int sbi::net::impl::Connection::GetSelf() const
{
    u32 index;
    if (SdkGetHostId4E2C80(&index, m_handle.m_handle) == 0)
        return index;
    return -1;
}

// FUNCTION: PMR 0x004B1210
sbi::net::ClientSet sbi::net::impl::Connection::GetClientSet() const
{
    sbi::net::ClientSet none(1, 0);
    SdkTarget list;
    if (SdkGetSessionInfo4E74F0(m_handle.m_handle, &list) == 0)
        return sbi::net::impl::scert::GetClientSet(list);
    return none;
}

// FUNCTION: PMR 0x004B1760
NetHandler* sbi::net::impl::Connection::GetClass(int id)
{
    for (SListNode<NetHandler>* n = m_listB.m_first; n; n = n->m_next)
        if (id == n->m_value->GetSessionId())
            return n->m_value;
    return 0;
}

// FUNCTION: PMR 0x004B1320
NetHandler* sbi::net::impl::Connection::GetMessage(int id)
{
    for (SListNode<NetHandler>* n = m_listA.m_first; n; n = n->m_next)
        if (n->m_value->GetAddressId() == id)
            return n->m_value;
    return 0;
}

// FUNCTION: PMR 0x004B1270
int sbi::net::impl::Connection::GetBufferStatus(unsigned int& a, unsigned int& b, unsigned int& c, unsigned int& d)
{
    return SdkSend4E2A30(m_handle.m_handle, &a, &b, &c, &d);
}

// FUNCTION: PMR 0x004B10F0
sbi::net::impl::NetObject* sbi::net::impl::Connection::GetObject(int id)
{
    sbi::net::impl::NetObject* o = sbi::net::impl::NetObject::GetObject(id);
    if (o && o->GetConnection() != this)
        return 0;
    return o;
}

// FUNCTION: PMR 0x004B21F0
sbi::net::ConnectionSignal* sbi::net::impl::Connection::GetSignal() { return &m_sink; }

struct SdkRegistryEvent {
    u32 m_kind;
    u32 m_4;
    u32 m_peer;
    sbi::net::impl::Connection* m_registry;
};

// FUNCTION: PMR 0x004B12A0
void RegistryEventCallback(SdkRegistryEvent* e)
{
    sbi::net::impl::Session* peers = (sbi::net::impl::Session*)e->m_registry->m_entry.m_p;
    if (peers) {
        if (e->m_kind == 0)
            peers->AddPeer(e->m_peer, false);
        else if (e->m_kind == 1)
            peers->RemovePeer(e->m_peer);
    }
}

struct SdkRegistryPacket;
struct SdkEntryParams {
    u32 m_0;
    u32 m_handle;
    char m_name[12];
    u32 m_timeout;
    u32 m_18;
    u32 m_mode;
    void (*m_onCreated)(SdkRegistryResult* r);
    void* m_createdArg;
    void (*m_onEvent)(SdkRegistryEvent* e);
    void* m_eventArg;
    u32 m_30[2];
    void (*m_onPacket)(NetTypeOwnershipUpdateData* p);
    u32 m_3c[3];
};
struct SdkEntryId {
    u32 m_0;
    u32 m_4;
};
unsigned int strlcpy(char* dst, const char* src, unsigned int size) throw();
extern "C" int SdkInitEntryParams(SdkEntryParams* p);
extern "C" int SdkCreateEntry(SdkEntryParams* p, SdkEntryId* id);

// FUNCTION: PMR 0x004B1AB0
sbi::net::SessionToken* sbi::net::impl::Connection::CreateSession(const char* name, sbi::net::SessionToken& token)
{
    if (m_opState != 0 || m_entry.m_p != 0) {
        NetTrace("SBINET: CreateSession called while a session already exists"
                 "or is being created\n");
        token.m_op.Complete(-1);
        return &token;
    }
    m_request = token;
    m_self = this;
    SdkEntryParams p;
    SdkInitEntryParams(&p);
    p.m_handle = m_handle.m_handle;
    strlcpy(p.m_name, name, sizeof(p.m_name));
    p.m_timeout = 100;
    p.m_onCreated = OnRegistryEntryCreated;
    p.m_createdArg = &m_opState;
    p.m_onPacket = sbi::net::impl::NetObject::OwnershipChangeCallback;
    m_opState = 1;
    p.m_mode = 2;
    p.m_onEvent = RegistryEventCallback;
    p.m_eventArg = this;
    SdkEntryId id;
    if (SdkCreateEntry(&p, &id) != 0) {
        token.m_op.Complete(-1);
        return &token;
    }
    return &m_request;
}

// FUNCTION: PMR 0x004B12E0
void sbi::net::impl::Connection::Free(sbi::net::Session* session)
{
    if ((NetRegistryEntry*)session == m_entry.m_p) {
        Holder<NetRegistryEntry> old = m_entry;     // destroys the entry at the end of the block
        m_entry.m_p = 0;
    } else {
        NetTrace("SBINET: attempted to free invalid session\n");
    }
}

// FUNCTION: PMR 0x004B1570
NetHandler* sbi::net::impl::Connection::CreateMessage(int id)
{
    HeapPtr<NetHandler> h = MakeAddressHandler(RegistryAddress(this, id), m_factoryA.Copy());
    NetHandler* r = h.Get();
    m_listA.Acquire().Take(h);
    return r;
}

// FUNCTION: PMR 0x004B1640
void sbi::net::impl::Connection::Free(sbi::net::Message* m)
{
    SListNode<NetHandler>* n = m_listA.Find((NetHandler*)m);
    if (n) {
        HeapRef<NetHandler> r(&n->m_value);
        r.Release();
    } else {
        NetTrace("SBINET: attempted to free invalid message\n");
    }
}

// FUNCTION: PMR 0x004B1690
NetHandler* sbi::net::impl::Connection::CreateClass(int id)
{
    NetHandler* r = 0;
    if (id != -1) {
        HeapPtr<NetHandler> h = MakeSessionHandler(RegistryAddress(this, id), m_factoryB.Copy());
        r = h.Get();
        m_listB.Acquire().Take(h);
    }
    return r;
}

// FUNCTION: PMR 0x004B1790
void sbi::net::impl::Connection::Free(sbi::net::NetClass* c)
{
    SListNode<NetHandler>* n = m_listB.Find((NetHandler*)c);
    if (n) {
        HeapRef<NetHandler> r(&n->m_value);
        r.Release();
    } else {
        NetTrace("SBINET: attempted to free an invalid class\n");
    }
}

// FUNCTION: PMR 0x004B17E0
NetHandler* sbi::net::impl::Connection::CreateObject(sbi::net::impl::NetClass* c, int id)
{
    HeapPtr<NetHandler> h = MakeConnectHandler(RegistryConnectParams(this, (__w64 unsigned int)c, id), m_factoryC.Copy());
    NetHandler* r = h.Get();
    NetTrace("SBINET: adopting scert object %i,  sbinet object 0x%x\n", id, r);
    m_listC.Acquire().Take(h);
    return r;
}

// FUNCTION: PMR 0x004B18B0
void sbi::net::impl::Connection::Free(sbi::net::NetObject* o)
{
    SListNode<NetHandler>* n = m_listC.Find((NetHandler*)o);
    if (n) {
        NetTrace("SBINET: freeing object 0x%x\n", o);
        HeapRef<NetHandler> r(&n->m_value);
        r.Release();
    } else {
        NetTrace("SBINET: attempted to free invalid object 0x%x\n", o);
    }
}

struct ConstructGuard {
    void* m_p;
    ConstructGuard() : m_p(0) {}
    ~ConstructGuard() {}
};

// FUNCTION: PMR 0x004B2060 sym=??$MakeRegistryEntry@UNetRegistryEntry@@@@YA?AU?$Holder@UNetRegistryEntry@@@@ABQAUConnection@impl@net@sbi@@PAUNetRegistryStorage@@@Z
template <class T> Holder<T> MakeRegistryEntry(sbi::net::impl::Connection* const& owner, NetRegistryStorage* mem)
{
    ConstructGuard g;
    NetPeer* p = ConstructWith<NetPeer>((const u32&)owner, mem);
    return Holder<T>(mem, (T*)p);
}

// FUNCTION: PMR 0x004B2130
HeapPtr<NetHandler> MakeAddressHandler(const NetAddress& a, HandlerFactory f)
{
    return HeapPtr<NetHandler>(NewAddressEvent(a, Rebind<NetHandler>(f)));
}

// FUNCTION: PMR 0x004B2170
HeapPtr<NetHandler> MakeSessionHandler(const NetAddress& a, HandlerFactory f)
{
    return HeapPtr<NetHandler>(NewSessionEvent(a, Rebind<NetHandler>(f)));
}

// FUNCTION: PMR 0x004B21B0
HeapPtr<NetHandler> MakeConnectHandler(const NetConnectParams& p, HandlerFactory f)
{
    return HeapPtr<NetHandler>(NewConnectEvent(p, Rebind<NetHandler>(f)));
}

// FUNCTION: PMR 0x004B2250 sym=??_GConnection@impl@net@sbi@@UAEPAXI@Z
