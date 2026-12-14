#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include <string.h>
#include <math.h>

void* operator new(size_t size, const char* file, int line);

struct Vec4_4A6E70 {
    float x, y, z, w;
    Vec4_4A6E70& operator=(const Vec4_4A6E70& o);
};
struct Pair4A6E70 {
    u32 m_a;
    __w64 unsigned int m_b;
    void Clear() { m_a = 0; m_b = 0; }
    bool IsValid() const { return m_a == 0 ? m_b != 0 : m_b != (__w64 unsigned int)-1; }
};
#if defined(_MSC_VER)
typedef int C4A6E70_Time;
#else
typedef float C4A6E70_Time;
#endif
namespace CollisionLib {
class CollisionNode;
class CollisionInfo {
public:
    Pair4A6E70 m_0;
    u8 pad8[PMR_VIEW_SIZE(0x0C, 0x10)];
    Pair4A6E70 m_14;
    u8 pad1c[PMR_VIEW_SIZE(0x34, 0x40)];
    Vec4_4A6E70 m_50;
    __w64 unsigned int m_60;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    union {
        u32 m_80;
        float m_time;
    };
    u8 m_84;
    u8 pad85[0x0B];
    CollisionInfo();
    __declspec(noinline) void Init(const Vec4_4A6E70* a, C4A6E70_Time b);
    CollisionInfo& operator=(const CollisionInfo& o);
    static int SortCmp(const void* a, const void* b);
};
}

// FUNCTION: PMR 0x004A6E70
void CollisionLib::CollisionInfo::Init(const Vec4_4A6E70* a, C4A6E70_Time b)
{
    m_0.Clear();
    m_14.Clear();
    m_60 = 0;
#if defined(_MSC_VER)
    m_80 = b;
#else
    m_time = b;
#endif
    m_50 = *a;
    m_84 = 0;
}

struct Vec4_4A9EF0 { float x, y, z, w; };
struct Poly4A9EF0 { u8 pad[0x10]; Vec4_4A9EF0* m_verts; u32 m_count; };
float SweepEdge4A9CA0(__w64 int a, float b, __w64 int c, Vec4_4A9EF0* v0, Vec4_4A9EF0* v1, float t, __w64 int e);

// FUNCTION: PMR 0x004A9EF0
float SweepPoly4A9EF0(__w64 int a, __w64 int c, float b, Poly4A9EF0* poly, float t, __w64 int e)
{
    float cur = t;
    for (u32 i = 1; i < poly->m_count; i++)
        cur = SweepEdge4A9CA0(a, b, c, &poly->m_verts[i - 1], &poly->m_verts[i], cur, e);
    return SweepEdge4A9CA0(a, b, c, &poly->m_verts[poly->m_count - 1], &poly->m_verts[0], cur, e);
}

class Matrix;
class Matrix_Base { public: static Matrix m_identity; };

struct Node4A4B90 {
    void* m_0;                  // (Script_CollisionFilter*)
    u32 m_count;
    void* m_child;
};
struct Part4A6F80;
struct Script_CollisionProperties {
    float m_size;
    Part4A6F80* m_part;
    Node4A4B90* m_first;
    Node4A4B90* m_last;
};
class __declspec(align(16)) CMatrix4A6F80;
class __declspec(align(16)) CVec4A4A6F80 {
public:
    float x, y, z, w;
    CVec4A4A6F80& operator=(const CVec4A4A6F80& o);
    void Transform(const CVec4A4A6F80* v, const CMatrix4A6F80* m);
    void Neg3();
};
struct Vec3_4A6F80 { float x, y, z; Vec3_4A6F80& operator=(const CVec4A4A6F80& v); };
class __declspec(align(16)) CMatrix4A6F80 {
public:
    float r[3][4];
    CVec4A4A6F80 t;
    void SetRotation(const CMatrix4A6F80* m);
};
class Vector;
class Vector_Base { public: static Vector m_zero; };
struct Part4A6F80 { u8 m_bone; u8 pad; u16 m_boneId; u8 pad4[0xC]; CVec4A4A6F80 m_offset; };
namespace CollisionLib { class CollisionQuery; }
class Owner4A6F80 {
public:
    virtual void V0(); virtual void V1();
    virtual const CMatrix4A6F80* GetMatrix();
    virtual const CVec4A4A6F80* GetScale();
    virtual Script_CollisionProperties* MakeDesc(CollisionLib::CollisionQuery* b);
    virtual void V5(); virtual void V6();
    virtual const CMatrix4A6F80* GetBone(u32 id);
};
namespace CollisionLib { class CollisionQuery : public CMatrix4A6F80 {
public:
    CVec4A4A6F80 m_scale;
    float m_radius;
    u8 pad54[0xC];
    Vec3_4A6F80 m_centre;
    float m_size;
    int m_70;
    int m_74;
    u8 m_flipped;
    u8 m_79, m_7a, m_7b;
    int m_7c, m_80;
    Owner4A6F80* m_owner;
    Script_CollisionProperties* m_desc;
    void Init(Script_CollisionProperties* d, const CMatrix4A6F80* m, const CVec4A4A6F80* s, float r, Owner4A6F80* o, int a, int b);
    u32* GetCollisionPairsArray();
    static u32* PairsArray(Node4A4B90* l) { return l ? &l->m_count : 0; }
}; }
// FUNCTION: PMR 0x004A7100 // PSP: CollisionLib::CollisionQuery::GetCollisionPairsArray() // STANDIN: goto for the default case
u32* CollisionLib::CollisionQuery::GetCollisionPairsArray()
{
    u32* pairs = 0;
    if (m_desc) {
        Node4A4B90* l;
        switch (m_70) {
        case 0:
            l = m_desc->m_first;
            break;
        case 1:
            l = m_desc->m_last;
            break;
        default:
            goto done;
        }
        pairs = PairsArray(l);
    }
done:
    return pairs;
}

