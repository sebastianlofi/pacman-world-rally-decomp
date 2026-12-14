#include "lib4ad/sbinet_object.hh"
#include "pmr/VSlots.h"
#include "pmr/ViewSize.h"
#if !defined(_MSC_VER)
template <> sbi::net::impl::SingleSlotSignal<sbi::net::PeerSignal, sbi::net::PeerSlot>::~SingleSlotSignal();
#endif

struct SessionPeers;
struct sbi::net::impl::Connection : sbi::net::NetManaged {
    virtual u32 GetTime();
    virtual int GetSelf() const;
    u8 m_4[PMR_VIEW_SIZE(0x100, 0x17C)];
    u32 m_handle;
    u8 m_108[PMR_VIEW_SIZE(0x140 - 0x108, 0x6C)];
    SessionPeers* m_session;
    u32 GetHandle() { return m_handle; }
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(sbi::net::impl::Connection, m_session) == 0x1F8, "sbinet_connection.cpp's Connection natively");
#endif

// FUNCTION: PMR 0x004B2270 sym=??1PeerSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B2280 sym=??_GPeerSignal@net@sbi@@UAEPAXI@Z

// FUNCTION: PMR 0x004B22A0
sbi::net::impl::Peer* sbi::net::impl::Session::PeerBegin()
{
    sbi::net::impl::Peer* p;
    for (p = m_peers; p != m_peers + 8; ++p) {
        if (p->m_record.m_record && p->GetIndex() != m_self)
            break;
    }
    return p;
}

// FUNCTION: PMR 0x004B22E0
sbi::net::impl::Peer* sbi::net::impl::Session::PeerEnd() { return m_peers + 8; }

// FUNCTION: PMR 0x004B22F0
void sbi::net::impl::PeerSignal::EmitCreate(sbi::net::impl::Peer* peer)
{
    if (m_target && m_target->GetSlot())
        GetSlot()->OnCreate(peer);
}
// FUNCTION: PMR 0x004B2330
void sbi::net::impl::PeerSignal::EmitDestroy(sbi::net::impl::Peer* peer)
{
    if (m_target && m_target->GetSlot())
        GetSlot()->OnDestroy(peer);
}

// FUNCTION: PMR 0x004B2370
void sbi::net::impl::Session::RemovePeer(int index)
{
    if (index >= 0 && index < 7 && m_peers[index].m_record.m_record != 0) {
        m_peerCount--;
        sbi::net::impl::Peer* p = &m_peers[index];
        GetPeerSignal()->EmitDestroy(p);
        *p = sbi::net::impl::Peer();
    }
}

extern "C" void SdkLeaveSession();
extern "C" void SdkFreeConnection(u32 handle);
// FUNCTION: PMR 0x004B23E0
sbi::net::impl::Session::~Session()
{
    SdkLeaveSession();
    u32 h = m_connection->m_handle;
    SdkFreeConnection(h);
}

// FUNCTION: PMR 0x004B2460
sbi::net::impl::Peer* sbi::net::impl::Session::AddPeer(int index, bool isSelf)
{
    m_peers[index] = sbi::net::impl::Peer(m_connection->m_handle, index);
    sbi::net::impl::Peer* p = &m_peers[index];
    if (isSelf) {
        m_peers[index].m_isSelf = 1;
        return p;
    }
    m_peerCount++;
    sbi::net::impl::PeerSignal* signal = GetPeerSignal();
    if (signal->GetSlot())
        signal->GetSlot()->OnCreate(p);
    return p;
}

extern "C" int SdkGetSessionMaster(int* out, u32 connection);

// FUNCTION: PMR 0x004B2540
int sbi::net::impl::Session::GetSessionMaster()
{
    int master;
    if (SdkGetSessionMaster(&master, m_connection->GetHandle()) != 0)
        return -1;
    return master;
}

// FUNCTION: PMR 0x004B2570
int sbi::net::impl::Session::IsSessionMaster() const
{
    int master;
    if (SdkGetSessionMaster(&master, m_connection->GetHandle()) != 0)
        return 0;
    return master == m_self;
}

struct LatencyMetricsPOD {
    u32 m_sent;
    u32 m_received;
    float m_latency;
};
struct PeerLatency {
    u8 m_0[sizeof(void*) == 8 ? 0x18 : 0x10];
    LatencyMetricsPOD m_latency;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(PeerLatency, m_latency) == __builtin_offsetof(sbi::net::impl::Peer, m_latency), "PeerLatency is sbi::net::impl::Peer");
#endif
struct SessionPeers {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual PeerLatency* GetPeer(u32 index);
};
struct sbi::net::impl::Engine {
    sbi::net::impl::Connection* GetConnection(u32 handle);
};
class NetSystem {
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6();
    virtual sbi::net::impl::Engine* GetEngine();
};
NetSystem* GetNetSystem();
struct NetLatencyMetricsDataArgs {
    u32 m_connection;
    u32 m_client;
    u32 m_sent;
    u32 m_received;
    u32 m_latencyMs;
    u32 m_error;
};

