#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include <string.h>

struct Unk4A7130 { __w64 int m_0; };
struct Tbl4A7130 { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; Unk4A7130* m_8; Unk4A7130* m_c; };   // Script_CollisionProperties
class Sink4A7130 { public: virtual int V0(__w64 int v); };
class C4A7130 { public: u8 pad[0x70]; int m_70; u8 pad2[5]; u8 m_79; u8 pad3[2]; int m_7c; u8 pad4[PMR_VIEW_SIZE(8, 0x10)]; Tbl4A7130* m_88; int Get(Sink4A7130* sink); };
// FUNCTION: PMR 0x004A7130
int C4A7130::Get(Sink4A7130* sink)
{
    if (m_79)
        return m_7c;
    Unk4A7130* p = 0;
    switch (m_70) {
    case 0: p = m_88->m_8; break;
    case 1: p = m_88->m_c; break;
    }
    int r = 0;
    if (p)
        r = sink->V0(p->m_0);
    return r;
}

class CVec3 { public: float x, y, z; void SetScaled(const CVec3& v, float s); float Length(); void operator+=(const CVec3& o); };
class __declspec(align(16)) CVec4A
{
public:
    float x, y, z, w;
    CVec4A() {}
    CVec4A& operator=(const CVec4A& o);
    void SetProduct(const CVec4A& a, const CVec4A& b);   // quaternion product
    void SetRotated(const CVec4A& q, const CVec4A& v);   // v rotated by q
    void SetPoint(const CVec4A& v, float w_);
};
namespace CollisionLib {
class CollisionInfo
{
public:
    u8 pad[PMR_VIEW_SIZE(0x30, 0x50)]; CVec4A m_rot; CVec4A m_pos; u8 pad50[0x40];
    CollisionInfo();
    CollisionInfo& operator=(const CollisionInfo& o);
    void Transform(const CVec4A* q);
};
}

struct Mat4AAC70 { float m[12]; };
struct __declspec(align(16)) Mat4AAC70A { float m[PMR_VIEW_SIZE(12, 16)]; };
struct __declspec(align(16)) Work4AAC70 { u8 data[0xC0]; };
#if defined(_MSC_VER)
typedef CVec3 Hull4AAC70;
#else
struct Hull4AAC70 { void* m_nodes; u32 m_count, m_id; };
#endif
void Prepare4A80C0(const void* src, Mat4AAC70A* m, Hull4AAC70* v, Work4AAC70* w);
bool Draw4AAA30(const void* a, const void* b, float* c, Mat4AAC70A* m, void* d, void* e, int f);
struct Collisions_Process { static bool RayBoxTest(const void* a, const void* b, const void* src, float* c, void* e); };
// FUNCTION: PMR 0x004AAC70 // PSP: Collisions_Process::RayBoxTest(Vector*, Vector*, BoundingBox*, float, CollisionLib::CollisionInfo*)
bool Collisions_Process::RayBoxTest(const void* a, const void* b, const void* src, float* c, void* e)
{
    Hull4AAC70 v;
    Mat4AAC70A m;
    Work4AAC70 w;
    Prepare4A80C0(src, &m, &v, &w);
    return Draw4AAA30(a, b, c, &m, 0, e, 0);
}

class Mat4A77C0 { public: void Set(const void* src); u8 data[0x54]; };
#if defined(_MSC_VER)
typedef int Box4A77C0;
#else
typedef const void* Box4A77C0;
#endif
class Builder4A77C0 { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void Build(Box4A77C0 src, Mat4A77C0* m, void* out); };
namespace CollisionLib { class CollisionNode
{
public:
    u8 pad[0x24]; void* m_24;
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
    u8 pad2[8];
#endif
    Mat4A77C0 m_30;
    Builder4A77C0* m_84; u8 pad3[PMR_VIEW_SIZE(0x28, 0x30)]; u8 m_b0[0x40];
    Box4A77C0 Source(int i);
    void* GetOBox(const void* m);
}; }
// FUNCTION: PMR 0x004A77C0 // PSP: CollisionLib::CollisionNode::GetOBox(const Matrix*)
void* CollisionLib::CollisionNode::GetOBox(const void* m)
{
    if (!m_24) {
        if (m)
            m_30.Set(m);
        m_84->Build(Source(0), &m_30, m_b0);
        m_24 = m_b0;
    }
    return m_24;
}