class __declspec(align(16)) CMatrix4A71B0;
class __declspec(align(16)) CVec4A4A71B0 {
public:
    float x, y, z, w;
    CVec4A4A71B0& operator=(const CVec4A4A71B0& o);
    void Transform(const CVec4A4A71B0* v, const CMatrix4A71B0* m);
    void operator-=(const CVec4A4A71B0& o);
    float LengthSq() const;
    void operator*=(const CVec4A4A71B0& v);
};
struct Vec3_4A71B0 { float x, y, z; Vec3_4A71B0& operator=(const CVec4A4A71B0& v); };
struct Sphere4A71B0 { Vec3_4A71B0 c; float r; };
struct Shape4A71B0 { u8 m_0; u8 m_type; u8 pad[PMR_VIEW_SIZE(0xE, 0x16)]; float m_scale; union { float m_radius; void* m_14; }; };
namespace CollisionLib { class CollisionNode {
public:
    CollisionLib::CollisionQuery* m_desc;
    u8 pad4[PMR_VIEW_SIZE(0xC, 0x8)];
    CVec4A4A71B0 m_scaleV;
    float m_scale;
    u8 pad24[0x3C];
    CVec4A4A71B0 m_pos;
    u8 pad70[0x10];
    Shape4A71B0* m_shape;
    u8 pad84[PMR_VIEW_SIZE(4, 0x8)];
    u8 m_hasPos;
    u8 pad89[PMR_VIEW_SIZE(7, 0xF)];
    CVec4A4A71B0 m_pos2;
    u8 m_typeOverride;
    u8 pada1[3];
    int m_type;
    u8 pada8[PMR_VIEW_SIZE(0x128, 0x138)];
    Sphere4A71B0 m_sphere;
    Sphere4A71B0* GetSphere(const CMatrix4A71B0* m);
    void* GetOBox(const CMatrix4A71B0* m);
    void SetScale(CVec4A4A71B0& scale);
}; }

// FUNCTION: PMR 0x004A7180 // PSP: CollisionLib::CollisionNode::SetScale(Vector&)
void CollisionLib::CollisionNode::SetScale(CVec4A4A71B0& scale)
{
    m_scaleV.x = m_shape->m_scale;
    m_scaleV.y = m_shape->m_scale;
    m_scaleV.z = m_shape->m_scale;
    m_scaleV *= scale;
}
// FUNCTION: PMR 0x004A71B0 // PSP: CollisionLib::CollisionNode::GetSphere(const Matrix*)
Sphere4A71B0* CollisionLib::CollisionNode::GetSphere(const CMatrix4A71B0* m)
{
    CVec4A4A71B0 p;
    p = m_pos;
    if (m)
        p.Transform(&m_pos, m);
    else
        p = m_pos;
    m_sphere.c = p;
    if (m_desc->m_7b)
        m_sphere.r = m_desc->m_size * m_scale;
    else
        m_sphere.r = m_shape->m_radius * m_scale;
    return &m_sphere;
}

struct BspNode4A8800 { float plane[4]; u32 m_10; u16 m_front; u16 m_back; u8 pad[8]; };
struct Hull4A8800 { BspNode4A8800* m_nodes; u32 m_4, m_8; };
struct HullSet4A8800 { u8 pad[PMR_VIEW_SIZE(0x28, 0x30)]; Hull4A8800* m_hulls; u32 m_count; };
class Plane;
#if defined(_MSC_VER)
class Vector { public: float x, y, z; float Distance(const Plane& plane) const; };
#else
class alignas(16) Vector { public: float x, y, z; float Distance(const Plane& plane) const; };
#endif
// FUNCTION: PMR 0x004A8800 // PSP: IsPointInGoodSpace(const CollisionLib::CollisionCell*, const Vector*)
bool IsPointInGoodSpace(const HullSet4A8800* set, const Vector* p)
{
    bool inside = true;
    if (!set)
        return true;
    for (u32 i = 0; i < set->m_count && inside; i++) {
        BspNode4A8800* nodes = set->m_hulls[i].m_nodes;
        u32 n = 0;
        for (;;) {
            if (p->Distance((const Plane&)nodes[n]) >= 0.0f) {
                n = nodes[n].m_front;
                if (n == 0xFFFF) {
                    inside = true;
                    break;
                }
            } else {
                n = nodes[n].m_back;
                if (n == 0xFFFF) {
                    inside = false;
                    break;
                }
            }
        }
    }
    return inside;
}

