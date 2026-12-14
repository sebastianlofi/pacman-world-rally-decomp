#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/OShapeHolders.h"
#include "pmr/ViewSize.h"
#line 6 "C:\\Projects_PMR\\BSLibs\\Engine\\Utilities\\OBoxHolder.cpp"

void* operator new(size_t size, const char* file, int line);

namespace CollisionLib {
class OBox {
public:
    u8 pad0[0x9D];
    u8 m_used;
    u8 pad9E[PMR_VIEW_SIZE(0xF0 - 0x9E, 0x100 - 0x9E)];
};
}
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(CollisionLib::OBox) == 0x100, "OBoxHolder's OBox: the real OBox natively");
#endif
using CollisionLib::OBox;

// FUNCTION: PMR 0x004B3B50
OBoxHolder::OBoxHolder() : m_items(0) {}

// FUNCTION: PMR 0x004B3B60 // PSP: OBoxHolder::Destroy()
void OBoxHolder::Destroy()
{
    if (m_items) {
        operator delete[](m_items);
        m_items = 0;
    }
}

// FUNCTION: PMR 0x004B3B80 // PSP: OBoxHolder::Init()
void OBoxHolder::Init()
{
    for (u32 i = 0; i < m_count; i++)
        m_items[i].m_used = 0;
}

// FUNCTION: PMR 0x004B3BB0 // PSP: OBoxHolder::Get()
OBox* OBoxHolder::Get()
{
    OBox* r = 0;
    for (u32 i = 0; i < m_count && !r; i++) {
        if (m_items[i].m_used == 0) {
            m_items[i].m_used = 1;
            r = &m_items[i];
        }
    }
    return r;
}

// FUNCTION: PMR 0x004B3BF0
void OBoxHolder::Free(OBox* box)
{
    if (box)
        box->m_used = 0;
}

// FUNCTION: PMR 0x004B3C10 // PSP: OBoxHolder::~OBoxHolder() (Destroy inlined)
OBoxHolder::~OBoxHolder()
{
    Destroy();
}

// FUNCTION: PMR 0x004B3C30 // PSP: OBoxHolder::Create(unsigned int)
bool OBoxHolder::Create(u32 count)
{
    bool ok = false;
    if (m_items) {
        operator delete[](m_items);
        m_items = 0;
    }
    m_items = (OBox*)operator new(count * sizeof(OBox), __FILE__, 0x21);
    if (m_items) {
        m_count = count;
        ok = true;
    }
    return ok;
}
