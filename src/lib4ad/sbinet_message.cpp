#include "lib4ad/sbinet_message.hh"
#include "pmr/VSlots.h"

// FUNCTION: PMR 0x004AE950
// FUNCTION: PMR 0x004AE960 sym=??_GMessageFormatter@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE530 sym=??_GMessageFormatter@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE590 sym=??1MessageFormatter@net@sbi@@UAE@XZ
sbi::net::impl::MessageFormatter::MessageFormatter() {}

// DYNINIT: PMR 0x004F70C0
sbi::net::impl::MessageFormatter sbi::net::impl::Message::s_formatter;

namespace sbi { namespace net { struct Message { static MessageFormatter* GetFormatter(); }; } }

// FUNCTION: PMR 0x004AE5D0 // PSP: static sbi::net::Message::GetFormatter()
sbi::net::MessageFormatter* sbi::net::Message::GetFormatter()
{
    return &impl::Message::s_formatter;
}

// FUNCTION: PMR 0x004AE510 sym=??_GMessageReader@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE580 sym=??1MessageReader@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004AE5A0 sym=?Read@MessageReader@impl@net@sbi@@UAEIPADI@Z
// FUNCTION: PMR 0x004AE930 sym=??_GMessageReader@impl@net@sbi@@UAEPAXI@Z

namespace sbi {
template <bool __dummy> struct _First_one { static unsigned char _S_first_one[256]; };
// GLOBAL: PMR 0x0050B6B0
template <bool __dummy> unsigned char _First_one<__dummy>::_S_first_one[256] = {
    0, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    6, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    7, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    6, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
};
}

struct Mask32 {
    u32 m_bits;
    // SGI bitset's _Find_first / _M_do_find_first(not_found).
    __forceinline u32 First() const { return FindFirst(32); }
    __forceinline u32 FindFirst(u32 none) const
    {
        u32 m = m_bits;
        if (m != 0) {
            for (u32 b = 0; b < 4; b++) {
                if ((u8)m)
                    return sbi::_First_one<true>::_S_first_one[(u8)m] + b * 8;
                m >>= 8;
            }
        }
        return none;
    }
    static u32 ByteIndex(u32 bit) { return (bit >> 3) & 3; }
    u32 FindNext(u32 i, u32 none) const;
};

// FUNCTION: PMR 0x004AE4B0
u32 Mask32::FindNext(u32 i, u32 none) const
{
    u32 n = i + 1;
    if (n < 32) {
        u32 m = m_bits & (~0u << (n & 31));
        if (m) {
            m >>= ByteIndex(n) * 8;
            for (u32 b = ByteIndex(n); b < 4; b++) {
                if ((u8)m)
                    return sbi::_First_one<true>::_S_first_one[(u8)m] + b * 8;
                m >>= 8;
            }
        }
    }
    return none;
}

struct sbi::net::ClientSet {
    u32 m_valid;
    Mask32 m_mask;
    ClientSet(u32 valid, u32 bits)
    {
        m_valid = valid;
        m_mask.m_bits = bits;
    }
};
struct SdkTarget {
    int m_kind;
    u32 m_group[10];
};