class __declspec(align(16)) CVec4A4AC830 {
public:
    float x, y, z, w;
    CVec4A4AC830& operator=(const CVec4A4AC830& o);
    void Set(float x, float y, float z, float w);
    void operator+=(const CVec4A4AC830& o);
    void operator-=(const CVec4A4AC830& o);
};
void MinMax(CVec4A4AC830* min, CVec4A4AC830* max, const CVec4A4AC830* p);
struct ShapeData4AC830 { CVec4A4AC830 m_centre; CVec4A4AC830 m_corners[8]; };
struct Node4ABDF0;
struct Vec3_4ABDF0;
struct Vec4_4AC920;
struct HitT4AC920;
namespace CollisionLib { class ActorGridInfo {
public:
    int m_type;
    ShapeData4AC830* m_data;
    bool m_rejectInside;
    void GetMinMax(CVec4A4AC830* min, CVec4A4AC830* max);
    bool CollideWithCell(Node4ABDF0* node, const Vec3_4ABDF0* dir, float t, HitT4AC920* hit);
}; }
// FUNCTION: PMR 0x004AC830 // PSP: CollisionLib::ActorGridInfo::GetMinMax(Vector&, Vector&) const
void CollisionLib::ActorGridInfo::GetMinMax(CVec4A4AC830* min, CVec4A4AC830* max)
{
    switch (m_type) {
    case 0: {
        ShapeData4AC830* d = m_data;
        *min = *max = d->m_centre;
        break;
    }
    case 1: {
        CVec4A4AC830 r;
        r.Set(m_data->m_centre.w, m_data->m_centre.w, m_data->m_centre.w, 1.0f);
        ShapeData4AC830* d = m_data;
        *min = *max = d->m_centre;
        *min -= r;
        *max += r;
        break;
    }
    case 2:
        *min = m_data->m_corners[0];
        *max = m_data->m_corners[0];
        for (u32 i = 1; i < 8; i++)
            MinMax(min, max, &m_data->m_corners[i]);
        break;
    }
}

class __declspec(align(16)) CMatrix4AC760;
struct Vec3_4AC760 { float x, y, z; };
class __declspec(align(16)) CVec4A4AC760 {
public:
    float x, y, z, w;
    CVec4A4AC760& operator=(const CVec4A4AC760& o);
    void Transform(const Vec3_4AC760* v, const CMatrix4AC760* m);
    void SetPoint(const CVec4A4AC760* v, float w);
    void AddScaled(const CVec4A4AC760* v, float s);
    void SetIdentity();
};
struct Tri4AC760 {
    CVec4A4AC760 m_v[3];
    CVec4A4AC760 m_plane;
    CVec4A4AC760 m_40;
    void ComputePlane();
};
// FUNCTION: PMR 0x004AC760
void Tri4AC760::ComputePlane()
{
    CVec4A4AC760 e1, e2;
    e1.x = m_v[1].x - m_v[0].x;
    e1.y = m_v[1].y - m_v[0].y;
    e1.z = m_v[1].z - m_v[0].z;
    e2.x = m_v[2].x - m_v[0].x;
    e2.y = m_v[2].y - m_v[0].y;
    e2.z = m_v[2].z - m_v[0].z;
    m_plane.x = e1.y * e2.z - e1.z * e2.y;
    m_plane.y = e1.z * e2.x - e1.x * e2.z;
    m_plane.z = e1.x * e2.y - e1.y * e2.x;
    float inv = 1.0f / (float)sqrt(m_plane.z * m_plane.z + m_plane.y * m_plane.y + m_plane.x * m_plane.x);
    m_plane.x *= inv;
    m_plane.y *= inv;
    m_plane.z *= inv;
    m_plane.w = -(m_plane.x * m_v[0].x + m_plane.y * m_v[0].y + m_plane.z * m_v[0].z);
}

