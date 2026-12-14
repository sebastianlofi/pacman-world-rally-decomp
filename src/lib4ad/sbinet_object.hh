#ifndef LIB4AD_SBINET_OBJECT_HH
#define LIB4AD_SBINET_OBJECT_HH

#include "lib4ad/sbinet.hh"

struct NetLatencyMetricsDataArgs;
struct NetErrorThresholdCallbackData;
struct NetObjectFilterData;
struct NetTypeOwnershipUpdateData;

namespace sbi {
namespace net {
struct NetObjectUpdateSignal;
struct NetObjectManagementSignal;
struct NetObjectLockToken;
namespace impl {
struct PeerSignal;
struct Peer;
struct Session;
struct NetObjectUpdateSignal;
struct NetObjectManagementSignal;
struct NetObjectLock;
struct NetObject;
} // namespace impl
} // namespace net
} // namespace sbi

struct sbi::net::PeerSignal {
    virtual ~PeerSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::PeerSlot* slot) = 0;
};
struct sbi::net::NetObjectUpdateSignal {
    virtual ~NetObjectUpdateSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::NetObjectUpdateSlot* slot) = 0;
};
struct sbi::net::NetObjectManagementSignal {
    virtual ~NetObjectManagementSignal() {}
    virtual bool Connect(sbi::net::SignalConnection* connection, sbi::net::NetObjectManagementSlot* slot) = 0;
};

class sbi::net::PeerSlot {
public:
    virtual ~PeerSlot();
    virtual void OnCreate(sbi::net::impl::Peer* peer);
    virtual void OnDestroy(sbi::net::impl::Peer* peer);
};

struct sbi::net::impl::PeerSignal : sbi::net::impl::SingleSlotSignal<sbi::net::PeerSignal, sbi::net::PeerSlot> {
    void EmitCreate(sbi::net::impl::Peer* peer);
    void EmitDestroy(sbi::net::impl::Peer* peer);
};

extern "C" int SdkGetPeerRecord(__w64 unsigned int* out, __w64 unsigned int connection, int index);
struct PeerRecord {
    __w64 unsigned int m_record;
    PeerRecord() : m_record(0) {}
    PeerRecord(__w64 unsigned int connection, int index)
    {
        if (SdkGetPeerRecord(&m_record, connection, index) != 0)
            m_record = 0;
    }
};
// What Peer::GetLatency returns (Session::LatencyMetricsCallback stores it; the latency is in seconds).
struct LatencyMetrics {
    u32 m_sent;
    u32 m_received;
    float m_latency;
    LatencyMetrics() : m_sent(0), m_received(0), m_latency(0.0f) {}
};

struct sbi::net::impl::Peer : sbi::net::NetManaged {
    Peer() : m_isSelf(0), m_index(-1) {}
    Peer(__w64 unsigned int connection, int index) : m_index(index), m_record(connection, index) { m_isSelf = 0; }
    virtual const char* GetName() const { return (const char*)(m_record.m_record + 0x18); }
    virtual int GetIndex() const { return m_index; }
    virtual LatencyMetrics GetLatency() const { return m_latency; }
    virtual const sbi::net::impl::Peer* GetNext() const
    {
        const sbi::net::impl::Peer* p = this + 1;
        for (int i = m_index + 1; i < 8; i++, p++)
            if (p->m_record.m_record && !p->m_isSelf)
                break;
        return p;
    }
    u8 m_isSelf;
    int m_index;
    PeerRecord m_record;
    LatencyMetrics m_latency;
};

struct sbi::net::impl::Session : sbi::net::NetManaged {
    Session(sbi::net::impl::Connection* connection);
    virtual ~Session();
    virtual sbi::net::impl::PeerSignal* GetPeerSignal() { return &m_peerSignal; }
    virtual int GetSessionMaster();
    virtual int IsSessionMaster() const;
    virtual sbi::net::impl::Peer* GetPeer(int index)
    {
        sbi::net::impl::Peer* p = &m_peers[index];
        if (p->m_record.m_record == 0)
            p = 0;
        return p;
    }
    virtual sbi::net::impl::Peer* GetSelf() { return &m_peers[m_self]; }
    virtual int GetPeerCount() const { return m_peerCount; }
    virtual sbi::net::impl::Peer* PeerBegin();
    virtual sbi::net::impl::Peer* PeerEnd();
    sbi::net::impl::Peer* AddPeer(int index, bool isSelf);
    void RemovePeer(int index);
    void UpdateLatencyMetrics();
    static void LatencyMetricsCallback(const NetLatencyMetricsDataArgs* args);
    sbi::net::impl::Connection* m_connection;
    sbi::net::impl::PeerSignal m_peerSignal;
    int m_self;
    sbi::net::impl::Peer m_peers[8];
    int m_peerCount;
};

