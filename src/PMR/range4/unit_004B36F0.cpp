#include "pmr/types.h"
#include <string.h>
#include "pmr/Singleton.h"

namespace Gfx { class Display; class DrawCmdManager; class LightStateManager; class RenderStateManager; class Viewport; class GFX_Base { public: static Display* m_pDisplay; static DrawCmdManager* m_pDrawCmdManager; static LightStateManager* m_pLightManager; static RenderStateManager* m_pRenderStateManager; static Viewport* m_pView; }; }
struct Rec4B3540 { u32* m_owner; u32 m_a; u32 m_b; u32 m_c[4]; };
struct Rec4B36F0 { u32* m_owner; u32 m_a; u32 m_b; u32 m_c; u32 m_10; };
namespace sbi { class DistributedInterval
{
public:
    Rec4B36F0 m_recs[1000];
    Rec4B3540 m_recs2[10];
    u32 m_free;
    u32 m_free2;
    u32 m_used2;
    u32 m_used;
    void CreateObject(u32* owner, u32 a, u32 b, u32 c);
    void Alloc2(u32* owner, u32 a, u32 b);
}; }
// FUNCTION: PMR 0x004B36F0 // PSP: sbi::DistributedInterval::CreateObject(unsigned int*, sbi::DICIntervalType, unsigned int, unsigned int)
void sbi::DistributedInterval::CreateObject(u32* owner, u32 a, u32 b, u32 c)
{
    m_used++;
    u32 h = m_free;
    Rec4B36F0* r = &m_recs[h & ~0x40000000];
    r->m_a = a;
    r->m_b = b;
    r->m_c = c;
    r->m_owner = owner;
    u32 i = m_free & ~0x40000000;
    while (m_recs[++i].m_a != 0)
        ;
    m_free = i | 0x40000000;
    *owner = h;
}

// FUNCTION: PMR 0x004B3540
void sbi::DistributedInterval::Alloc2(u32* owner, u32 a, u32 b)
{
    m_used2++;
    u32 h = m_free2;
    Rec4B3540* r = &m_recs2[h & ~0x80000000];
    r->m_a = a;
    r->m_b = b;
    r->m_owner = owner;
    u32 i = m_free2 & ~0x80000000;
    while (m_recs2[++i].m_a != 0)
        ;
    m_free2 = i | 0x80000000;
    *owner = h;
}