struct TriIdx4ABF50 { u16 a, b, c; };
struct Hit4ABF50 {
    u8 pad[PMR_VIEW_SIZE(0x30, 0x50)];
    CVec4A4AC760 m_pos;
    CVec4A4AC760 m_normal;
    u8 pad50[0x20];
    CVec4A4AC760 m_rot;
    float m_time;
};
class __declspec(align(16)) CVec4A4AA890 {
public:
    float x, y, z, w;
    CVec4A4AA890& operator=(const CVec4A4AC760& o);
    void AddScaled(const CVec4A4AC760* v, float s);
    float Distance(const Plane& plane) const;
    void SetDiff(const void* a, const void* b);
    void Cross(const CVec4A4AA890* a, const CVec4A4AA890* b);
};
float Dot4AA890(const CVec4A4AC760* a, const CVec4A4AA890* b);
// FUNCTION: PMR 0x004AA890
bool SweepTri(const CVec4A4AC760* from, const CVec4A4AC760* dir, float* t, Tri4AC760* tri)
{
    float d0 = ((const CVec4A4AA890*)from)->Distance((const Plane&)tri->m_plane);
    if (d0 < 0.0f)
        return false;
    CVec4A4AA890 p;
    p = *from;
    p.AddScaled(dir, *t);
    float d1 = p.Distance((const Plane&)tri->m_plane);
    if (d1 > 0.0f)
        return false;
    float s = (d0 / (d0 - d1)) * *t;
    p = *from;
    p.AddScaled(dir, s);
    CVec4A4AA890 e, f, n;
    e.SetDiff(&tri->m_v[1], &tri->m_v[0]);
    f.SetDiff(&p, &tri->m_v[0]);
    n.Cross(&e, &f);
    if (Dot4AA890(&tri->m_plane, &n) < 0.0f)
        return false;
    e.SetDiff(&tri->m_v[2], &tri->m_v[1]);
    f.SetDiff(&p, &tri->m_v[1]);
    n.Cross(&e, &f);
    if (Dot4AA890(&tri->m_plane, &n) < 0.0f)
        return false;
    e.SetDiff(&tri->m_v[0], &tri->m_v[2]);
    f.SetDiff(&p, &tri->m_v[2]);
    n.Cross(&e, &f);
    if (Dot4AA890(&tri->m_plane, &n) < 0.0f)
        return false;
    *t = s;
    return true;
}
// FUNCTION: PMR 0x004ABF50
bool SweepTris(const CVec4A4AC760* from, const CVec4A4AC760* dir, float t, const Vec3_4AC760* verts,
               const TriIdx4ABF50* tris, u32 count, const CMatrix4AC760* m, Hit4ABF50* hit)
{
    bool found = false;
    CVec4A4AC760 normal;
    for (u32 i = 0; i < count; i++) {
        Tri4AC760 tri;
        tri.m_v[0].Transform(&verts[tris[i].a], m);
        tri.m_v[1].Transform(&verts[tris[i].b], m);
        tri.m_v[2].Transform(&verts[tris[i].c], m);
        tri.ComputePlane();
        if (SweepTri(from, dir, &t, &tri)) {
            normal = tri.m_plane;
            found = true;
        }
    }
    if (found && hit) {
        hit->m_normal.SetPoint(&normal, 1.0f);
        hit->m_pos = *from;
        hit->m_pos.AddScaled(dir, t);
        hit->m_rot.SetIdentity();
        hit->m_time = t;
    }
    return found;
}

struct Poly4ABDF0 {
    CVec4A4AC760 m_plane;
    Vec4_4A9EF0* m_verts;
    u32 m_count;
    u16 m_stamp;
    u8 pad1a[2];
    int m_material;
};
struct World4ABDF0 { u8 pad[PMR_VIEW_SIZE(0x4C, 0x58)]; Poly4ABDF0* m_polys; u8 pad50[PMR_VIEW_SIZE(8, 0x10)]; int m_mode; };
struct Node4ABDF0 { u8 pad[PMR_VIEW_SIZE(0x28, 0x30)]; u32* m_polys; u32 m_count; };
class Materials4ABDF0 { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual __w64 int Lookup(int id); };
struct Hit4ABDF0 {
    u8 pad[PMR_VIEW_SIZE(0x30, 0x50)];
    float m_px, m_py, m_pz;
    u8 pad3c[4];
    CVec4A4AC760 m_normal;
    u8 pad50[0x10];
    __w64 int m_material;
    u8 pad64[PMR_VIEW_SIZE(0xC, 0x8)];
    CVec4A4AC760 m_rot;
};
struct Vec3_4ABDF0 { float x, y, z; };
namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; class CollisionHistory; }
extern CollisionLib::CollisionGrid* gCollisionGrid;
extern CollisionLib::CollisionProcess_Base* gCollisionProcess;
extern CollisionLib::CollisionHistory* gCollisionHistory;
extern u16 iCurrentSweep;
struct RayVsBSPInfo { void* m_nodes; void* m_node; __w64 int m_clip; int m_c; PMR_VIEW_ALIGN16 float m_min[4]; float m_max[4]; float m_hitPlane[4]; float m_hitPoint[4]; u32 m_hitId; float m_frac; int m_58; float m_radius; u8 pad60[0x10]; };
extern RayVsBSPInfo g_RayVsBSPInfo;
bool SweepMesh4AAA30(const Vec3_4ABDF0* from, const Vec3_4ABDF0* dir, float* t, Node4ABDF0* node, Node4ABDF0* node2, Hit4ABDF0* hit, bool rejectInside);
// FUNCTION: PMR 0x004ABDF0 // PSP: SphereHitsCell(const Vector*, const Vector*, float, CollisionLib::CollisionCell*, float*, CollisionLib::CollisionInfo*)
bool SphereHitsCell(const Vec3_4ABDF0* from, const Vec3_4ABDF0* dir, float radius, Node4ABDF0* node, float* t, Hit4ABDF0* hit)
{
    CVec4A4AC760 unused;
    bool r = false;
    World4ABDF0* w = ((World4ABDF0*&)gCollisionGrid);
    if (w) {
        if (w->m_mode == 1) {
            g_RayVsBSPInfo.m_radius = radius;
            r = SweepMesh4AAA30(from, dir, t, node, node, hit, 0);
            g_RayVsBSPInfo.m_radius = 0;
            return r;
        }
        float best = *t;
        unused.x = best;
        Poly4ABDF0* bestPoly = 0;
        for (u32 i = 0; i < node->m_count; i++) {
            Poly4ABDF0* p = &w->m_polys[node->m_polys[i]];
            if (p->m_stamp != iCurrentSweep) {
                p->m_stamp = iCurrentSweep;
                float d = SweepPoly4A9EF0((__w64 int)from, (__w64 int)dir, radius, (Poly4A9EF0*)p, best, (__w64 int)hit);
                if (d < best) {
                    best = d;
                    bestPoly = p;
                }
            }
        }
        if (best != *t) {
            *t = best;
            if (hit) {
                hit->m_normal = bestPoly->m_plane;
                hit->m_px = dir->x * *t + from->x;
                hit->m_py = dir->y * *t + from->y;
                hit->m_pz = dir->z * *t + from->z;
                hit->m_material = ((Materials4ABDF0*&)gCollisionProcess)->Lookup(bestPoly->m_material);
                hit->m_rot.SetIdentity();
            }
            r = true;
        } else
            return false;
    }
    return r;
}