// FUNCTION: PMR 0x004B25B0
void sbi::net::impl::Session::LatencyMetricsCallback(const NetLatencyMetricsDataArgs* e)
{
    sbi::net::impl::Connection* c = GetNetSystem()->GetEngine()->GetConnection(e->m_connection);
    SessionPeers* session;
    if (c && (session = c->m_session) != 0 && e->m_error == 0) {
        PeerLatency* peer = session->GetPeer(e->m_client);
        if (peer) {
            LatencyMetricsPOD s;
            s.m_sent = e->m_sent;
            s.m_received = e->m_received;
            s.m_latency = e->m_latencyMs * 0.001f;
            peer->m_latency = s;
        }
    }
}

struct NetLatencyMetricsData { u32 m_connection; int m_client; u8 m_8[0x28]; void (*m_callback)(); u8 m_34[4]; };
extern "C" void SdkInitLatencyMetricsData(NetLatencyMetricsData* d);
extern "C" void SdkGetLatencyMetrics(NetLatencyMetricsData* d);
// FUNCTION: PMR 0x004B2630
void sbi::net::impl::Session::UpdateLatencyMetrics()
{
    NetLatencyMetricsData d;
    SdkInitLatencyMetricsData(&d);
    d.m_connection = m_connection->m_handle;
    d.m_client = -1;
    d.m_callback = (void (*)())LatencyMetricsCallback;
    SdkGetLatencyMetrics(&d);
}

namespace sbi { template <bool __dummy> struct _First_one { static unsigned char _S_first_one[256]; }; }
struct Mask32 {
    u32 m_bits;
    __forceinline u32 FindFrom(u32 n, u32 none) const
    {
        if (n < 32) {
            u32 m = m_bits & (~0u << (n & 31));
            if (m) {
                m >>= ((n >> 3) & 3) * 8;
                for (u32 b = ((n >> 3) & 3); b < 4; b++) {
                    if ((u8)m)
                        return sbi::_First_one<true>::_S_first_one[(u8)m] + b * 8;
                    m >>= 8;
                }
            }
        }
        return none;
    }
    __forceinline u32 First() const { return FindFrom(0, 32); }
    u32 FindNext(u32 i, u32 none) const;
};
struct SdkClientList {
    u32 m_0;
    Mask32 m_mask;
    u32 m_8[9];
};
extern "C" int SdkGetClientList(u32 connection, SdkClientList* out);

// FUNCTION: PMR 0x004B2670
sbi::net::impl::Session::Session(sbi::net::impl::Connection* connection)
{
    m_connection = connection;
    m_peerCount = 0;
    int self = connection->GetSelf();
    m_self = self;
    m_peers[self] = sbi::net::impl::Peer(m_connection->m_handle, self);
    m_peers[self].m_isSelf = 1;
    SdkClientList clients;
    if (SdkGetClientList(m_connection->GetHandle(), &clients) == 0) {
        Mask32 m = clients.m_mask;
        for (u32 i = m.First(); i != 32; i = m.FindNext(i, 32))
            AddPeer(i, false);
    }
    int master;
    SdkGetSessionMaster(&master, m_connection->m_handle);
}

// FUNCTION: PMR 0x004B27F0 sym=??1?$SingleSlotSignal@UPeerSignal@net@sbi@@VPeerSlot@23@@impl@net@sbi@@UAE@XZ
template <> sbi::net::impl::SingleSlotSignal<sbi::net::PeerSignal, sbi::net::PeerSlot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}
// FUNCTION: PMR 0x004B2850 sym=??_G?$SingleSlotSignal@UPeerSignal@net@sbi@@VPeerSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B2870 sym=??_E?$SingleSlotSignal@UPeerSignal@net@sbi@@VPeerSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B2880 sym=??1PeerSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004B2890 sym=??0Peer@impl@net@sbi@@QAE@XZ
// FUNCTION: PMR 0x004B28C0 sym=?GetName@Peer@impl@net@sbi@@UBEPBDXZ
// FUNCTION: PMR 0x004B28D0 sym=?GetLatency@Peer@impl@net@sbi@@UBE?AULatencyMetrics@@XZ
// FUNCTION: PMR 0x004B28F0 sym=?GetNext@Peer@impl@net@sbi@@UBEPBU1234@XZ
// FUNCTION: PMR 0x004B2920 sym=??_EPeerSignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004B2930 sym=??_GPeerSignal@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004B2950 sym=?GetPeerSignal@Session@impl@net@sbi@@UAEPAUPeerSignal@234@XZ
// FUNCTION: PMR 0x004B2960 sym=?GetPeer@Session@impl@net@sbi@@UAEPAUPeer@234@H@Z
// FUNCTION: PMR 0x004B2980 sym=?GetSelf@Session@impl@net@sbi@@UAEPAUPeer@234@XZ
// FUNCTION: PMR 0x004B29A0 sym=?GetPeerCount@Session@impl@net@sbi@@UBEHXZ
// FUNCTION: PMR 0x004B29B0 sym=??_GSession@impl@net@sbi@@UAEPAXI@Z
