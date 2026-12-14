#include "pmr/types.h"
#include <string.h>
#include "pmr/ViewSize.h"

struct HandleA4B3790 { u32* m_owner; u32 m_used; u32 m_8, m_c, m_10; };
struct HandleB4B3790 { u32* m_owner; u32 m_used; u32 m_8, m_c, m_10, m_14, m_18; };

namespace sbi { class DistributedInterval
{
public:
    HandleA4B3790 m_a[1000];
    HandleB4B3790 m_b[10];
    u32 m_firstFreeA;
    u32 m_firstFreeB;
    u32 m_bCount;
    u32 m_aCount;

    void DeleteObject(u32 id);
}; }

// FUNCTION: PMR 0x004B3790 // PSP: sbi::DistributedInterval::DeleteObject(unsigned int)
void sbi::DistributedInterval::DeleteObject(u32 id)
{
    if (id != 0xFFFFFFFF)
    {
        if (id < m_firstFreeA)
            m_firstFreeA = id;
        m_aCount--;
        HandleA4B3790* h = &m_a[id & 0xBFFFFFFF];
        *h->m_owner = 0;
        memset(h, 0, PMR_VIEW_SIZE(12, 16));
    }
}
