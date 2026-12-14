#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include <stdio.h>
#line 6 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\NavPoints_Process.cpp"

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };
class Vector;
class DynamicObjectManager_Process : public Process_Base
{
public:
    int RegisterNewType();
    virtual u32 AddObjectRadius(u32 type, void* object, const Vector* pos, const Vector* vel, float radius);
};

struct NavPoint
{
    int m_tile;
    u8 pad4[0x20 - 0x4];
    u8 m_pos[0x10];
    u32 m_outCount;
    u8 pad34[sizeof(void*)];
    int* m_out;
    u32 m_childCount;
    int* m_children;
    float m_radius;
    u16 m_kind;
    u8 pad4a[0x58 - 0x4A];
    u32 m_flags;
    u8 pad5c[0x60 - 0x5C];
    NavPoint* m_next;
    u8 pad64[0x70 - 0x64];
    float m_dist;
    u8 pad74[4];
    u16 m_depth;
    u8 pad7a[0x80 - 0x7A];
};
struct NavHolder
{
    NavPoint* m_points;
    u32 m_count;
    u32 m_firstWayPoint;
};

class World_Process : public Process_Base { public: NavHolder* GetNavHolder(); };
class NavPoints_Process : public Process_Base
{
public:
    NavPoints_Process();
    virtual ~NavPoints_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    bool Init(u8 mode, u32 count);
    void ReleaseNavHolder();
#if !defined(_MSC_VER)
    void Destroy();
#endif
    char IsLinked(int from, int to);
    u32 GetFirstWayPoint();
    void UseMainRouteOnly();
    void SetGlobalNavHolder(NavHolder* holder);
    void SetFlags(NavPoint* p, u32 flags);
    void ClearFlags(NavPoint* p, u32 flags);
    u32 TestFlags(NavPoint* p, u32 flags);
    void OpenList_Push(NavPoint* p);
    void ClosedList_Push(NavPoint* p);
    void InitDistanceFromStartingLine(NavPoint* p, u16 depth);
    virtual void Heartbeat(ProcessManager* mgr);
    NavPoint* GetNavPoint(int i)
    {
        NavPoint* p = 0;
        if (m_navHolder && i >= 0 && i < (int)m_navHolder->m_count)
            p = &m_navHolder->m_points[i];
        return p;
    }
    Process_Base* m_1c;
    DynamicObjectManager_Process* m_20;
    Process_Base* m_24;
    NavHolder* m_navHolder;
    u8 m_2c;
    u8 m_2d;
    u8 pad2e[0x30 - 0x2E];
    NavPoint* m_openList;
    NavPoint* m_closedList;
    u32* m_38;
    u32 m_3c;
    u8 m_40;
    u8 pad41[3];
    float m_44;
    u8 pad48[0x148 - 0x48];
    u16 m_148;
    u8 pad14a[2];
    int m_bitMask;
};
// FUNCTION: PMR 0x00442D40 // PSP: NavPoints_Process::NavPoints_Process()
NavPoints_Process::NavPoints_Process() : Process_Base(0x128BA3DA, "Navpoints")
{
    m_navHolder = 0;
    m_38 = 0;
}

// FUNCTION: PMR 0x004434C0
NavPoints_Process::~NavPoints_Process()
{
    if (m_38) {
        sbi::Memory::Deallocate(m_38);
        m_38 = 0;
    }
}

// FUNCTION: PMR 0x00442D90 // PSP: NavPoints_Process::ProcessAdded(ProcessManager*, Process_Base*)
void NavPoints_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_2c = 0;
        m_1c = mgr->GetProcess(0x129936DD);
        m_20 = (DynamicObjectManager_Process*)mgr->GetProcess(0x128B2EBC);
        if (m_20 && m_bitMask == 0)
            m_bitMask = m_20->RegisterNewType();
        m_24 = mgr->GetProcess(0x128C8D77);
    } else {
        switch (p->m_id) {
        case 0x129936DD:
            m_1c = p;
            break;
        case 0x128C8D77:
            m_24 = p;
            break;
        case 0x128B2EBC:
            m_20 = (DynamicObjectManager_Process*)p;
            if (m_bitMask == 0)
                m_bitMask = m_20->RegisterNewType();
            break;
        }
    }
    if (!m_active)
        Heartbeat(mgr);
}

