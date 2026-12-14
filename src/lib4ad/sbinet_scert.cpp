#include "lib4ad/sbinet_library.hh"

namespace sbi {
template <bool __dummy> struct _Bit_count { static unsigned char _S_bit_count[256]; };
template <bool __dummy> struct _First_one { static unsigned char _S_first_one[256]; };
// GLOBAL: PMR 0x0050B7B0
template <bool __dummy> unsigned char _Bit_count<__dummy>::_S_bit_count[256] = {
    0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8,
};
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
    int Count() const
    {
        int n = 0;
        for (const u8* p = (const u8*)&m_bits; p < (const u8*)(&m_bits + 1); p++)
            n += sbi::_Bit_count<true>::_S_bit_count[*p];
        return n;
    }
    __forceinline u32 First() const
    {
        u32 m = m_bits;
        if (m) {
            for (u32 b = 0; b < 4; b++) {
                if ((u8)m)
                    return sbi::_First_one<true>::_S_first_one[(u8)m] + b * 8;
                m >>= 8;
            }
        }
        return 32;
    }
};

struct sbi::net::ClientSet {
    u32 m_valid;
    Mask32 m_mask;
    ClientSet(u32 valid, u32 bits)
    {
        m_valid = valid;
        m_mask.m_bits = bits;
    }
};
struct SdkGroup {
    Mask32 m_mask;
    u32 m_4[7];
    u32 m_20;
    int m_count;
};
struct SdkTarget {
    int m_kind;
    SdkGroup m_group;
};
extern "C" void SdkInitGroup(SdkGroup* g);

// FUNCTION: PMR 0x004B00D0
sbi::net::ClientSet sbi::net::impl::scert::GetClientSet(const SdkTarget& s)
{
    u32 valid = 1;
    u32 bits = 0;
    if (s.m_kind == -1) {
        valid = 0;
    } else if (s.m_kind == 0x100) {
        valid = 1;
        bits = s.m_group.m_mask.m_bits;
    } else {
        bits = 1 << s.m_kind;
    }
    return sbi::net::ClientSet(valid, bits);
}

// FUNCTION: PMR 0x004B0120
SdkTarget sbi::net::impl::scert::GetClientList(const sbi::net::ClientSet& t)
{
    SdkTarget r;
    if (t.m_valid == 0) {
        r.m_kind = -1;
    } else {
        Mask32 m = t.m_mask;
        if (m.Count() == 1) {
            r.m_kind = m.First();
        } else {
            r.m_kind = 0x100;
            SdkInitGroup(&r.m_group);
            r.m_group.m_mask = t.m_mask;
            r.m_group.m_20 = 0;
            r.m_group.m_count = m.Count();
        }
    }
    return r;
}

struct SdkSendParams {
#if defined(_MSC_VER)
    u32 m_0;
    u32 m_4;
    u32 m_8;
#else
    __w64 unsigned int m_0;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
#endif
};
extern "C" int SdkInitSendParams(SdkSendParams* p);
extern "C" int SdkSend(SdkSendParams* p);
#if defined(_MSC_VER)
// FUNCTION: PMR 0x004B0210
void NetSystem::SetMemoryCallbacks(u32 a, u32 b, u32 c)
#else
void NetSystem::SetMemoryCallbacks(__w64 unsigned int a, __w64 unsigned int b, __w64 unsigned int c)
#endif
{
    SdkSendParams p;
    SdkInitSendParams(&p);
    p.m_0 = a;
    p.m_4 = b;
    p.m_8 = c;
    SdkSend(&p);
}
