#include "lib4ad/sbinet_object.hh"
#include "pmr/ViewSize.h"
#if !defined(_MSC_VER)
template <> sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectUpdateSignal, sbi::net::NetObjectUpdateSlot>::~SingleSlotSignal();
template <> sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectManagementSignal, sbi::net::NetObjectManagementSlot>::~SingleSlotSignal();
#endif

struct sbi::net::impl::Connection : sbi::net::NetManaged {
    virtual u32 GetTime();
    virtual int GetSelf() const;
    u8 m_4[0x100];
    u32 m_handle;
    u8 m_108[PMR_VIEW_SIZE(0x38, 0x6C)];
    sbi::net::impl::Session* m_session;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(sbi::net::impl::Connection, m_session) == 0x178, "sbinet_connection.cpp's Connection natively");
#endif

extern "C" void SdkGetNetObject(SdkNetObject** out, u32 id);
extern "C" void SdkDestroyNetObject(u32 id);
extern "C" int SdkLockNetObject(u32 id);
void SdkUnlockNetObject(u32 id);

class sbi::net::NetObjectUpdateSlot {
public:
    virtual ~NetObjectUpdateSlot();
    virtual void OnUpdate(int a, int b);
};
class sbi::net::NetObjectManagementSlot {
public:
    virtual ~NetObjectManagementSlot();
    virtual void OnOwnershipChange(u32 arg);
    virtual bool OnErrorThreshold(u32 a, u32 b, u32 c);
    virtual void OnFilter(sbi::net::ClientSet& clients);
};

struct sbi::net::NetObjectLockToken : NetOperation {
    sbi::net::impl::NetObjectLock* m_lock;
};

// FUNCTION: PMR 0x004B29D0 sym=??1NetObjectUpdateSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B29E0 sym=??_GNetObjectUpdateSignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B2A00 sym=??1NetObjectManagementSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B2A10 sym=??_GNetObjectManagementSignal@net@sbi@@UAEPAXI@Z

// FUNCTION: PMR 0x004B2A30
void sbi::net::impl::NetObjectLock::Unlock()
{
    if (m_object)
        SdkUnlockNetObject(m_object->GetID());
    m_object = 0;
}

// FUNCTION: PMR 0x004B2A60 sym=?GetObject@NetObjectLock@impl@net@sbi@@UBEPAUNetObject@234@XZ

// FUNCTION: PMR 0x004B2A70
void* sbi::net::impl::NetObjectLock::GetData() const { return m_object->m_object->m_data; }

// FUNCTION: PMR 0x004B2A80
sbi::net::impl::Connection* sbi::net::impl::NetObject::GetConnection() const { return m_connection; }

// FUNCTION: PMR 0x004B2A90
int sbi::net::impl::NetObject::GetWriteStatus(int client) const
{
    int owner = m_object->m_owner;
    if (owner == -1)
        return 1;
    return owner != client ? 2 : 0;
}

// FUNCTION: PMR 0x004B2AC0
void sbi::net::impl::NetObject::Free(sbi::net::impl::NetObjectLock* lock)
{
    if (lock == &m_lock)
        m_lock.Unlock();
}

// FUNCTION: PMR 0x004B2AF0
sbi::net::impl::NetObject* sbi::net::impl::NetObject::GetObject(int id)
{
    sbi::net::impl::NetObject* result = 0;
    SdkNetObject* p = 0;
    SdkGetNetObject(&p, id);
    if (p)
        result = p->m_netObject;
    return result;
}

// FUNCTION: PMR 0x004B2B20
sbi::net::impl::NetObjectLock::~NetObjectLock()
{
    if (m_object)
        SdkUnlockNetObject(m_object->GetID());
    m_object = 0;
}

// FUNCTION: PMR 0x004B2B80
sbi::net::impl::NetObject::~NetObject()
{
    m_object->m_netObject = 0;
    SdkDestroyNetObject(m_id);
}

// FUNCTION: PMR 0x004B2C00
void sbi::net::impl::NetObject::UpdateCallback(int a, u32 id, int b)
{
    SdkNetObject* p = 0;
    SdkGetNetObject(&p, id);
    if (p) {
        sbi::net::impl::NetObject* object = p->m_netObject;
        if (object) {
            sbi::net::impl::NetObjectUpdateSignal* signal = object->GetUpdateSignal();
            if (signal->HasSlot())
                signal->GetSlot()->OnUpdate(a, b);
        }
    }
}

