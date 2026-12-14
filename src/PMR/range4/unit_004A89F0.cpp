#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include <math.h>

class Plane;

namespace CollisionLib { struct DividingAxisInfo
{
    float d;
    float p0;
    float p1;
    float q0;
    float q1;
    float tmin;
    float tmax;
}; }

// FUNCTION: PMR 0x004A89F0 // PSP: Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo*)
u8 Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo* s)
{
    u8 r = 1;
    if (fabsf(s->d) < 1e-9f) {
        if (s->p1 < s->q0)
            return 0;
        if (s->q1 < s->p0)
            return 0;
        return r;
    }
    float t;
    if (s->p0 > s->q1) {
        if (s->d > 0.0f)
            return 0;
        float inv = 1.0f / s->d;
        float tn = (s->q1 - s->p0) * inv;
        if (tn > s->tmax)
            return 0;
        t = (s->q0 - s->p1) * inv;
        if (tn > s->tmin) {
            r = 2;
            s->tmin = tn;
        }
    } else if (s->p1 < s->q0) {
        if (s->d <= 0.0f)
            return 0;
        float inv = 1.0f / s->d;
        float tn = (s->q0 - s->p1) * inv;
        t = (s->q1 - s->p0) * inv;
        if (tn > s->tmin) {
            r = 3;
            s->tmin = tn;
        }
    } else
        t = (s->d > 0.0f ? s->q1 - s->p0 : s->q0 - s->p1) / s->d;
    if (t < s->tmax)
        s->tmax = t;
    if (s->tmax < s->tmin)
        return 0;
    return r;
}

class Vec4A4A8890;
struct Vec3_4A8890
{
    float x, y, z;
    float Distance(const Plane& p) const;
};
class __declspec(align(16)) Vec4A4A8890 : public Vec3_4A8890
{
public:
    float w;
    Vec4A4A8890() {}
    Vec4A4A8890(float x_, float y_, float z_, float w_);
    Vec4A4A8890& operator=(const Vec4A4A8890& o);
    void Negate();
};
struct Plane4A8890
{
    Vec4A4A8890 m_plane;
    u8 pad10[0x10];
};
struct Hull4A8890
{
    u8 pad0[PMR_VIEW_SIZE(0x28, 0x30)];
    Plane4A8890** m_planes;
    u32 m_count;
    bool NextPlane(u32 skip, u32* out) const
    {
        for (u32 i = 0; i < m_count; i++)
            if (i != skip) {
                *out = i;
                return true;
            }
        return false;
    }
};
struct Hit4A8890
{
    u8 pad0[PMR_VIEW_SIZE(0x18, 0x28)];
    __w64 int m_plane;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    Vec3_4A8890 m_pos;
    u8 pad3c[4];
    Vec4A4A8890 m_normal;
};
int FindPlane4A7E50(Plane4A8890* planes, int first, int last, const Vec3_4A8890* from, const Vec4A4A8890* to);

// FUNCTION: PMR 0x004A8890
bool RayTest4A8890(Vec3_4A8890* origin, const Vec3_4A8890* dir, Hull4A8890* hull, float* t, Hit4A8890* hit)
{
    Vec4A4A8890 plane;
    float s = *t;
    Vec4A4A8890 end(s * dir->x + origin->x, s * dir->y + origin->y, s * dir->z + origin->z, 1.0f);
    Vec4A4A8890 to;
    to = end;
    u32 n = 0;
    bool found = false;
    u32 last = 0xFFFF;
    for (; n < 10; n++) {
        u32 i;
        if (!hull->NextPlane(last, &i))
            break;
        int idx = FindPlane4A7E50(*hull->m_planes, 0, 0xFFFF, origin, &end);
        if (idx == 0xFFFF)
            return false;
        last = i;
        hit->m_plane = idx;
        plane = (*hull->m_planes)[idx].m_plane;
        plane.Negate();
        found = true;
    }
    if (found) {
        float d0 = origin->Distance((const Plane&)plane);
        *t = (d0 / (d0 - to.Distance((const Plane&)plane))) * *t;
        hit->m_normal = plane;
        hit->m_pos.x = dir->x * *t + origin->x;
        hit->m_pos.y = dir->y * *t + origin->y;
        hit->m_pos.z = dir->z * *t + origin->z;
        return true;
    }
    return false;
}