// FUNCTION: PMR 0x004A6F80 // PSP: CollisionLib::CollisionQuery::Init(Script_CollisionProperties*, const Matrix*, const Vector*, float, CollisionLib::CollisionActor_Base*, unsigned int, CollisionLib::COLLISION_NODE_TYPE)
void CollisionLib::CollisionQuery::Init(Script_CollisionProperties* d, const CMatrix4A6F80* m, const CVec4A4A6F80* s, float r, Owner4A6F80* o, int a, int b)
{
    bool ownMatrix = m != 0;
    if (o) {
        if (!m)
            m = o->GetMatrix();
        if (!s)
            s = o->GetScale();
    }
    m_desc = d;
    if (!m)
        m = &((CMatrix4A6F80&)Matrix_Base::m_identity);
    SetRotation(m);
    m_scale = s ? *s : ((CVec4A4A6F80&)Vector_Base::m_zero);
    m_radius = r;
    m_70 = b;
    m_74 = a;
    m_owner = o;
    m_79 = 0;
    m_7a = 0;
    m_7b = 0;
    m_flipped = r < 0.0f;
    if (m_flipped) {
        m_radius = r * -1.0f;
        m_scale.Neg3();
    }
    if (!m_desc && m_owner)
        m_desc = m_owner->MakeDesc(ownMatrix ? 0 : this);
    if (m_desc && m_desc->m_part) {
        CVec4A4A6F80 off;
        off = m_desc->m_part->m_offset;
        const CMatrix4A6F80* frame = 0;
        Part4A6F80* part = m_desc->m_part;
        if (part->m_bone && m_owner)
            frame = m_owner->GetBone(part->m_boneId);
        CVec4A4A6F80 c;
        c.Transform(&off, frame ? frame : this);
        m_centre = c;
    } else
        m_centre = t;
    m_size = m_desc ? m_desc->m_size : 0.1f;
}

class __declspec(align(16)) CVec4A4A9770 {
public:
    float x, y, z, w;
    void SetDiff(const Vec4_4A9EF0* a, const Vec4_4A9EF0* b);
    void Cross(const Vec3_4ABDF0* a, const CVec4A4A9770* b);
    float D(const void* v) const;
};
float Dot4A9770(const void* a, const void* b);
inline float CVec4A4A9770::D(const void* v) const { return Dot4A9770(this, v); }
// FUNCTION: PMR 0x004A9770 // PSP: RayHitsPoly(const Vector*, const Vector*, CollisionLib::CDPoly*, float)
float RayHitsPoly(const Vec3_4ABDF0* from, const Vec3_4ABDF0* dir, Poly4ABDF0* p, float t)
{
    float dn = Dot4A9770(p, dir);
    if (dn >= 0.0f)
        return t;
    float d0 = ((const Vector*)from)->Distance((const Plane&)*p);
    if (!(d0 < 0.0f)) {
        float d1 = dn * t + d0;
        if (!(d1 > 0.0f)) {
            u32 prev = p->m_count - 1;
            for (u32 i = 0; i < p->m_count; i++) {
                CVec4A4A9770 e;
                e.SetDiff(&p->m_verts[i], &p->m_verts[prev]);
                CVec4A4A9770 n;
                n.Cross(dir, &e);
                float a = (n.D(from));
                float b = (n.D(&p->m_verts[i]));
                float c = n.D(&p->m_verts[(int)p->m_verts[i].w]);
                if ((c - a) * (b - a) > 0.0f)
                    return t;
                prev = i;
            }
            return d0 / (d0 - d1) * t;
        }
    }
    return t;
}