struct NetErrorThresholdCallbackData {
    u32 m_object;
    u32 m_a;
    u32 m_b;
    u32 m_c;
};
// FUNCTION: PMR 0x004B2C80
int sbi::net::impl::NetObject::ThresholdCheckCallback(NetErrorThresholdCallbackData* data)
{
    SdkNetObject* p = 0;
    sbi::net::impl::NetObject* object = 0;
    SdkGetNetObject(&p, data->m_object);
    if (p)
        object = p->m_netObject;
    bool ok = false;
    if (object) {
        u32 cc = data->m_c;
        u32 b = data->m_b;
        u32 a = data->m_a;
        sbi::net::impl::NetObjectManagementSignal* signal = object->GetManagementSignal();
        if (signal->GetSlot())
            ok = signal->GetSlot()->OnErrorThreshold(a, b, cc);
        else
            ok = false;
    }
    return ok != 0;
}

struct Mask32 { u32 m_bits; };
struct sbi::net::ClientSet {
    u32 m_valid;
    Mask32 m_mask;
    ClientSet(u32 valid, u32 bits)
    {
        m_valid = valid;
        m_mask.m_bits = bits;
    }
};
struct SdkGroup { u32 m_group[10]; };
struct SdkTarget {
    int m_kind;
    SdkGroup m_group;
};
struct NetObjectFilterData { SdkTarget m_clients; u32 m_target; };
// FUNCTION: PMR 0x004B2D30
void sbi::net::impl::NetObject::FilterCallback(NetObjectFilterData* m)
{
    SdkNetObject* p = 0;
    SdkGetNetObject(&p, m->m_target);
    if (p) {
        sbi::net::impl::NetObject* object = p->m_netObject;
        if (object) {
            sbi::net::ClientSet clients = sbi::net::impl::scert::GetClientSet(m->m_clients);
            sbi::net::impl::NetObjectManagementSignal* signal = object->GetManagementSignal();
            if (signal->HasSlot())
                signal->GetSlot()->OnFilter(clients);
            m->m_clients = sbi::net::impl::scert::GetClientList(clients);
        }
    }
}

struct NetTypeOwnershipUpdateData {
    u32 m_0;
    u32 m_arg;
    u32 m_object;
    u32 m_accepted;
};
struct PendingLock {
    u32 m_state;                        // 1 = waiting, 2 = answered
    sbi::net::NetObjectLockToken m_token;
    sbi::net::impl::NetObjectLock* m_lock;
};
struct sbi::net::impl::Engine {
    u8 m_0[PMR_SBINET_ENGINE_PENDING];
    PendingLock m_pending;
};
class NetSystem {
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6();
    virtual sbi::net::impl::Engine* GetEngine();
};
NetSystem* GetNetSystem();

// FUNCTION: PMR 0x004B2DD0
void sbi::net::impl::NetObject::OwnershipChangeCallback(NetTypeOwnershipUpdateData* d)
{
    SdkNetObject* p = 0;
    SdkGetNetObject(&p, d->m_object);
    if (p) {
        sbi::net::impl::NetObject* object = p->m_netObject;
        if (object) {
            PendingLock* pending = &GetNetSystem()->GetEngine()->m_pending;
            if (pending->m_state == 1) {
                pending->m_lock->m_object = object;
                pending->m_token.m_result = d->m_accepted == 1 ? 0 : -1;
                pending->m_state = 2;
            }
            u32 arg = d->m_arg;
            sbi::net::impl::NetObjectManagementSignal* signal = object->GetManagementSignal();
            if (signal->GetSlot())
                signal->GetSlot()->OnOwnershipChange(arg);
        }
    }
}

// FUNCTION: PMR 0x004B2E80
sbi::net::impl::NetObject::NetObject(const Proto& proto)
    : m_connection(proto.m_connection), m_class(proto.m_class), m_id(proto.m_id), m_userData(0)
{
    SdkGetNetObject(&m_object, m_id);
    m_object->m_netObject = this;
}