struct Obj4AACC0 { u8 pad[0xC]; int m_c; };
struct RayVsBSPInfo { void* m_nodes; void* m_node; __w64 int m_clip; int m_c; PMR_VIEW_ALIGN16 float m_min[4]; float m_max[4]; float m_hitPlane[4]; float m_hitPoint[4]; u32 m_hitId; float m_frac; int m_58; float m_radius; u8 pad60[0x10]; };
extern RayVsBSPInfo g_RayVsBSPInfo;
bool Draw4AAA30b(Obj4AACC0* o, const void* b, float* c, Mat4AAC70A* m, void* d, void* e, int f);
// FUNCTION: PMR 0x004AACC0 // PSP: Sphere_Vs_BoundingBox(const Sphere&, const Vector*, const BoundingBox*, float*, CollisionLib::CollisionInfo*)
bool Sphere_Vs_BoundingBox(Obj4AACC0* o, const void* b, const void* src, float* c, void* e)
{
    Hull4AAC70 v;
    Mat4AAC70A m;
    Work4AAC70 w;
    Prepare4A80C0(src, &m, &v, &w);
    ((int&)g_RayVsBSPInfo.m_radius) = o->m_c;
    bool r = Draw4AAA30b(o, b, c, &m, 0, e, 0);
    ((int&)g_RayVsBSPInfo.m_radius) = 0;
    return r;
}

// FUNCTION: PMR 0x004A6F10 // PSP: CollisionLib::CollisionInfo::Transform(const Matrix&)
void CollisionLib::CollisionInfo::Transform(const CVec4A* q)
{
    CVec4A tmp;
    tmp = m_rot;
    m_rot.SetProduct(tmp, *q);
    tmp = m_pos;
    CVec4A p;
    p.SetRotated(tmp, *q);
    m_pos.SetPoint(p, 1.0f);
}

class CVec3S { public: float x, y, z; void Scale(float s); };
class Factory4A6EB0 { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual __w64 int Create(int v); };
class Mover4A6EB0
{
public:
    u8 pad[PMR_VIEW_SIZE(0x14, 0x20)]; int m_14; __w64 int m_18; u8 pad2[PMR_VIEW_SIZE(0x34, 0x40)]; CVec3S m_50; u8 pad3[4]; __w64 int m_60; u8 pad4[PMR_VIEW_SIZE(0x1C, 0x18)]; float m_80;
    bool HasTarget() { return m_14 == 0 ? m_18 != 0 : m_18 != -1; }
    void Update(bool reverse, Factory4A6EB0* f);
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Mover4A6EB0, m_50) == 0x70 && __builtin_offsetof(Mover4A6EB0, m_60) == 0x80 && __builtin_offsetof(Mover4A6EB0, m_80) == PMR_COLLISIONINFO_TIME, "Mover4A6EB0 (CollisionInfo natively)");
#endif
// FUNCTION: PMR 0x004A6EB0
void Mover4A6EB0::Update(bool reverse, Factory4A6EB0* f)
{
    if (reverse)
        m_80 *= -1.0f;
    m_50.Scale(m_80);
    if (HasTarget() && !m_60)
        m_60 = f->Create(0);
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(CollisionLib::CollisionNode, m_24) == 0x28 && __builtin_offsetof(CollisionLib::CollisionNode, m_30) == 0x30
    && __builtin_offsetof(CollisionLib::CollisionNode, m_84) == 0x88 && __builtin_offsetof(CollisionLib::CollisionNode, m_b0) == 0xC0,
    "unit_004A1070.cpp's CollisionNode view");
#endif