struct sbi::net::impl::NetObjectUpdateSignal : sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectUpdateSignal, sbi::net::NetObjectUpdateSlot> {
};
struct sbi::net::impl::NetObjectManagementSignal
    : sbi::net::impl::SingleSlotSignal<sbi::net::NetObjectManagementSignal, sbi::net::NetObjectManagementSlot> {
};

struct SdkNetObject {
    u8 m_type;
    u8 m_1[3];
    int m_owner;
    u32 m_creator;
    u8 m_c[0x10];
    void* m_data;
    u32 m_lastUpdate;
    u8 m_24[0x10];
    u32 m_34;
    u32* m_38;
    u32* m_3c;
    sbi::net::impl::NetObject* m_netObject;
};

struct sbi::net::impl::NetObjectLock : sbi::net::NetManaged {
    NetObjectLock() : m_object(0) {}
    virtual ~NetObjectLock();
    virtual sbi::net::impl::NetObject* GetObject() const { return m_object; }
    virtual void* GetData() const;
    void Unlock();
    sbi::net::impl::NetObject* m_object;
};

struct sbi::net::impl::NetObject : sbi::net::NetManaged {
    struct Proto {
        sbi::net::impl::Connection* m_connection;
        sbi::net::impl::NetClass* m_class;
        u32 m_id;
    };
    NetObject(const Proto& proto);
    virtual ~NetObject();
    virtual u32 GetID() const { return m_id; }
    virtual u32 GetCreator() const { return m_object->m_creator; }
    virtual int GetOwner() const { return m_object->m_owner; }
    virtual void* GetData() const { return m_object->m_data; }
    virtual void* GetWriteData();
    virtual u32 GetLastUpdate() const { return m_object->m_lastUpdate; }
    // The largest of three times (two through pointers into the SDK).
    virtual u32 GetLastUpdateTime() const
    {
        u32 v = *m_object->m_3c;
        if (v < m_object->m_34)
            v = m_object->m_34;
        u32 w = *m_object->m_38;
        if (v < w)
            v = w;
        return v;
    }
    virtual int GetWriteStatus(int client) const;
    virtual sbi::net::NetObjectLockToken* CreateLock(sbi::net::NetObjectLockToken& token);
    virtual void Free(sbi::net::impl::NetObjectLock* lock);
    virtual u32 GetType() const { return m_object->m_type; }
    virtual void SetUserData(void* data) { m_userData = data; }
    virtual void* GetUserData() const { return m_userData; }
    virtual sbi::net::impl::NetObjectUpdateSignal* GetUpdateSignal() { return &m_updateSignal; }
    virtual sbi::net::impl::NetObjectManagementSignal* GetManagementSignal() { return &m_managementSignal; }
    virtual sbi::net::impl::NetClass* GetClass() const { return m_class; }
    sbi::net::impl::Connection* GetConnection() const;
    static sbi::net::impl::NetObject* GetObject(int id);
    static void UpdateCallback(int a, u32 id, int b);
    static int ThresholdCheckCallback(NetErrorThresholdCallbackData* data);
    static void FilterCallback(NetObjectFilterData* data);
    static void OwnershipChangeCallback(NetTypeOwnershipUpdateData* data);
    sbi::net::impl::Connection* m_connection;
    sbi::net::impl::NetClass* m_class;
    u32 m_id;
    SdkNetObject* m_object;
    sbi::net::impl::NetObjectLock m_lock;
    void* m_userData;
    sbi::net::impl::NetObjectUpdateSignal m_updateSignal;
    sbi::net::impl::NetObjectManagementSignal m_managementSignal;
};

#endif
