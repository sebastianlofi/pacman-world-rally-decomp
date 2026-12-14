#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Matrix.h"

struct R6Shape { u8 m_0; u8 pad1; u16 m_2; u8 pad4[0xC]; Vector m_pos; };
struct R6Part
{
    u8 m_0;
    u8 m_type;
    u8 pad2[2];
    u32 m_4;
    R6Shape* m_8;
    u8 padc[PMR_VIEW_SIZE(4, 0x8)];
    float m_10;
    union { float m_14; void* m_14p; };
};
struct R6PartGroup { __w64 unsigned int m_key; int m_count; R6Part* m_parts; };
struct R6PartSet { u32 m_count; R6PartGroup* m_groups; };
struct R6PartList { u32 m_0; R6PartSet m_set; };
struct R6BodyDesc
{
    u8 pad0[PMR_VIEW_SIZE(8, 0x10)];
    R6PartList* m_8;
    R6PartList* m_c;
    bool FindParts(int which, R6PartSet*& out)
    {
        R6PartList* l;
        switch (which)
        {
        case 0: l = m_8; break;
        case 1: l = m_c; break;
        default: return false;
        }
        out = l ? &l->m_set : 0;
        return true;
    }
};

namespace CollisionLib { class CollisionNode; }
class R6BodyHooks
{
public:
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void PartXform(CollisionLib::CollisionNode* it, u32 id, const void** out);
    virtual void V6();
    virtual const void* ShapeXform(u32 id);
};
class R6PartFilter
{
public:
    virtual void V0();
    virtual u32 Filter(__w64 unsigned int key);
};
class R6Body
{
public:
    u8 pad0[0x70];
    int m_70;
    u8 pad74[6];
    u8 m_7a;
    u8 m_7b;
    u8 pad7c[4];
    u32 m_80;
    R6BodyHooks* m_84;
    R6BodyDesc* m_88;
    R6PartSet* Parts()
    {
        R6PartSet* set = 0;
        R6PartSet* found;
        if (m_88 && m_88->FindParts(m_70, found))
            set = found;
        return set;
    }
};

namespace CollisionLib { class CollisionNode
{
public:
    R6Body* m_owner;
    bool m_active;
    u8 pad5[PMR_VIEW_SIZE(0xB, 0x7)];
    Vector m_scale;
    float m_max;
    __w64 unsigned int m_24;
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
    u8 pad28[8];
#endif
    Matrix m_xform;
    int m_index;
    int m_part;
    u32 m_group;
    u32 m_filter;
    R6Part* m_cur;
    R6PartFilter* m_keys;
    u8 m_88;
    u8 pad89[PMR_VIEW_SIZE(0x17, 0x1F)];
    u8 m_hasType;
    bool InitNext(u32 mask);
}; }

// FUNCTION: PMR 0x004A7230
float R6Max(float a, float b) { return a > b ? a : b; }

// FUNCTION: PMR 0x004A7250 // PSP: CollisionLib::CollisionNode::InitNext(unsigned int)
bool CollisionLib::CollisionNode::InitNext(u32 mask)
{
    m_cur = 0;
    R6PartSet* set = m_owner->Parts();
    const void* xform = 0;
    while (!m_cur || !m_active)
    {
        if (set)
        {
            m_index++;
            m_part++;
            while (m_group < set->m_count && m_part >= set->m_groups[m_group].m_count)
            {
                m_group++;
                m_part = 0;
            }
            if (m_group < set->m_count && m_part < set->m_groups[m_group].m_count)
                m_cur = &set->m_groups[m_group].m_parts[m_part];
        }
        m_active = m_cur != 0;
        if (!m_active)
            return false;
        m_filter = m_owner->m_7a ? m_owner->m_80 : m_keys->Filter(set->m_groups[m_group].m_key);
        if (!(mask & m_filter))
        {
            m_cur = 0;
            continue;
        }
        float scale = m_cur->m_10;
        m_24 = 0;
        m_scale.x = m_scale.y = m_scale.z = scale;
        xform = 0;
        if (m_cur->m_0 && m_owner->m_84)
            m_owner->m_84->PartXform(this, m_cur->m_4, &xform);
        if (m_scale.MagnitudeSquared() == 0.0f)
            m_cur = 0;
    }
    Vector pos(0, 0, 0, 1.0f);
    if (m_cur->m_8)
    {
        pos = m_cur->m_8->m_pos;
        if (!xform && m_cur->m_8->m_0 && m_owner->m_84)
            xform = m_owner->m_84->ShapeXform(m_cur->m_8->m_2);
    }
    if (!xform)
        xform = m_owner;
    pos *= m_scale;
    m_xform = *(const Matrix*)xform;
    ((Vector*)m_xform.m[3])->Transform(pos, *(const Matrix*)xform);
    m_xform.m[3][3] = 1.0f;
    m_88 = 0;
    m_hasType = 0;
    m_max = R6Max(R6Max(m_scale.x, m_scale.y), m_scale.z);
    return m_active;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(CollisionLib::CollisionNode, m_24) == 0x28 && __builtin_offsetof(CollisionLib::CollisionNode, m_xform) == 0x30
    && __builtin_offsetof(CollisionLib::CollisionNode, m_keys) == 0x88 && __builtin_offsetof(CollisionLib::CollisionNode, m_hasType) == 0xB0,
    "r6_bodyiter.cpp's CollisionNode view");
#endif