struct BspNode4A7E50 { float plane[4]; u32 m_10; u16 m_front; u16 m_back; u8 pad[8]; };
class __declspec(align(16)) Vec4A4A7E50
{
public:
    float x, y, z, w;
    Vec4A4A7E50& operator=(const Vec4A4A7E50& o);
    float Distance(const Plane& n) const;
};

// FUNCTION: PMR 0x004A7E50
u32 TraceBsp4A7E50(BspNode4A7E50* nodes, u32 n, u32 hit, Vec4A4A7E50* p1, Vec4A4A7E50* p2)
{
    BspNode4A7E50* node = &nodes[n];
    float d1 = -p1->Distance((const Plane&)*node);
    float d2 = -p2->Distance((const Plane&)*node);
    u16 c;
    Vec4A4A7E50 mid;
    if (d1 >= 0.0f && d2 >= 0.0f) {
        c = node->m_back;
        if (c != 0xFFFF)
            return TraceBsp4A7E50(nodes, c, hit, p1, p2);
        return 0xFFFF;
    }
    if (d1 < 0.0f && d2 < 0.0f) {
        c = node->m_front;
        if (c == 0xFFFF) {
            if (hit != 0xFFFF)
                *p2 = *p1;
            return hit;
        }
        return TraceBsp4A7E50(nodes, c, hit, p1, p2);
    }
    if (d1 < 0.0f && d2 >= 0.0f) {
        float f = d1 / (d1 - d2);
        mid.x = (p2->x - p1->x) * f + p1->x;
        mid.y = (p2->y - p1->y) * f + p1->y;
        mid.z = (p2->z - p1->z) * f + p1->z;
        if (node->m_front == 0xFFFF) {
            if (hit != 0xFFFF)
                *p2 = *p1;
            return hit;
        }
        u32 r = TraceBsp4A7E50(nodes, node->m_front, hit, p1, &mid);
        if (r != 0xFFFF) {
            *p2 = mid;
            return r;
        }
        c = node->m_back;
        if (c != 0xFFFF)
            return TraceBsp4A7E50(nodes, c, hit, &mid, p2);
        return 0xFFFF;
    }
    if (d1 >= 0.0f && d2 < 0.0f) {
        float f = d1 / (d1 - d2);
        mid.x = (p2->x - p1->x) * f + p1->x;
        mid.y = (p2->y - p1->y) * f + p1->y;
        mid.z = (p2->z - p1->z) * f + p1->z;
        if (node->m_back != 0xFFFF) {
            u32 r = TraceBsp4A7E50(nodes, node->m_back, hit, p1, &mid);
            if (r != 0xFFFF) {
                *p2 = mid;
                return r;
            }
        }
        c = node->m_front;
        if (c != 0xFFFF)
            return TraceBsp4A7E50(nodes, c, n, &mid, p2);
        *p2 = mid;
        return n;
    }
    return 0xFFFF;
}

