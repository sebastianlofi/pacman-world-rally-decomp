#include "pmr/types.h"
#include "pmr/VSlots.h"

struct PeerId46B3D0 { u32 d[8]; };

struct ISession46B3D0
{
    virtual void V0(); PMR_VDTOR_2ND
    virtual PeerId46B3D0 GetId();
    virtual const char* GetName();
    virtual u32 GetC();
    virtual u32 Get10();
    virtual u32 Get14();
    virtual u32 Get18();
    virtual const u32* GetAddress();
    virtual s8 GetAddressCount();
    virtual u32 GetLatency();
};

#if !defined(_MSC_VER)
#define StrCopy_47DAB0 strlcpy
#endif
void StrCopy_47DAB0(char* dst, const char* src, u32 size);
namespace sbi {
namespace net {
class Library {
public:
    static unsigned int NetToHost(unsigned int v);
};
} // namespace net
} // namespace sbi

class Peer46B3D0
{
public:
    u32 m_0;
    PeerId46B3D0 m_id;
    char m_name[100];
    u32 m_88;
    u32 m_8C;
    u32 m_90;
    u32 m_94;
    u32 m_ip;
    u32 m_port;
    u32 m_latency;
    bool m_A4;
    void SampleLatency(int v);
    void Set(ISession46B3D0* s);
};

// FUNCTION: PMR 0x0046B3D0
void Peer46B3D0::Set(ISession46B3D0* s)
{
    m_id = s->GetId();
    StrCopy_47DAB0(m_name, s->GetName(), 100);
    m_88 = s->GetC();
    m_8C = s->Get10();
    m_90 = s->Get14();
    m_94 = s->Get18();
    m_latency = s->GetLatency();
    SampleLatency(m_latency);
    const u32* addr = s->GetAddress();
    if (s->GetAddressCount() > 0) {
        m_ip = addr[0];
        m_ip = sbi::net::Library::NetToHost(m_ip);
        m_port = addr[1];
        m_port = sbi::net::Library::NetToHost(m_port);
    }
    m_A4 = true;
}