// FUNCTION: PMR 0x004AAE40 // PSP: RayHitsCell(const Vector*, const Vector*, CollisionLib::CollisionCell*, float*, CollisionLib::CollisionInfo*, char)
bool RayHitsCell(const Vec3_4ABDF0* from, const Vec3_4ABDF0* dir, Node4ABDF0* node, float* t, Hit4ABDF0* hit, bool flag)
{
    bool r = false;
    World4ABDF0* w = ((World4ABDF0*&)gCollisionGrid);
    if (w) {
        if (w->m_mode == 1)
            return SweepMesh4AAA30(from, dir, t, node, node, hit, flag);
        Poly4ABDF0* bestPoly = 0;
        float best = *t;
        for (u32 i = 0; i < node->m_count; i++) {
            Poly4ABDF0* p = &w->m_polys[node->m_polys[i]];
            if (p->m_stamp != iCurrentSweep) {
                p->m_stamp = iCurrentSweep;
                float d = RayHitsPoly(from, dir, p, best);
                if (d < best) {
                    best = d;
                    bestPoly = p;
                }
            }
        }
        if (best != *t) {
            *t = best;
            if (hit) {
                hit->m_normal = bestPoly->m_plane;
                hit->m_px = dir->x * *t + from->x;
                hit->m_py = dir->y * *t + from->y;
                hit->m_pz = dir->z * *t + from->z;
                hit->m_material = ((Materials4ABDF0*&)gCollisionProcess)->Lookup(bestPoly->m_material);
                hit->m_rot.SetIdentity();
            }
            r = true;
        }
    }
    return r;
}

struct HitT4AC920 : Hit4ABDF0 { float m_time; };
bool SweepBox4AC5E0(const Vec3_4ABDF0* from, const Vec3_4ABDF0* dir, Node4ABDF0* node, float* t, Hit4ABDF0* hit);
struct Vec4_4AC920 : Vec3_4ABDF0 { float m_radius; };
// FUNCTION: PMR 0x004AC920 // PSP: CollisionLib::ActorGridInfo::CollideWithCell(const CollisionLib::CollisionCell*, const Vector&, float, CollisionLib::CollisionInfo*) const
bool CollisionLib::ActorGridInfo::CollideWithCell(Node4ABDF0* node, const Vec3_4ABDF0* dir, float t, HitT4AC920* hit)
{
    bool r = false;
    if (node) {
        switch (m_type) {
        case 2:
            r = SweepBox4AC5E0((Vec4_4AC920*)m_data, dir, node, &t, hit);
            break;
        case 1: {
            float radius = ((Vec4_4AC920*)m_data)->m_radius;
            r = SphereHitsCell((Vec4_4AC920*)m_data, dir, radius, node, &t, hit);
            break;
        }
        case 0:
            r = RayHitsCell((Vec4_4AC920*)m_data, dir, node, &t, hit, m_rejectInside);
            break;
        }
        if (r && hit)
            hit->m_time = t;
    }
    return r;
}

