#include "pmr/types.h"
#include "pmr/GFX_Base.h"
#include <math.h>
#include "pmr/ViewSize.h"

struct Ring4B3690
{
    u8 pad[PMR_VIEW_SIZE(0x10, 0x14)];
    u32 m_size;
    u32 m_start;
    u32 m_len;
};
PMR_SIZE(Ring4B3690, PMR_VIEW_SIZE(0x1C, 0x20));
namespace sbi { class DistributedInterval
{
public:
    u8 pad[PMR_VIEW_SIZE(0x4E20, 0x5DC0)];
    Ring4B3690 m_rings[10];
    bool DoInterval(int slot, u32 addr);
}; }

// FUNCTION: PMR 0x004B3690 // PSP: sbi::DistributedInterval::DoInterval(unsigned int, unsigned int)
bool sbi::DistributedInterval::DoInterval(int slot, u32 addr)
{
    bool res = false;
#if defined(_MSC_VER)
    Ring4B3690* r = &m_rings[slot];
#else
    Ring4B3690* r = &m_rings[slot & 0x7FFFFFFF];
#endif
    u32 a = addr & 0xBFFFFFFF;
    if (r->m_start != 0xFFFFFFFF) {
        u32 start = r->m_start;
        if ((a >= r->m_start && a < r->m_len + r->m_start) ||
            (r->m_len + start > r->m_size && a < r->m_len - r->m_size + start))
            res = true;
    }
    return res;
}

// FUNCTION: PMR 0x004B3880 // PSP: Wrap_s32(int, int, int)
int Wrap_s32(int v, int lo, int hi)
{
    int r = v;
    if (hi - lo + 1 != 0) {
        if (v < lo)
            r = hi - (lo - v - 1) % (hi - lo + 1);
        else if (v > hi)
            r = (v - hi - 1) % (hi - lo + 1) + lo;
    }
    return r;
}