// FUNCTION: PMR 0x00443520
bool NavPoints_Process::Init(u8 mode, u32 count)
{
    bool r = false;
    if (m_38) {
        sbi::Memory::Deallocate(m_38);
        m_38 = 0;
    }
    m_bitMask = 0;
    m_38 = (u32*)sbi::Memory::Allocate(count * 4, __FILE__, 0x54, 0x20);
    if (m_38) {
        m_3c = count;
        m_2d = mode;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00442E40 // PSP: NavPoints_Process::Render(ProcessManager*)
void NavPoints_Process::Render(ProcessManager* mgr)
{
}

// FUNCTION: PMR 0x00442EA0 // PSP: NavPoints_Process::IsLinked(int, int)
char NavPoints_Process::IsLinked(int from, int to)
{
    char linked = 0;
    if (from >= 0 && to >= 0)
    {
        if (from == to)
            linked = 1;
        else
        {
            for (u8 i = 0; i < m_navHolder->m_points[from].m_childCount; i++)
            {
                if (m_navHolder->m_points[from].m_children[i] == to)
                {
                    linked = 1;
                    break;
                }
            }
        }
    }
    return linked;
}

// FUNCTION: PMR 0x00442F30 // PSP: NavPoints_Process::GetFirstWayPoint()
u32 NavPoints_Process::GetFirstWayPoint()
{
    return m_navHolder->m_firstWayPoint;
}

// FUNCTION: PMR 0x00442F40 // PSP: NavPoints_Process::UseMainRouteOnly()
void NavPoints_Process::UseMainRouteOnly()
{
    m_2c = 1;
}

// FUNCTION: PMR 0x00442F50 // PSP: NavPoints_Process::SetGlobalNavHolder(NavHolder*)
void NavPoints_Process::SetGlobalNavHolder(NavHolder* holder)
{
    if (m_navHolder && m_navHolder != holder)
    {
        ReleaseNavHolder();
        m_navHolder = 0;
    }
    if (m_navHolder != holder)
    {
        m_navHolder = holder;
        if (holder)
        {
            for (size_t i = 0; i < m_navHolder->m_count; i++)
                m_38[i] = m_20->AddObjectRadius(m_bitMask, (void*)i, 0, (const Vector*)m_navHolder->m_points[i].m_pos,
                                                m_navHolder->m_points[i].m_radius);
            m_active = 1;
        }
    }
}

// FUNCTION: PMR 0x00443010 // PSP: NavPoints_Process::SetFlags(NavPoint*, unsigned int)
void NavPoints_Process::SetFlags(NavPoint* p, u32 flags)
{
    p->m_flags |= flags;
}

// FUNCTION: PMR 0x00443020 // PSP: NavPoints_Process::ClearFlags(NavPoint*, unsigned int)
void NavPoints_Process::ClearFlags(NavPoint* p, u32 flags)
{
    p->m_flags &= ~flags;
}

// FUNCTION: PMR 0x00443030 // PSP: NavPoints_Process::TestFlags(NavPoint*, unsigned int)
u32 NavPoints_Process::TestFlags(NavPoint* p, u32 flags)
{
    return p->m_flags & flags;
}

// FUNCTION: PMR 0x004430E0 // PSP: NavPoints_Process::OpenList_Push(NavPoint*)
void NavPoints_Process::OpenList_Push(NavPoint* p)
{
    p->m_next = m_openList;
    m_openList = p;
    SetFlags(p, 2);
}

// FUNCTION: PMR 0x00443100 // PSP: NavPoints_Process::ClosedList_Push(NavPoint*)
void NavPoints_Process::ClosedList_Push(NavPoint* p)
{
    p->m_next = m_closedList;
    m_closedList = p;
    SetFlags(p, 4);
}

// FUNCTION: PMR 0x004434A0 // PSP: NavPoints_Process::Shutdown(ProcessManager*)
bool NavPoints_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x004434B0 // PSP: NavPoints_Process::Startup(ProcessManager*)
bool NavPoints_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x004437C0 // PSP: NavPoints_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void NavPoints_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        if (m_navHolder)
            ReleaseNavHolder();
        m_1c = 0;
        m_24 = 0;
        m_20 = 0;
        m_active = 0;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x129936DD:
            m_1c = 0;
            break;
        case 0x128C8D77:
            m_24 = 0;
            m_active = 0;
            break;
        case 0x128B2EBC:
            m_20 = 0;
            m_active = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x00443580 // PSP: NavPoints_Process::Heartbeat(ProcessManager*)
void NavPoints_Process::Heartbeat(ProcessManager* mgr)
{
    char msg[256];
    NavHolder* h = 0;
    if (m_active || !m_20 || !m_24)
        return;
    NavHolder* holder = ((World_Process*)m_24)->GetNavHolder();
    if (m_navHolder && m_navHolder != holder)
        ReleaseNavHolder();
    m_navHolder = holder;
    if (!holder)
        return;
    size_t i;
    for (i = 0; i < m_navHolder->m_count; i++)
        m_38[i] = m_20->AddObjectRadius(m_bitMask, (void*)i, 0, (const Vector*)m_navHolder->m_points[i].m_pos, m_navHolder->m_points[i].m_radius);
    m_active = 1;
    m_40 = 0;
    if (m_2d) {
        size_t start = m_navHolder->m_count;
        for (i = 0; i < m_navHolder->m_count; i++) {
            m_navHolder->m_points[i].m_dist = 0.0f;
            m_navHolder->m_points[i].m_depth = 0xFFFF;
            if (m_navHolder->m_points[i].m_kind & 8)
                start = i;
        }
        if (start < m_navHolder->m_count) {
            m_40 = 1;
            for (i = 0; i < m_navHolder->m_count; i++) {
                h = m_navHolder;
                if (!h->m_points[i].m_outCount || !h->m_points[i].m_childCount)
                    sprintf(msg, "Error: Tile %d -- Race nav points must have at least one link in and one link out!", m_navHolder->m_points[i].m_tile);
            }
            m_navHolder->m_points[start].m_depth = 0;
            m_148 = 1;
            for (i = 0; i < m_navHolder->m_points[start].m_outCount; i++) {
                int idx = m_navHolder->m_points[start].m_out[i];
                if (idx != -0x8000)
                    InitDistanceFromStartingLine(GetNavPoint(idx), 1);
            }
            for (i = 0; i < m_navHolder->m_count; i++) {
                if (m_navHolder->m_points[i].m_depth)
                    m_navHolder->m_points[i].m_depth = m_148 - m_navHolder->m_points[i].m_depth + 1;
            }
            m_44 = GetNavPoint(m_navHolder->m_points[start].m_children[0])->m_dist;
        }
    }
    m_active = 1;
}

#if !defined(_MSC_VER)
void NavPoints_Process::Destroy()
{
    if (m_38) {
        sbi::Memory::Deallocate(m_38);
        m_38 = 0;
    }
}

static_assert(sizeof(void*) != 8 || (sizeof(NavPoint) == 0xA0 && __builtin_offsetof(NavPoint, m_out) == 0x40 && __builtin_offsetof(NavPoint, m_radius) == 0x58
              && __builtin_offsetof(NavPoint, m_flags) == 0x6C && __builtin_offsetof(NavPoint, m_next) == 0x78 && __builtin_offsetof(NavPoint, m_depth) == 0x94
              && __builtin_offsetof(NavHolder, m_count) == 8), "NavPoint / NavHolder (pmr/PackRecords_Course.h)");
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(NavPoints_Process, m_active) == PMR_NAVPROC_ACTIVE && __builtin_offsetof(NavPoints_Process, m_1c) == PMR_NAVPROC_1C
              && __builtin_offsetof(NavPoints_Process, m_navHolder) == PMR_NAVPROC_HOLDER && __builtin_offsetof(NavPoints_Process, m_2d) == PMR_NAVPROC_2D
              && __builtin_offsetof(NavPoints_Process, m_38) == PMR_NAVPROC_HANDLES
              && __builtin_offsetof(NavPoints_Process, m_openList) == PMR_NAVPROC_OPEN && __builtin_offsetof(NavPoints_Process, m_closedList) == PMR_NAVPROC_CLOSED
              && __builtin_offsetof(NavPoint, m_flags) == PMR_NAVPOINT_FLAGS && __builtin_offsetof(NavPoint, m_next) == PMR_NAVPOINT_NEXT
              && __builtin_offsetof(NavPoint, m_out) + sizeof(void*) == PMR_NAVPOINT_LINKS_END
              && __builtin_offsetof(NavPoints_Process, m_40) == PMR_NAVPROC_40 && __builtin_offsetof(NavPoints_Process, pad48) == PMR_NAVPROC_VISITED
              && __builtin_offsetof(NavPoints_Process, m_148) == PMR_NAVPROC_148 && __builtin_offsetof(NavPoints_Process, m_bitMask) == PMR_NAVPROC_BITMASK
              && sizeof(NavPoints_Process) == PMR_SIZEOF_NavPoints_Process
              && sizeof(NavPoint) == PMR_SIZEOF_NavPoint, "NavPoints_Process (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