struct Vec3_4A9CA0 { float x, y, z; };
class __declspec(align(16)) Vec4A4A9CA0
{
public:
    float x, y, z, w;
    float LengthSq() const;
};
float Dot_47A5A0(const Vec4A4A9CA0& a, const Vec4A4A9CA0& b);
struct Hit4A9CA0
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    float m_px, m_py, m_pz;
    u8 pad3c[4];
    float m_nx, m_ny, m_nz;
};
// FUNCTION: PMR 0x004A9CA0
float SweepEdge4A9CA0(const Vec3_4A9CA0* from, float radius, const Vec3_4A9CA0* dir, const Vec3_4A9CA0* p1,
                      const Vec3_4A9CA0* p0, float t, Hit4A9CA0* hit)
{
    Vec4A4A9CA0 d, e, w;
    Vec4A4A9CA0 end;
    end.x = t * dir->x + from->x;
    end.y = t * dir->y + from->y;
    end.z = t * dir->z + from->z;
    d.x = end.x - from->x;
    d.y = end.y - from->y;
    d.z = end.z - from->z;
    w.x = from->x - p0->x;
    w.y = from->y - p0->y;
    w.z = from->z - p0->z;
    e.x = p1->x - p0->x;
    e.y = p1->y - p0->y;
    e.z = p1->z - p0->z;
    float ee = e.LengthSq();
    if (ee <= 0.0f)
        return t;
    float k = 1.0f / ee;  // 1/|e|^2, later reused for the edge parameter
    float ed = Dot_47A5A0(e, d);
    float ew = Dot_47A5A0(e, w);
    float a = d.LengthSq() - ed * ed * k;
    if (a <= 0.0f)
        return t;
    float b = Dot_47A5A0(d, w) - ew * ed * k;
    float bb = b * b;
    float disc = bb - ((w.LengthSq() - ew * ew * k) - radius * radius) * a;
    if (disc <= 0.0f)
        return t;
    float sv = -((sqrtf(disc) + b) / a);
    if (sv <= 0.0f || sv > t)
        return t;
    k = (sv * ed + ew) * k;
    if (k < 0.0f || k > t)
        return t;
    t = sv * t;
    if (!hit)
        return t;
    hit->m_px = t * dir->x + from->x;
    hit->m_py = t * dir->y + from->y;
    hit->m_pz = t * dir->z + from->z;
    float ir = 1.0f / radius;
    hit->m_nx = ((sv * d.x - k * e.x) + w.x) * ir;
    hit->m_ny = ((sv * d.y - k * e.y) + w.y) * ir;
    hit->m_nz = ((sv * d.z - k * e.z) + w.z) * ir;
    return t;
}

class __declspec(align(16)) CVec4A_4AC060 {
public:
    float x, y, z, w;
    CVec4A_4AC060& operator=(const CVec4A_4AC060& o);
    void ScaleAdd(const CVec4A_4AC060* v, float s);
    void Set(float x, float y, float z, float w);
    void SetDiff(const CVec4A_4AC060* a, const CVec4A_4AC060* b);
    void SetSum(const CVec4A_4AC060* a, const CVec4A_4AC060* b);
    void Normalize();
    void SetNormalized(const CVec4A_4AC060* v);
    void SetPoint(const void* v, float w);
};
float Dot_4AC060(const CVec4A_4AC060* a, const CVec4A_4AC060* b);
struct BspNode_4AC060 { float plane[4]; u32 m_10; u16 m_front; u16 m_back; u8 pad[8]; };
struct Hull_4AC060 { BspNode_4AC060* m_nodes; u32 m_4, m_8; };
struct Node_4AC060 {
    CVec4A_4AC060 m_min;
    CVec4A_4AC060 m_max;
    u32 m_primCount;
    u16* m_prims;
    Hull_4AC060* m_hulls;
    u32 m_hullCount;
};
struct Prim_4AC060 { CVec4A_4AC060 m_plane; u8 m_10[0x20]; int m_material; u8 pad34[0xC]; };
struct World_4AC060 { u8 pad[PMR_VIEW_SIZE(0x54, 0x68)]; Prim_4AC060* m_prims; };
struct Hit_4AC060 {
    u8 pad[PMR_VIEW_SIZE(4, 0x8)];
    __w64 int m_4;
    u8 pad8[PMR_VIEW_SIZE(0x10, 0x18)];
    __w64 int m_material;
    u8 pad1c[PMR_VIEW_SIZE(0x14, 0x20)];
    CVec4A_4AC060 m_pos;
    CVec4A_4AC060 m_normal;
    u8 pad50[0x10];
    __w64 int m_surface;
    u8 pad64[PMR_VIEW_SIZE(0x1C, 0x18)];
    float m_time;
    u8 m_84;
};
struct Box_4AC060 { CVec4A_4AC060 m_centre; CVec4A_4AC060 m_corners[8]; };
class Materials_4AC060 { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual __w64 int Lookup(int id); };
struct Body_4AC060 { u8 pad[0xA0]; int m_a0; };
namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; class CollisionHistory; }
extern CollisionLib::CollisionGrid* gCollisionGrid;
extern CollisionLib::CollisionProcess_Base* gCollisionProcess;
extern CollisionLib::CollisionHistory* gCollisionHistory;
struct RayVsBSPInfo { void* m_nodes; void* m_node; __w64 int m_clip; int m_c; PMR_VIEW_ALIGN16 float m_min[4]; float m_max[4]; float m_hitPlane[4]; float m_hitPoint[4]; u32 m_hitId; float m_frac; int m_58; float m_radius; u8 pad60[0x10]; };
extern RayVsBSPInfo g_RayVsBSPInfo;
bool RayHitsBSP2(const CVec4A_4AC060* from, const CVec4A_4AC060* to);
bool IsPointInGoodSpace(const Node_4AC060* set, const CVec4A_4AC060* p);
bool SweepMesh4AAA30_4AC060(const CVec4A_4AC060* from, const CVec4A_4AC060* dir, float* t, Node_4AC060* set, Node_4AC060* box, Hit_4AC060* hit, bool rejectInside);
float SweepPrim4AB950_4AC060(const Box_4AC060* box, const CVec4A_4AC060* dir, void* prim, float t, Hit_4AC060* hit);