class __declspec(align(16)) CVec4A4A80C0 {
public:
    float x, y, z, w;
    CVec4A4A80C0& operator=(const CVec4A4A80C0& o);
    void Set(float x, float y, float z, float w);
};
struct Box4A80C0 { CVec4A4A80C0 m_min; CVec4A4A80C0 m_max; };
struct BspNode4A80C0 { CVec4A4A80C0 m_plane; u32 m_10; u16 m_front; u16 m_back; u8 pad[8]; };
// FUNCTION: PMR 0x004A80C0 // PSP: CalculateBSPCellFromBoundingBox(const BoundingBox*, CollisionLib::CollisionCell&, CollisionLib::BSPCollision&, CollisionLib::CollisionBSPNode*)
void CalculateBSPCellFromBoundingBox(const Box4A80C0* box, HullSet4A8800* set, Hull4A8800* hull, BspNode4A80C0* nodes)
{
    memset(set, 0, sizeof(HullSet4A8800) + 0);
    CVec4A4A80C0 mn;
    mn = box->m_min;
    if (box->m_max.x - mn.x == 0.0f)
        mn.x -= 0.1f;
    if (box->m_max.y - mn.y == 0.0f)
        mn.y -= 0.1f;
    if (box->m_max.z - mn.z == 0.0f)
        mn.z -= 0.1f;
    nodes[0].m_plane.Set(1.0f, 0.0f, 0.0f, -box->m_max.x);
    nodes[1].m_plane.Set(0.0f, 1.0f, 0.0f, -box->m_max.y);
    nodes[2].m_plane.Set(0.0f, 0.0f, 1.0f, -box->m_max.z);
    nodes[3].m_plane.Set(-1.0f, 0.0f, 0.0f, mn.x);
    nodes[4].m_plane.Set(0.0f, -1.0f, 0.0f, mn.y);
    nodes[5].m_plane.Set(0.0f, 0.0f, -1.0f, mn.z);
    nodes[5].m_back = 0xFFFF;
    nodes[0].m_front = 0xFFFF;
    nodes[1].m_front = 0xFFFF;
    nodes[2].m_front = 0xFFFF;
    nodes[3].m_front = 0xFFFF;
    nodes[4].m_front = 0xFFFF;
    nodes[5].m_front = 0xFFFF;
    nodes[1].m_back = 2;
    nodes[2].m_back = 3;
    nodes[3].m_back = 4;
    nodes[4].m_back = 5;
    nodes[0].m_back = 1;
    hull->m_nodes = (BspNode4A8800*)nodes;
    hull->m_4 = 6;
    set->m_hulls = hull;
    set->m_count = 1;
}

class __declspec(align(16)) CVec4A4A8550 {
public:
    float x, y, z, w;
    void SetDiff(const CVec4A4A8550* a, const CVec4A4A8550* b);
    float LengthSq() const;
    void SetScaled(const CVec4A4A8550* v, float s);
    void SubScaled(const CVec4A4A8550* v, float s);
};
float Dot4A8550(const CVec4A4A8550* a, const CVec4A4A8550* b);
// FUNCTION: PMR 0x004A8550 // PSP: Sphere_Vs_Sphere_PreliminaryTest(const Sphere&, const Vector&, const Sphere&, const Vector&, float)
bool Sphere_Vs_Sphere_PreliminaryTest(const CVec4A4A8550* a, const CVec4A4A8550* va, const CVec4A4A8550* b, const CVec4A4A8550* vb, float t)
{
    CVec4A4A8550 diff;
    diff.SetDiff(b, a);
    float d2 = diff.LengthSq();
    float r = a->w + b->w;
    float r2 = r * r;
    if (d2 <= r2)
        return true;
    CVec4A4A8550 rel;
    rel.SetScaled(vb, t);
    rel.SubScaled(va, t);
    float l2 = rel.LengthSq();
    if (l2 > 0.0f) {
        float d = Dot4A8550(&diff, &rel);
        if (d2 - (d * d) / l2 <= r2)
            return true;
    }
    return false;
}

class __declspec(align(16)) CVec4A4AAA30 {
public:
    float x, y, z, w;
    CVec4A4AAA30& operator=(const CVec4A4AAA30& o);
    void AddScaled(const CVec4A4AAA30* v, float s);
    void Set(float x, float y, float z, float w);
    void SetDiff(const CVec4A4AAA30* a, const CVec4A4AAA30* b);
    void SetSum(const CVec4A4AAA30* a, const CVec4A4AAA30* b);
};
struct Box4AAA30 { CVec4A4AAA30 m_min, m_max; };
struct Hit4AAA30 {
    u8 pad[PMR_VIEW_SIZE(0x18, 0x28)];
    __w64 int m_material;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    CVec4A4AAA30 m_pos;
    CVec4A4AAA30 m_normal;
    u8 pad50[0x10];
    __w64 int m_surface;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    float m_time;
};
struct Body4AAA30 { u8 pad[0xA0]; int m_a0; };
bool RayHitsBSP2(const CVec4A4AAA30* from, const CVec4A4AAA30* to);
// FUNCTION: PMR 0x004AAA30 // PSP: RayHitsBSPCell(const Vector&, const Vector&, float&, const CollisionLib::CollisionCell&, const AABB*, CollisionLib::CollisionInfo*, char)
bool RayHitsBSPCell(const CVec4A4AAA30* from, const CVec4A4AAA30* dir, float* t, HullSet4A8800* set, Box4AAA30* box,
                     Hit4AAA30* hit, bool rejectInside)
{
    CVec4A4AAA30 to;
    to = *from;
    to.AddScaled(dir, *t);
    if (rejectInside && IsPointInGoodSpace(set, (const Vector*)&to))
        return false;
    float best = 1.0f;
    bool found = false;
    int material = 0;
    ((Box4AAA30*&)g_RayVsBSPInfo.m_clip) = box;
    if (box) {
        CVec4A4AAA30 r;
        r.Set(g_RayVsBSPInfo.m_radius, g_RayVsBSPInfo.m_radius, g_RayVsBSPInfo.m_radius, 1.0f);
        ((CVec4A4AAA30&)g_RayVsBSPInfo.m_min).SetDiff(&((Box4AAA30*&)g_RayVsBSPInfo.m_clip)->m_min, &r);
        ((CVec4A4AAA30&)g_RayVsBSPInfo.m_max).SetSum(&((Box4AAA30*&)g_RayVsBSPInfo.m_clip)->m_max, &r);
    }
    for (u32 i = 0; i < set->m_count; i++) {
        BspNode4A8800* tree = set->m_hulls[i].m_nodes;
        if (tree) {
            ((BspNode4A8800*&)g_RayVsBSPInfo.m_nodes) = tree;
            ((BspNode4A8800*&)g_RayVsBSPInfo.m_node) = tree;
            if (RayHitsBSP2(from, &to) && g_RayVsBSPInfo.m_frac < best) {
                best = g_RayVsBSPInfo.m_frac;
                material = ((int&)g_RayVsBSPInfo.m_hitId);
                if (hit) {
                    hit->m_material = set->m_hulls[i].m_8;
                    hit->m_normal = ((CVec4A4AAA30&)g_RayVsBSPInfo.m_hitPlane);
                    hit->m_pos = ((CVec4A4AAA30&)g_RayVsBSPInfo.m_hitPoint);
                }
                if (((Body4AAA30*&)gCollisionHistory))
                    ((Body4AAA30*&)gCollisionHistory)->m_a0 = g_RayVsBSPInfo.m_58;
                found = true;
            }
        }
    }
    if (found) {
        *t = best * *t;
        if (hit) {
            hit->m_time = *t;
            hit->m_surface = ((Materials4ABDF0*&)gCollisionProcess)->Lookup(material);
        }
    }
    return found;
}