struct sbi::net::impl::Connection {
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2();
    virtual sbi::net::ClientSet GetClientSet() const;
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11();
    virtual sbi::net::impl::Message* GetMessage(int id);
    u8 m_4[0x104 - 4];
    u32 m_handle;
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

class sbi::net::MessageSlot {
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void OnMessage(int id, int from, sbi::net::MessageReader* reader);
};

// FUNCTION: PMR 0x004AE700
sbi::net::impl::Message::Message(const NetAddress& addr)
{
    m_addr = addr;
}

// FUNCTION: PMR 0x004AE5E0
sbi::net::impl::Message::~Message() {}

struct SdkAppMessageParams {
    u32 m_connection;
    u8 m_flags;
    u32 m_id;
    SdkTarget m_target;
    unsigned int m_size;
    const char* m_data;
};
struct SdkAppMessageResult {
    u32 m_0;
    SdkTarget m_target;
};
extern "C" int SdkInitAppMessageParams(SdkAppMessageParams* p);
extern "C" int SdkSendAppMessage(SdkAppMessageParams* p, SdkAppMessageResult* r);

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

// FUNCTION: PMR 0x004AE740 // STANDIN: inner block for the mask (frame-slot sharing with the call temporaries)
int sbi::net::impl::Message::Send(char flags, sbi::net::ClientSet& clients, const char* data, unsigned int size,
                          bool reliable)
{
    SdkAppMessageParams p;
    SdkInitAppMessageParams(&p);
    p.m_connection = ((sbi::net::impl::Connection*)m_addr.m_host)->m_handle;
    p.m_flags = SdkFlags(flags);
    p.m_id = GetID();
    p.m_target = sbi::net::impl::scert::GetClientList(clients);
    p.m_size = size;
    p.m_data = data;
    SdkAppMessageResult r;
    if (reliable || clients.m_valid != 0) {
        SdkSendAppMessage(&p, &r);
    } else {
        u32 bits = ((sbi::net::impl::Connection*)m_addr.m_host)->GetClientSet().m_mask.m_bits;
        {
            Mask32 mask;
            mask.m_bits = bits;
            for (u32 i = mask.First(); i != 32; i = mask.FindNext(i, 32)) {
                p.m_target.m_kind = i;
                SdkSendAppMessage(&p, &r);
            }
        }
    }
    clients = sbi::net::impl::scert::GetClientSet(r.m_target);
    return size;
}

// FUNCTION: PMR 0x004AE630
int sbi::net::impl::Message::Parse(int id, u32 connection, u32 unused, u32 from, u8* buf)
{
    int r = 0;
    sbi::net::impl::Message* m = GetNetSystem()->GetEngine()->GetConnection(connection)->GetMessage(id);
    if (m) {
        sbi::net::impl::MessageReader reader(buf);
        sbi::net::impl::MessageSignal* signal = static_cast<sbi::net::impl::MessageSignal*>(m->GetSignal());
        if (signal->GetSlot())
            signal->GetSlot()->OnMessage(id, from, &reader);
#if defined(_MSC_VER) && !defined(__clang__)
        r = reader.m_cur - buf;
#else
        r = (int)(reader.m_cur - buf);
#endif
    }
    return r;
}

// FUNCTION: PMR 0x004AE8A0 sym=??1?$SingleSlotSignal@UMessageSignal@net@sbi@@VMessageSlot@23@@impl@net@sbi@@UAE@XZ
template <class I, class Slot> sbi::net::impl::SingleSlotSignal<I, Slot>::~SingleSlotSignal()
{
    if (m_target)
        m_target->Release();
}

template struct sbi::net::impl::SingleSlotSignal<sbi::net::MessageSignal, sbi::net::MessageSlot>;

// FUNCTION: PMR 0x004AE460 sym=??1Signal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004AE470 sym=??_GSignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE490 sym=??_GNetManaged@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE550 sym=??1MessageSignal@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004AE560 sym=??_GMessageSignal@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE900 sym=??_G?$SingleSlotSignal@UMessageSignal@net@sbi@@VMessageSlot@23@@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE920 sym=??_E?$SingleSlotSignal@UMessageSignal@net@sbi@@VMessageSlot@23@@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004AE980 sym=??1MessageSignal@impl@net@sbi@@UAE@XZ
// FUNCTION: PMR 0x004AE990 sym=?GetSignal@Message@impl@net@sbi@@
// FUNCTION: PMR 0x004AE9A0 sym=??_GMessage@impl@net@sbi@@UAEPAXI@Z
// FUNCTION: PMR 0x004AE9C0 sym=??_EMessageSignal@impl@net@sbi@@W3AEPAXI@Z
// FUNCTION: PMR 0x004AE9D0 sym=??_GMessageSignal@impl@net@sbi@@UAEPAXI@Z