__forceinline bool SweepMeshInline_4AC060(const CVec4A_4AC060* from, const CVec4A_4AC060* dir, float* t, Node_4AC060* set, Node_4AC060* box, Hit_4AC060* hit,
                                   bool rejectInside)
{
    CVec4A_4AC060 to;
    to = *from;
    to.ScaleAdd(dir, *t);
    if (rejectInside && IsPointInGoodSpace(set, &to))
        return false;
    float best = 1.0f;
    bool found = false;
    int material = 0;
    ((Node_4AC060*&)g_RayVsBSPInfo.m_clip) = box;
    if (box) {
        CVec4A_4AC060 r;
        r.Set(g_RayVsBSPInfo.m_radius, g_RayVsBSPInfo.m_radius, g_RayVsBSPInfo.m_radius, 1.0f);
        ((CVec4A_4AC060&)g_RayVsBSPInfo.m_min).SetDiff(&((Node_4AC060*&)g_RayVsBSPInfo.m_clip)->m_min, &r);
        ((CVec4A_4AC060&)g_RayVsBSPInfo.m_max).SetSum(&((Node_4AC060*&)g_RayVsBSPInfo.m_clip)->m_max, &r);
    }
    for (u32 i = 0; i < set->m_hullCount; i++) {
        Hull_4AC060* hl = &set->m_hulls[i]; BspNode_4AC060* tree = hl->m_nodes;
        if (tree) {
            ((BspNode_4AC060*&)g_RayVsBSPInfo.m_nodes) = tree;
            ((BspNode_4AC060*&)g_RayVsBSPInfo.m_node) = tree;
            if (RayHitsBSP2(from, &to) && g_RayVsBSPInfo.m_frac < best) {
                best = g_RayVsBSPInfo.m_frac;
                material = ((int&)g_RayVsBSPInfo.m_hitId);
                if (hit) {
                    hit->m_material = set->m_hulls[i].m_8;
                    hit->m_normal = ((CVec4A_4AC060&)g_RayVsBSPInfo.m_hitPlane);
                    hit->m_pos = ((CVec4A_4AC060&)g_RayVsBSPInfo.m_hitPoint);
                }
                if (((Body_4AC060*&)gCollisionHistory))
                    ((Body_4AC060*&)gCollisionHistory)->m_a0 = g_RayVsBSPInfo.m_58;
                found = true;
            }
        }
    }
    if (found) {
        *t = best * *t;
        if (hit) {
            hit->m_time = *t;
            hit->m_surface = ((Materials_4AC060*&)gCollisionProcess)->Lookup(material);
        }
    }
    return found;
}

