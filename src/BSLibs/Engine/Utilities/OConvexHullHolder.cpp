#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/OShapeHolders.h"
#line 5 "C:\\Projects_PMR\\BSLibs\\Engine\\Utilities\\OConvexHullHolder.cpp"

void* operator new(size_t size, const char* file, int line);

struct OConvexHull {
    u8 pad0[0x300];
    ConvexHull* m_owner;
    u8 pad304[0x3E0 - 0x304];
};

// FUNCTION: PMR 0x004B3C90
OConvexHullHolder::OConvexHullHolder() : m_items(0) {}

// FUNCTION: PMR 0x004B3CA0 // PSP: OConvexHullHolder::Destroy()
void OConvexHullHolder::Destroy()
{
    if (m_items) {
        operator delete[](m_items);
        m_items = 0;
    }
}

// FUNCTION: PMR 0x004B3CC0 // PSP: OConvexHullHolder::Init()
void OConvexHullHolder::Init()
{
    for (u32 i = 0; i < m_count; i++)
        m_items[i].m_owner = 0;
}

// FUNCTION: PMR 0x004B3CF0 // PSP: OConvexHullHolder::Get(ConvexHull*)
OConvexHull* OConvexHullHolder::Get(ConvexHull* owner)
{
    OConvexHull* r = 0;
    for (u32 i = 0; i < m_count && !r; i++) {
        if (m_items[i].m_owner == 0) {
            m_items[i].m_owner = owner;
            r = &m_items[i];
        }
    }
    return r;
}

// FUNCTION: PMR 0x004B3D40
void OConvexHullHolder::Release(OConvexHull* hull)
{
    if (hull)
        hull->m_owner = 0;
}

// FUNCTION: PMR 0x004B3D60 // PSP: OConvexHullHolder::~OConvexHullHolder() (Destroy inlined)
OConvexHullHolder::~OConvexHullHolder()
{
    Destroy();
}

// FUNCTION: PMR 0x004B3D80
bool OConvexHullHolder::Create(u32 count)
{
    bool ok = false;
    if (m_items) {
        operator delete[](m_items);
        m_items = 0;
    }
    m_items = (OConvexHull*)operator new(count * sizeof(OConvexHull), __FILE__, 0x45);
    if (m_items) {
        m_count = count;
        ok = true;
    }
    return ok;
}
