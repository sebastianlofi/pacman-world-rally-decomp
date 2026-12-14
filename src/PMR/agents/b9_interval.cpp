#include "pmr/types.h"
#include <string.h>

namespace sbi {

struct DIObject { u32* m_owner; u32 m_used; u32 m_interval; u32 m_c, m_10; };
struct DIGroup { u32* m_owner; u32 m_interval; u32 m_newInterval; u32 m_c, m_10, m_14, m_18; };

class DistributedInterval
{
public:
    DIObject m_objects[1000];
    DIGroup m_groups[10];
    u32 m_firstFreeObject;
    u32 m_firstFreeGroup;
    u32 m_groupCount;
    u32 m_objectCount;

    void DeleteGroup(u32 id);
    void SetGroupInterval(u32 id, u32 interval);
    u32 GetGroupInterval(u32 id);
    void SetObjectInterval(u32 id, u32 interval);
    u32 GetObjectInterval(u32 id);
};

}

// FUNCTION: PMR 0x004B35C0 // PSP: sbi::DistributedInterval::DeleteGroup(unsigned int)
void sbi::DistributedInterval::DeleteGroup(u32 id)
{
    if (id != 0xFFFFFFFF) {
        if (id < m_firstFreeGroup)
            m_firstFreeGroup = id;
        m_groupCount--;
        DIGroup* g = &m_groups[id & 0x7FFFFFFF];
        *g->m_owner = 0;
        memset(g, 0, sizeof(DIGroup));
    }
}

// FUNCTION: PMR 0x004B3650 // PSP: sbi::DistributedInterval::SetGroupInterval(unsigned int, unsigned int)
void sbi::DistributedInterval::SetGroupInterval(u32 id, u32 interval) { m_groups[id & 0x7FFFFFFF].m_newInterval = interval; }

// FUNCTION: PMR 0x004B3670 // PSP: sbi::DistributedInterval::GetGroupInterval(unsigned int)
u32 sbi::DistributedInterval::GetGroupInterval(u32 id) { return m_groups[id & 0x7FFFFFFF].m_interval; }

// FUNCTION: PMR 0x004B37D0 // PSP: sbi::DistributedInterval::SetObjectInterval(unsigned int, unsigned int)
void sbi::DistributedInterval::SetObjectInterval(u32 id, u32 interval) { m_objects[id & 0xBFFFFFFF].m_interval = interval; }

// FUNCTION: PMR 0x004B37F0 // PSP: sbi::DistributedInterval::GetObjectInterval(unsigned int)
u32 sbi::DistributedInterval::GetObjectInterval(u32 id) { return m_objects[id & 0xBFFFFFFF].m_interval; }