// FUNCTION: PMR 0x004AC060 // PSP: OBoxHitsBSP(const CollisionLib::OBox*, const Vector*, CollisionLib::CollisionCell*, float*, CollisionLib::CollisionInfo*)
bool OBoxHitsBSP(Box_4AC060* box, const CVec4A_4AC060* dir, Node_4AC060* node, float* t, Hit_4AC060* hit)
{
    World_4AC060* w = ((World_4AC060*&)gCollisionGrid);
    if (w) {
        float best = *t;
        u8 hitHull = 0;
        u8 hitPrim = 0;
        int material = 0;
        if (node->m_hullCount || node->m_primCount) {
            CVec4A_4AC060 pos;
            CVec4A_4AC060 normal;
            pos = box->m_centre;
            for (u32 i = 0; i < node->m_primCount; i++) {
                if (!(best > 0.0f))
                    break;
                Prim_4AC060* p = &w->m_prims[node->m_prims[i]];
                float d = SweepPrim4AB950_4AC060(box, dir, p->m_10, best, hit);
                if (d < best) {
                    best = d;
                    hitPrim = 1;
                    if (hit) {
                        normal.SetPoint(p, 1.0f);
                        material = p->m_material;
                    }
                }
            }
            u8 inside = 0;
            CVec4A_4AC060 back;
            back.SetNormalized(dir);
            u32 j = 0;
            CVec4A_4AC060* cur = box->m_corners;
            for (; j < 8; j++, cur++) {
                if (!(best > 0.0f))
                    break;
                CVec4A_4AC060 e;
                e.SetDiff(cur, &box->m_centre);
                e.Normalize();
                Hit_4AC060 h;
                float dd = Dot_4AC060(&e, &back);
                if (dd > 0.0f) {
                    float k = 0.98f;
                    if (SweepMeshInline_4AC060(&box->m_centre, &e, &k, node, node, &h, true)) {
                        hitHull = 1;
                        best = 0.0f;
                        pos = *cur;
                        normal = h.m_normal;
                        inside = 1;
                        continue;
                    }
                }
                if (dd > -0.8f && SweepMesh4AAA30_4AC060(cur, dir, &best, node, node, &h, false)) {
                    hitHull = 1;
                    pos = *cur;
                    normal = h.m_normal;
                }
            }
            if (hitPrim || hitHull) {
                if (hit) {
                    hit->m_surface = ((Materials_4AC060*&)gCollisionProcess)->Lookup(material);
                    hit->m_pos = pos;
                    hit->m_pos.ScaleAdd(dir, best);
                    hit->m_4 = 0;
                    hit->m_material = 0;
                    hit->m_normal = normal;
                    hit->m_84 = inside;
                }
                *t = best;
                return true;
            }
        }
    }
    return false;
}