class __declspec(align(16)) CVec4A4A8610 {
public:
    float x, y, z, w;
    void SetDiff(const CVec4A4A8610* a, const CVec4A4A8610* b);
    float LengthSq() const;
    void SetScaled(const CVec4A4A8610* v, float s);
    void SubScaled(const CVec4A4A8610* v, float s);
    void SetAddScaled(const CVec4A4A8610* a, const CVec4A4A8610* b, float s);
    void Normalize();
    void SetPoint(const CVec4A4A8610* v, float w);
    void SetSubScaled(const CVec4A4A8610* a, const CVec4A4A8610* b, float s);
};
float Dot4A8610(const CVec4A4A8610* a, const CVec4A4A8610* b);
struct Hit4A8610 { u8 pad[PMR_VIEW_SIZE(0x30, 0x50)]; CVec4A4A8610 m_pos; CVec4A4A8610 m_normal; };
// FUNCTION: PMR 0x004A8610 // PSP: Sphere_Vs_Sphere(const Sphere&, const Vector*, const Sphere&, const Vector*, float*, CollisionLib::CollisionInfo*)
bool Sphere_Vs_Sphere(const CVec4A4A8610* a, const CVec4A4A8610* va, const CVec4A4A8610* b, const CVec4A4A8610* vb,
                        float* t, Hit4A8610* hit)
{
    CVec4A4A8610 diff;
    diff.SetDiff(b, a);
    bool result = false;
    if (Dot4A8610(&diff, va) > 0.0f) {
        float d2 = diff.LengthSq();
        float r2 = (a->w + b->w) * (a->w + b->w);
        if (d2 <= r2)
            *t = 0.0f;
        else {
            CVec4A4A8610 rel;
            rel.SetScaled(vb, *t);
            rel.SubScaled(va, *t);
            float l2 = rel.LengthSq();
            if (!(l2 > 0.0f))
                goto done;
            float d = Dot4A8610(&diff, &rel);
            float dd = d * d;
            float inv = 1.0f / l2;
            if (!(d2 - inv * dd <= r2))
                goto done;
            float disc = dd - (d2 - r2) * l2;
            if (!(disc >= 0.0f))
                goto done;
            float s = (-d - (float)sqrt(disc)) * inv;
            if (s > -0.1f && s < 0.0001f)
                s = 0.0f;
            else if (!(s >= 0.0f) || !(s <= 1.0f))
                goto done;
            *t = s * *t;
        }
        if (hit) {
            CVec4A4A8610 pa, pb, n;
            pa.SetAddScaled(a, va, *t);
            pb.SetAddScaled(b, vb, *t);
            n.SetDiff(&pa, &pb);
            n.Normalize();
            hit->m_normal.SetPoint(&n, 1.0f);
            hit->m_pos.SetSubScaled(&pa, &n, a->w);
        }
        result = true;
    }
done:
    return result;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(CollisionLib::CollisionNode, m_shape) == 0x80 && __builtin_offsetof(CollisionLib::CollisionNode, m_pos2) == 0xA0
    && __builtin_offsetof(CollisionLib::CollisionNode, m_type) == 0xB4 && __builtin_offsetof(CollisionLib::CollisionNode, m_sphere) == 0x1F0,
    "unit_004A6000.cpp's CollisionNode view");
#endif