// FUNCTION: PMR 0x004B2F00
void* sbi::net::impl::NetObject::GetWriteData()
{
    if (m_connection->m_session == 0)
        return m_object->m_data;
    int self = m_connection->GetSelf();
    SdkNetObject* p = m_object;
    if (p->m_owner == -1 || p->m_owner == self)
        return p->m_data;
    return 0;
}

// FUNCTION: PMR 0x004B2F40
sbi::net::NetObjectLockToken* sbi::net::impl::NetObject::CreateLock(sbi::net::NetObjectLockToken& token)
{
    if (!m_connection->m_session) {
        token.Complete(-1);
        return &token;
    } else if (m_object->m_owner == m_connection->GetSelf()) {
        m_lock.m_object = this;
        token.m_lock = &m_lock;
        token.Complete(0);
        return &token;
    } else {
        PendingLock* p = &GetNetSystem()->GetEngine()->m_pending;
        if (p->m_state != 0) {
            token.Complete(-1);
            return &token;
        } else {
            p->m_token = token;
            p->m_lock = &m_lock;
            if (SdkLockNetObject(m_id) == 0)
                return &p->m_token;
            token.Complete(-1);
            return &token;
        }
    }
}

// FUNCTION: PMR 0x004B3010 sym=??1?$SingleSlotSignal@UNetObjectUpdateSignal@net@sbi@@VNetObjectUpdateSlot@23@@impl@net@sbi@@UAE@XZ
template <> sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectUpdateSignal, sbi::net::NetObjectUpdateSlot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}
// FUNCTION: PMR 0x004B3070 sym=??1?$SingleSlotSignal@UNetObjectManagementSignal@net@sbi@@VNetObjectManagementSlot@23@@impl@net@sbi@@UAE@XZ
template <> sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectManagementSignal, sbi::net::NetObjectManagementSlot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}
// FUNCTION: PMR 0x004B30D0 sym=?Release@?$SingleSlotSignal@UNetObjectUpdateSignal@net@sbi@@VNetObjectUpdateSlot@23@@impl@net@sbi@@UAEXPAUSignalConnection@34@@Z
// FUNCTION: PMR 0x004B30F0 sym=??_G?$SingleSlotSignal@UNetObjectUpdateSignal@net@sbi@@VNetObjectUpdateSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B3110 sym=??_G?$SingleSlotSignal@UNetObjectManagementSignal@net@sbi@@VNetObjectManagementSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B3130 sym=??_E?$SingleSlotSignal@UNetObjectUpdateSignal@net@sbi@@VNetObjectUpdateSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B3140 sym=??_E?$SingleSlotSignal@UNetObjectManagementSignal@net@sbi@@VNetObjectManagementSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B3150 sym=??1NetObjectUpdateSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B3160 sym=??1NetObjectManagementSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B3170 sym=?GetID@NetObject@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B3180 sym=?SetUserData@NetObject@impl@net@sbi@@UAEXPAX@Z
// FUNCTION: PMR 0x004B3190 sym=?GetUserData@NetObject@impl@net@sbi@@UBEPAXXZ
// FUNCTION: PMR 0x004B31A0 sym=?GetUpdateSignal@NetObject@impl@net@sbi@@UAEPAUNetObjectUpdateSignal@234@XZ
// FUNCTION: PMR 0x004B31B0 sym=?GetManagementSignal@NetObject@impl@net@sbi@@UAEPAUNetObjectManagementSignal@234@XZ
// FUNCTION: PMR 0x004B31C0 sym=?GetCreator@NetObject@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B31D0 sym=?GetOwner@NetObject@impl@net@sbi@@UBEHXZ
// FUNCTION: PMR 0x004B31E0 sym=?GetData@NetObject@impl@net@sbi@@UBEPAXXZ
// FUNCTION: PMR 0x004B31F0 sym=?GetLastUpdate@NetObject@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B3200 sym=?GetLastUpdateTime@NetObject@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B3220 sym=?GetType@NetObject@impl@net@sbi@@UBEIXZ
// FUNCTION: PMR 0x004B3230 sym=??_GNetObjectLock@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B3250 sym=??_GNetObject@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B3270 sym=??_ENetObjectUpdateSignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B3280 sym=??_GNetObjectUpdateSignal@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B32A0 sym=??_ENetObjectManagementSignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B32B0 sym=??_GNetObjectManagementSignal@impl@net@sbi@@UAEPAXI@Z