bool OverlapPrim4A92B0_4AC060(Box_4AC060* b, void* prim, __w64 int f);
// FUNCTION: PMR 0x004AAD20
bool OverlapMesh4AAD20(Box_4AC060* b, Node_4AC060* node, __w64 int f)
{
    World_4AC060* w = ((World_4AC060*&)gCollisionGrid);
    if (w && (node->m_hullCount || node->m_primCount)) {
        for (u32 i = 0; i < node->m_primCount; i++) {
            Prim_4AC060* p = &w->m_prims[node->m_prims[i]];
            if (OverlapPrim4A92B0_4AC060(b, p->m_10, f))
                return true;
        }
        for (u32 i = 0; i < 8; i++) {
            if (IsPointInGoodSpace(node, &b->m_corners[i]))
                return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x004AADC0
bool OverlapMeshPrims4AADC0(Box_4AC060* b, Node_4AC060* node, __w64 int f)
{
    World_4AC060* w = ((World_4AC060*&)gCollisionGrid);
    if (w && (node->m_hullCount || node->m_primCount)) {
        for (u32 i = 0; i < node->m_primCount; i++) {
            Prim_4AC060* p = &w->m_prims[node->m_prims[i]];
            if (OverlapPrim4A92B0_4AC060(b, p->m_10, f))
                return true;
        }
    }
    return false;
}

struct Vec3_4AC5E0;
float Dot_47A5A0(const Vec3_4AC5E0* a, const Vec3_4AC5E0* b);
struct Vec3_4AC5E0 { float x, y, z; float D(const Vec3_4AC5E0* v) const { return Dot_47A5A0(this, v); } };
struct Poly4AC5E0 { u8 pad0[PMR_VIEW_SIZE(0x18, 0x1C)]; u16 m_stamp; u8 pad1a[PMR_VIEW_SIZE(6, 0xA)]; };
struct World4AC5E0 { u8 pad0[PMR_VIEW_SIZE(0x4C, 0x58)]; Poly4AC5E0* m_polys; u8 pad50[PMR_VIEW_SIZE(8, 0x10)]; int m_mode; };
struct Node4AC5E0 { u8 pad0[PMR_VIEW_SIZE(0x28, 0x30)]; u32* m_polys; u32 m_count; };
struct Box4AC5E0
{
    Vec3_4AC5E0 m_centre;
    u8 padc[0x94];
    Vec3_4AC5E0* m_axes[3];
    u8 padac[PMR_VIEW_SIZE(4, 0x8)];
    float m_proj[3];
    u8 padbc[4];
    float m_dirProj[3];
};
extern u16 iCurrentSweep;
bool OBoxHitsCellZeroTime(Box4AC5E0* b, Node4AC5E0* node, Hit_4AC060* hit);
bool OBoxHitsBSP(Box4AC5E0* b, const Vec3_4AC5E0* dir, Node4AC5E0* node, float* t, Hit_4AC060* hit);
float SweepPoly4AB040(Box4AC5E0* b, Poly4AC5E0* p, const Vec3_4AC5E0* dir, float t, Hit_4AC060* hit);
// FUNCTION: PMR 0x004AC5E0 // PSP: OBoxHitsCell(const CollisionLib::OBox*, const Vector*, CollisionLib::CollisionCell*, float*, CollisionLib::CollisionInfo*)
bool OBoxHitsCell(Box4AC5E0* b, const Vec3_4AC5E0* dir, Node4AC5E0* node, float* t, Hit_4AC060* hit)
{
    bool found = false;
    World4AC5E0* w = (World4AC5E0*)((World_4AC060*&)gCollisionGrid);
    if (w) {
        if (dir == &((Vec3_4AC5E0&)Vector_Base::m_zero))
            return OBoxHitsCellZeroTime(b, node, hit);
        b->m_proj[0] = (b->m_axes[0]->D(&b->m_centre));
        b->m_proj[1] = (b->m_axes[1]->D(&b->m_centre));
        b->m_proj[2] = (b->m_axes[2]->D(&b->m_centre));
        b->m_dirProj[0] = -(b->m_axes[0]->D(dir));
        b->m_dirProj[1] = -(b->m_axes[1]->D(dir));
        b->m_dirProj[2] = -(b->m_axes[2]->D(dir));
        if (w->m_mode == 1)
            found = OBoxHitsBSP(b, dir, node, t, hit);
        else {
            float best = *t;
            for (u32 i = 0; i < node->m_count; i++) {
                Poly4AC5E0* p = &w->m_polys[node->m_polys[i]];
                if (p->m_stamp != iCurrentSweep) {
                    p->m_stamp = iCurrentSweep;
                    float d = SweepPoly4AB040(b, p, dir, best, hit);
                    if (d < best) {
                        best = d;
                        found = true;
                    }
                }
            }
            if (found)
                *t = best;
        }
    }
    return found;
}

class __declspec(align(16)) Vec4A_4A7540
{
public:
    float x, y, z, w;
};
struct __declspec(align(16)) Mat4A_4A7540 { float r[12]; };
struct Color32_4A7540
{
    u8 r, g, b, a;
    Color32_4A7540() {}
    Color32_4A7540(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; }
};
class Flags4A4A80 { public: bool HasRenderFlags(u32 mask); };

class Renderer4A7540
{
public:
    virtual void V0();
    virtual u32 Filter(u32 key);
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void V6();
    virtual void DrawBox(void* world, Mat4A_4A7540* xform, Color32_4A7540 c);
    virtual void DrawSphere(Vec4A_4A7540* c, float r, Color32_4A7540 col);
};
struct Part4A7540 { u8 m_0; u8 m_type; u8 pad2[2]; u32 m_4; void* m_8; u8 padc[PMR_VIEW_SIZE(4, 8)]; float m_10; union { float m_14; void* m_14p; }; };
class BodyHooks4A7540
{
public:
    virtual void V0();
    virtual bool GetSphere(Vec4A_4A7540* c, float* r);
};
namespace CollisionLib { class CollisionQuery; }
namespace CollisionLib { class CollisionNode
{
public:
    CollisionLib::CollisionQuery* m_owner;
    bool m_active;
    u8 pad5[PMR_VIEW_SIZE(0xB, 0x7)];
    Vec4A_4A7540 m_scale;
    float m_max;
    __w64 unsigned int m_24;
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
    u8 pad28[8];
#endif
    Mat4A_4A7540 m_xform;
    Vec4A_4A7540 m_point;
    int m_index;
    int m_part;
    u32 m_group;
    u32 m_filter;
    Part4A7540* m_cur;
    Renderer4A7540* m_keys;
    u8 m_88;
    u8 pad89[PMR_VIEW_SIZE(0x17, 0x1F)];
    u8 m_hasType;
    u8 padA1[3];
    int m_typeOverride;
    u8 padA8[PMR_VIEW_SIZE(0x1E0 - 0xA8, 0x200 - 0xB8)];
    CollisionNode(CollisionLib::CollisionQuery* b, Renderer4A7540* k) { m_owner = b; m_active = true; m_keys = k; Reset(); }
    void Reset() { m_part = -1; m_index = -1; m_group = 0; m_cur = 0; }
    int Type() { if (m_hasType) return m_typeOverride; return m_cur->m_type; }
    bool InitNext(u32 mask);
    void* GetBoundingBox(int unused);
}; }
namespace CollisionLib { class CollisionQuery
{
public:
    u8 pad0[0x60];
    Vec4A_4A7540 m_60;
    int m_70;
    u8 pad74[6];
    u8 m_7a;
    u8 m_7b;
    u8 pad7c[4];
    u32 m_80;
    BodyHooks4A7540* m_84;
    void* m_88;
    void DrawCollision(Renderer4A7540* r, Flags4A4A80* flags);
}; }

// FUNCTION: PMR 0x004A7540 // PSP: CollisionLib::CollisionQuery::DrawCollision(CollisionLib::CollisionProcess_Base*, CollisionLib::CollisionManager*)
void CollisionLib::CollisionQuery::DrawCollision(Renderer4A7540* r, Flags4A4A80* flags)
{
    Color32_4A7540 color;
    {
        Vec4A_4A7540 c;
        float radius;
        if (m_84 && flags->HasRenderFlags(2) && m_84->GetSphere(&c, &radius)) {
            color = Color32_4A7540(0, 0, 0xFF, 0x50);
            r->DrawSphere(&c, radius, color);
        }
    }
    if (m_88) {
        CollisionLib::CollisionNode it(this, r);
        for (u32 j = 0; j < 2; j++) {
            switch (j) {
            case 0:
                if (!flags->HasRenderFlags(1))
                    continue;
                m_70 = 0;
                it.Reset();
                color = Color32_4A7540(0xFF, 0, 0, 0xFF);
                break;
            case 1:
                if (!flags->HasRenderFlags(4))
                    continue;
                m_70 = 1;
                it.Reset();
                color = Color32_4A7540(0, 0xFF, 0, 0xFF);
                break;
            }
            while (it.InitNext(-1)) {
                switch (it.Type()) {
                case 0:
                case 3:
                    r->DrawBox(it.GetBoundingBox(0), &it.m_xform, color);
                    break;
                case 2:
                case 10:
                    color.a = 0x50;
                    {
                    float s = it.m_max;
                    if (it.m_owner->m_7b)
                        s *= it.m_owner->m_60.w;
                    else
                        s *= it.m_cur->m_14;
                    r->DrawSphere(&it.m_point, s, color);
                    }
                    break;
                }
            }
        }
        if (flags->HasRenderFlags(8))
            r->DrawSphere(&m_60, m_60.w, Color32_4A7540(0xFF, 0xFF, 0, 0x50));
    }
}

class __declspec(align(16)) CVec4A_4A8260 {
public:
    float x, y, z, w;
    CVec4A_4A8260& operator=(const CVec4A_4A8260& o);
    void SetDiff(const CVec4A_4A8260* a, const CVec4A_4A8260* b);
    float LengthSq() const;
    void SetScaled(const CVec4A_4A8260* v, float s);
    void SetSum(const CVec4A_4A8260* a, const CVec4A_4A8260* b);
    void Cross(const CVec4A_4A8260* a, const CVec4A_4A8260* b);
    void Normalize();
    void SetPoint(const CVec4A_4A8260* v, float w);
};
float Dot_4A8260(const CVec4A_4A8260* a, const CVec4A_4A8260* b);
struct Hit_4A8260 { u8 pad[PMR_VIEW_SIZE(0x30, 0x50)]; CVec4A_4A8260 m_pos; CVec4A_4A8260 m_normal; };
// FUNCTION: PMR 0x004A8260 // PSP: Ray_Vs_Sphere(const Vector&, const Vector&, float*, const Sphere&, CollisionLib::CollisionInfo*)
bool Ray_Vs_Sphere(const CVec4A_4A8260* from, const CVec4A_4A8260* dir, float* t, const CVec4A_4A8260* sphere, Hit_4A8260* hit)
{
    float r = sphere->w;
    float r2 = r * r;
    CVec4A_4A8260 diff;
    diff.SetDiff(sphere, from);
    float d2 = diff.LengthSq();
    CVec4A_4A8260 move;
    move.SetScaled(dir, *t);
    CVec4A_4A8260 end;
    end.SetSum(&move, from);
    float k = (Dot_4A8260(&move, &diff));
    CVec4A_4A8260 diff2;
    diff2.SetDiff(sphere, &end);
    float dot2 = Dot_4A8260(&move, &diff2);
    float e2 = diff2.LengthSq();
    CVec4A_4A8260 c;
    c.Cross(&move, &diff);
    float c2 = c.LengthSq();
    float l2 = move.LengthSq();
    CVec4A_4A8260 n;
    if (k > 0.0f && (dot2 < 0.0f || e2 < r2) && c2 < l2 * r2 && l2 > 1e-5f) {
        k = 1.0f / (float)sqrt(l2);
        n.x = move.x * k;
        n.y = move.y * k;
        n.z = move.z * k;
        float s = (Dot_4A8260(&n, &diff));
        k = (s - sqrt(r2 - c2 / l2)) * *t * k;
        if (hit) {
            hit->m_pos.x = k * dir->x + from->x;
            hit->m_pos.y = k * dir->y + from->y;
            hit->m_pos.z = k * dir->z + from->z;
            CVec4A_4A8260 nn;
            nn.SetDiff(&hit->m_pos, sphere);
            nn.Normalize();
            hit->m_normal.SetPoint(&nn, 1.0f);
        }
        *t = k;
        return true;
    }
    if (d2 < r2) {
        if (hit) {
            hit->m_pos = *from;
            n.SetDiff(&hit->m_pos, sphere);
            if (n.LengthSq() == 0.0f) {
                if (dir->LengthSq() == 0.0f) {
                    n.x = 0.0f;
                    n.y = 1.0f;
                    n.z = 0.0f;
                } else {
                    n.x = -dir->x;
                    n.y = -dir->y;
                    n.z = -dir->z;
                }
            }
            n.Normalize();
            hit->m_normal.SetPoint(&n, 1.0f);
        }
        *t = 0.0f;
        return true;
    }
    return false;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(CollisionLib::CollisionNode, m_scale) == 0x10 && __builtin_offsetof(CollisionLib::CollisionNode, m_24) == 0x28
    && __builtin_offsetof(CollisionLib::CollisionNode, m_xform) == 0x30 && __builtin_offsetof(CollisionLib::CollisionNode, m_cur) == 0x80
    && __builtin_offsetof(CollisionLib::CollisionNode, m_keys) == 0x88 && __builtin_offsetof(CollisionLib::CollisionNode, m_hasType) == 0xB0
    && __builtin_offsetof(CollisionLib::CollisionNode, m_typeOverride) == 0xB4 && sizeof(CollisionLib::CollisionNode) == 0x200,
    "unit_004A89F0.cpp's CollisionNode view");
#endif
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Hull4A8890, m_planes) == 0x30 && __builtin_offsetof(Hull4A8890, m_count) == 0x38
    && __builtin_offsetof(Part4A7540, m_10) == 0x18 && __builtin_offsetof(Part4A7540, m_14) == 0x20), "CollisionCell / Script_CollisionShape views natively");
#endif
