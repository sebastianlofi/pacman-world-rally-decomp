#include "pmr/types.h"
#include "pmr/ViewSize.h"

struct Src4A74C0
{
    u8 pad0[0x20];
    u32 m_20;
};
struct Desc4A74C0
{
    u8 m_0;
    u8 m_type;
    u8 pad2[PMR_VIEW_SIZE(0x12, 0x1E)];
    Src4A74C0* m_xform;
};
struct AABB_Base
{
    void Set(const Src4A74C0* s);
    void Scale(const void* m);
    u8 pad0[0x20];
    u32 m_20;
};

namespace CollisionLib { class CollisionNode
{
public:
    u8 pad0[0x10];
    u8 m_xform[0x70];
    Desc4A74C0* m_desc;
    u8 pad84[PMR_VIEW_SIZE(0x1C, 0x28)];
    u8 m_hasType;
    u8 padA1[3];
    int m_typeOverride;
    u8 padA8[PMR_VIEW_SIZE(0x1A0 - 0xA8, 0x1C0 - 0xB8)];
    AABB_Base m_world;
    int Type() { if (m_hasType) return m_typeOverride; return m_desc->m_type; }
    AABB_Base* GetBoundingBox(int unused);
}; }

// FUNCTION: PMR 0x004A74C0 // PSP: CollisionLib::CollisionNode::GetBoundingBox(const Matrix*)
AABB_Base* CollisionLib::CollisionNode::GetBoundingBox(int)
{
    int type = Type();
    AABB_Base* m = &m_world;
    if (type != 8)
    {
        Src4A74C0* s = m_desc->m_xform;
        m->Set(s);
        m->m_20 = s->m_20;
    }
    else
        m->Set(m_desc->m_xform);
    m->Scale(m_xform);
    return m;
}

struct Poly4AC460 { u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)]; u16 m_stamp; u8 pad1a[PMR_VIEW_SIZE(6, 0xA)]; };
struct World4AC460 { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x58)]; Poly4AC460* m_polys; u8 pad50[PMR_VIEW_SIZE(8, 0x10)]; int m_mode; };
struct Node4AC460 { u8 pad0[PMR_VIEW_SIZE(0x28, 0x30)]; u32* m_polys; u32 m_count; };
struct Shape4AC460 { u8 pad0[PMR_VIEW_SIZE(0xB0, 0xC0)]; u32 m_b0, m_b4, m_b8, m_bc, m_c0, m_c4, m_c8; };
namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; class CollisionHistory; }
extern CollisionLib::CollisionGrid* gCollisionGrid;
extern CollisionLib::CollisionProcess_Base* gCollisionProcess;
extern CollisionLib::CollisionHistory* gCollisionHistory;
extern u16 iCurrentSweep;
bool OverlapMesh4AAD20(Shape4AC460* s, Node4AC460* n, __w64 int f);
bool OverlapPoly4A8B10(Shape4AC460* s, Poly4AC460* p, __w64 int f);

// FUNCTION: PMR 0x004AC460 // PSP: OBoxHitsCellZeroTime(const CollisionLib::OBox*, CollisionLib::CollisionCell*, CollisionLib::CollisionInfo*)
bool OBoxHitsCellZeroTime(Shape4AC460* s, Node4AC460* node, __w64 int f)
{
    bool r = false;
    World4AC460* w = ((World4AC460*&)gCollisionGrid);
    if (w)
    {
        s->m_b0 = 0;
        s->m_b4 = 0;
        s->m_b8 = 0;
        s->m_c0 = 0;
        s->m_c4 = 0;
        s->m_c8 = 0;
        if (w->m_mode == 1)
            return OverlapMesh4AAD20(s, node, f);
        for (u32 i = 0; i < node->m_count; i++)
        {
            Poly4AC460* p = &w->m_polys[node->m_polys[i]];
            if (p->m_stamp != iCurrentSweep)
            {
                p->m_stamp = iCurrentSweep;
                r = OverlapPoly4A8B10(s, p, f);
                if (r)
                    return true;
            }
        }
    }
    return r;
}

bool OverlapMeshPrims4AADC0(Shape4AC460* s, Node4AC460* n, __w64 int f);
// FUNCTION: PMR 0x004AC520
bool OBoxHitsCell4AC520(Shape4AC460* s, Node4AC460* node, __w64 int f)
{
    bool r = false;
    World4AC460* w = ((World4AC460*&)gCollisionGrid);
    if (w)
    {
        s->m_b0 = 0;
        s->m_b4 = 0;
        s->m_b8 = 0;
        s->m_c0 = 0;
        s->m_c4 = 0;
        s->m_c8 = 0;
        if (w->m_mode == 1)
            return OverlapMeshPrims4AADC0(s, node, f);
        for (u32 i = 0; i < node->m_count; i++)
        {
            Poly4AC460* p = &w->m_polys[node->m_polys[i]];
            if (p->m_stamp != iCurrentSweep)
            {
                p->m_stamp = iCurrentSweep;
                r = OverlapPoly4A8B10(s, p, f);
                if (r)
                    return true;
            }
        }
    }
    return r;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(CollisionLib::CollisionNode, m_desc) == 0x80 && __builtin_offsetof(CollisionLib::CollisionNode, m_hasType) == 0xB0
    && __builtin_offsetof(CollisionLib::CollisionNode, m_world) == 0x1C0, "revisit2_r4.cpp's CollisionNode view");
#endif
