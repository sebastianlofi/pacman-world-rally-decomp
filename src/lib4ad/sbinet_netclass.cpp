#include "lib4ad/sbinet.hh"
#include "pmr/NetTrace.h"
#include "pmr/ViewSize.h"

template <class I, class Slot> sbi::net::impl::SingleSlotSignal<I, Slot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}

// FUNCTION: PMR 0x004B0280
inline int NativeSize(int type)
{
    switch (type) {
    case 1:
    case 2:
        return 1;
    case 3:
    case 4:
        return 2;
    case 5:
    case 6:
    case 7:
        return 4;
    case 8:
        return 8;
    case -1:
        return -1;
    }
    return 0;
}

// FUNCTION: PMR 0x004B02E0
inline int NativeSdkType(int type)
{
    switch (type) {
    case 1: return 0;
    case 2: return 1;
    case 3: return 2;
    case 4: return 3;
    case 5: return 4;
    case 6: return 5;
    case 7: return 6;
    case 8: return 7;
    case -1: return -1;
    }
    return type;
}

struct NetHandler;
struct NetErrorThresholdCallbackData;
namespace sbi { namespace net { namespace impl { struct NetObject; } } }
struct sbi::net::impl::Connection {
    virtual ~Connection();
    virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void Free(sbi::net::impl::NetObject* object);
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual sbi::net::impl::NetClass* GetClass(int type);
    NetHandler* CreateObject(sbi::net::impl::NetClass* c, int id);
    u8 m_4[PMR_VIEW_SIZE(0x160 - 4, 0x1A8)];
    u32 m_sdk;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(sbi::net::impl::Connection, m_sdk) == 0x1B0, "sbinet_connection.cpp's Connection natively");
#endif

extern "C" void SdkSetCallbacks(u32 handle, void (*a)(int, u32), void (*b)(int, u32, int), void (*c)(int, u32));
struct sbi::net::impl::NetObject {
    virtual ~NetObject();
    virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10();
    virtual u32 GetType() const;
    sbi::net::impl::Connection* GetConnection() const;
    static sbi::net::impl::NetObject* GetObject(int id);
    static void UpdateCallback(int a, u32 handle, int b);
    static int ThresholdCheckCallback(NetErrorThresholdCallbackData* data);
};

class sbi::net::NetClassSlot {
public:
    virtual ~NetClassSlot();
    virtual void OnCreate(void* object);
    virtual void OnDestroy(void* object);
};
struct sbi::net::impl::Engine {
    sbi::net::impl::NetClass* GetClass(int type);
};
class NetSystem {
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6();
    virtual sbi::net::impl::Engine* GetEngine();
};
NetSystem* GetNetSystem();
extern "C" int SdkGetObjectData(u8** data, u32 object);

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
    int DoRegisterMember(int sdkType, int offset, int size, int count,
                                              const BroadcastSchedule& schedule);
    int CreateType();
    u32 m_4;
    __w64 unsigned int m_8;   // the connection (NetAddress::m_host)
};

int CloseHandle4D1A00(int* result, u32 handle, u32 arg);

struct BroadcastSchedule {
    u32 m_channel;
    u32 m_mode;
    u32 m_8;
    u8 m_flags;
};
struct SdkSendDesc {
    u32 m_channel;
    int m_mode;
    int (*m_callback)(NetErrorThresholdCallbackData* data);
    u8 m_flags;
};
extern "C" int SdkSendTo(int* result, u32 a, u32 b, u32 c, u32 d, SdkSendDesc* desc);

static inline int SdkMode(u32 mode)
{
    switch (mode) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 5;
    }
    return 0;
}

static inline u8 SdkFlags(u8 flags)
{
    u8 f = 0;
    if (flags & 1)
        f = 0x10;
    if (flags & 2)
        f |= 0x40;
    if (flags & 4)
        f |= 0x80;
    return f;
}

// FUNCTION: PMR 0x004B0350
int sbi::net::impl::Registration::DoRegisterMember(int sdkType, int offset, int size, int count,
                                     const BroadcastSchedule& schedule)
{
    SdkSendDesc d;
    d.m_channel = schedule.m_channel;
    d.m_mode = SdkMode(schedule.m_mode);
    d.m_callback = sbi::net::impl::NetObject::ThresholdCheckCallback;
    d.m_flags = SdkFlags(schedule.m_flags);
    int result;
    if (SdkSendTo(&result, offset, size, sdkType, count, &d) == 0)
        return result;
    return -1;
}

// FUNCTION: PMR 0x004B0410
int sbi::net::impl::Registration::CreateType()
{
    int result;
    if (CloseHandle4D1A00(&result, m_8, m_4) != 0) {
        m_8 = 0;
        return -1;
    }
    NetTrace("SBINET: type %s has been mapped to %i\n", (const char*)m_8, result);
    m_8 = 0;
    return result;
}

// FUNCTION: PMR 0x004B06F0
sbi::net::impl::NetClass::NetClass(const NetAddress& addr) : m_4(addr.m_host), m_handle(addr.m_port)
{
    SdkSetCallbacks(m_handle, CreateCallback, NetObject::UpdateCallback, DestroyCallback);
}

// FUNCTION: PMR 0x004B0680
sbi::net::impl::NetClass::~NetClass()
{
    SdkSetCallbacks(m_handle, 0, NetObject::UpdateCallback, DestroyCallback);
}

// SDK: creates a networked object of a type (NetCreateObject).
extern "C" int SdkCreateObject(u32* handle, int ownership, int a2, int a3, int group, unsigned int a,
                               int b, void* data, const char* name, u32 type);

// FUNCTION: PMR 0x004B0450
void* sbi::net::impl::NetClass::CreateObject(int ownership, unsigned int a, bool b, bool c, void* data,
                                    const char* name)
{
    if (!name)
        name = "";
    int session = ((sbi::net::impl::Connection*)m_4)->m_sdk;
    int group = c && session != -1 ? session : 0;
    int type;
    switch (ownership) {
    case 0:
        type = 1;
        break;
    case 1:
        type = 2;
        break;
    case 2:
        type = 3;
        break;
    default:
        type = 3;
        break;
    }
    u32 handle;
    if (SdkCreateObject(&handle, type, 2, 0, group, a, b ? 1 : 0, data, name, m_handle) == 0) {
        void* object = ((sbi::net::impl::Connection*)m_4)->CreateObject(this, handle);
        NetTrace("SBINET: local triggered scert object creation: %i, sbinet object 0x%x\n", handle, object);
        return object;
    }
    return 0;
}

// FUNCTION: PMR 0x004B04F0
int sbi::net::impl::Registration::RegisterMember(int type, int offset, int count, const BroadcastSchedule& schedule)
{
    return DoRegisterMember(NativeSdkType(type), offset, NativeSize(type), count, schedule);
}

// FUNCTION: PMR 0x004B0530
int sbi::net::impl::Registration::RegisterCustomMember(int type, int offset, int size, int count)
{
    BroadcastSchedule s = {0};
    return DoRegisterMember(type + 16, offset, size, count, s);
}

// FUNCTION: PMR 0x004B0570
void sbi::net::impl::NetClass::CreateCallback(int unused, u32 object)
{
    u8* data;
    SdkGetObjectData(&data, object);
    sbi::net::impl::NetClass* cls = GetNetSystem()->GetEngine()->GetClass(*data);
    if (cls) {
        void* obj = ((sbi::net::impl::Connection*)cls->m_4)->CreateObject(cls, object);
        NetTrace("SBINET: remote triggered scert object creation: %i, sbinet object 0x%x\n", object, obj);
        if (obj) {
            sbi::net::impl::NetClassSignal* signal = cls->GetSignal();
            if (signal->GetSlot())
                signal->GetSlot()->OnCreate(obj);
        }
    }
}

// FUNCTION: PMR 0x004B0600
void sbi::net::impl::NetClass::DestroyCallback(int unused, u32 object)
{
    sbi::net::impl::NetObject* obj = sbi::net::impl::NetObject::GetObject(object);
    if (obj) {
        NetTrace("SBINET: remote triggered scert object destruction: %i, sbinet object 0x%x\n", object, obj);
        sbi::net::impl::NetClass* cls = obj->GetConnection()->GetClass(obj->GetType());
        if (cls) {
            sbi::net::impl::NetClassSignal* signal = cls->GetSignal();
            if (signal->GetSlot())
                signal->GetSlot()->OnDestroy(obj);
        }
        obj->GetConnection()->Free(obj);
    }
}

// FUNCTION: PMR 0x004B0250 sym=??1NetClassSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0260 sym=??_GNetClassSignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0800 sym=??_E?$SingleSlotSignal@UNetClassSignal@net@sbi@@VNetClassSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B0750 sym=??1?$SingleSlotSignal@UNetClassSignal@net@sbi@@VNetClassSlot@23@@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0850 sym=?GetType@NetClass@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B07B0 sym=?Connect@?$SingleSlotSignal@UNetClassSignal@net@sbi@@VNetClassSlot@23@@impl@net@sbi@@
// FUNCTION: PMR 0x004B0820 sym=??_ENetClassSignal@impl@net@sbi@@W3AEPAXI@Z

// FUNCTION: PMR 0x004B07E0 sym=??_G?$SingleSlotSignal@UNetClassSignal@net@sbi@@VNetClassSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0810 sym=??1NetClassSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B0830 sym=??_GNetClassSignal@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B0860 sym=??_GNetClass@impl@net@sbi@@UAEPAXI@Z
