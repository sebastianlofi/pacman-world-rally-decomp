#include "pmr/types.h"
#include "pmr/ViewSize.h"

class __declspec(align(16)) Vector_Base
{
public:
    float x, y, z, w;
    Vector_Base& operator=(const Vector_Base& o);
    void Normalize();
    void Add(const Vector_Base* a, const Vector_Base* b);
    void Sub(const Vector_Base* a, const Vector_Base* b);
    void Cross(const Vector_Base* a, const Vector_Base* b);
    void SetPoint(const Vector_Base* v, float w);
    void PlaneNormalize();
    float Distance(const Vector_Base* plane) const;
    void SetPlane(const Vector_Base* normal, const Vector_Base* point);
};
float DotProduct(const Vector_Base* a, const Vector_Base* b);
extern "C" bool FloatsEqual(float a, float b, float eps);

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
#include <math.h>
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(noinline) u8 Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo* s)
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
#else
u8 Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo* s);
#endif

struct VecP { Vector_Base* p; };
struct CVecP { const Vector_Base* p; };
struct PolyB040
{
    VecP Verts() const { VecP r; r.p = m_verts; return r; }
    VecP PlaneP() { VecP r; r.p = &m_plane; return r; }
    VecP VertP(int i) { VecP r; r.p = &m_verts[i]; return r; }
    Vector_Base m_plane;
    Vector_Base* m_verts;
    u32 m_count;
    u8 pad18[4];
    int m_material;
};
struct BoxB040
{
    Vector_Base m_center;
    Vector_Base m_corners[8];
    float m_ext[4];
    Vector_Base* m_axes[3];
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
    u8 padAC[0xCC - 0xAC];
    mutable PolyB040* m_cc;
#else
    u8 padAC[0x24];
    mutable u32 m_cc;
#endif
    Vector_Base* Axis(int i) const { return m_axes[i]; }
    VecP AxisP(int i) const { VecP r; r.p = m_axes[i]; return r; }
    CVecP CornerP(int i) const { CVecP r; r.p = &m_corners[i]; return r; }
    CVecP CenterP() const { CVecP r; r.p = &m_center; return r; }
    struct VecPP { Vector_Base** pp;
    };
    VecPP AxesP(int i) { VecPP r; r.pp = &m_axes[i]; return r; }
};
struct HitB040
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector_Base m_pos;
    Vector_Base m_normal;
    u8 pad50[0x60 - 0x50];
    __w64 int m_material;
};
class MaterialsB040 { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual __w64 int Lookup(int id); };
namespace CollisionLib { class CollisionGrid; class CollisionProcess_Base; class CollisionHistory; }
extern CollisionLib::CollisionGrid* gCollisionGrid;
extern CollisionLib::CollisionProcess_Base* gCollisionProcess;
extern CollisionLib::CollisionHistory* gCollisionHistory;
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
void CollisionTriCache_Set(const BoxB040* a, PolyB040* b, Vector_Base* pos, Vector_Base* normal);
bool CollisionTriCache_Get(const BoxB040* a, PolyB040* b, Vector_Base* pos, Vector_Base* normal);
#else
class CVec4_4A9B40;
void CollisionTriCache_Set(int a, int b, const CVec4_4A9B40* pos, const CVec4_4A9B40* normal);
bool Find4A9C20(int a, int b, Vector_Base* p, Vector_Base* q);
static inline void CollisionTriCache_Set(const BoxB040* a, PolyB040* b, Vector_Base* pos, Vector_Base* normal)
{
    CollisionTriCache_Set((int)(__INTPTR_TYPE__)a, (int)(__INTPTR_TYPE__)b, (const CVec4_4A9B40*)pos, (const CVec4_4A9B40*)normal);
}
static inline bool CollisionTriCache_Get(const BoxB040* a, PolyB040* b, Vector_Base* pos, Vector_Base* normal)
{
    return Find4A9C20((int)(__INTPTR_TYPE__)a, (int)(__INTPTR_TYPE__)b, pos, normal);
}
#endif

// FUNCTION: PMR 0x004AB040 // PSP: OOBHitsPoly(const CollisionLib::OBox*, CollisionLib::CDPoly*, const Vector*, float, CollisionLib::CollisionInfo*) // STANDIN: volatile read of slab.tmin in the shared return
float OOBHitsPoly(const BoxB040* a, PolyB040* p, const Vector_Base* vel, float t, HitB040* hit)
{
    CollisionLib::DividingAxisInfo slab;
    Vector_Base tmp;
    slab.tmin = 0.0f;
    slab.tmax = t;
    if (((void*&)gCollisionGrid)) {
        float nd = -p->m_plane.w;
        u8 kind = 0;
        u8 axisIdx = 0;
        u8 side = 99;
        u8 edgeV = 99;
        u8 side2 = 0;
        int i;
        for (i = 0; i < 3; i++) {
            u8 minIdx = 0;
            u8 maxIdx = 0;
            slab.p0 = slab.p1 = DotProduct(a->AxisP(i).p, &p->Verts().p[0]);
            u32 k;
            for (k = 1; k < p->m_count; k++) {
                float d = DotProduct(a->Axis(i), p->VertP(k).p);
                if (d < slab.p0) {
                    slab.p0 = d;
                    minIdx = (u8)k;
                } else if (d > slab.p1) {
                    slab.p1 = d;
                    maxIdx = (u8)k;
                }
            }
            slab.d = -((void)0, DotProduct(a->Axis(i), vel));
            float c = DotProduct(a->AxisP(i).p, &a->m_center);
            slab.q1 = c + a->m_ext[i];
            slab.q0 = c - a->m_ext[i];
            switch (Collision_ProcessDividingAxis(&slab)) {
            case 0:
                return t;
            case 2:
                axisIdx = (u8)(i + 3);
                side = minIdx;
                kind = 1;
                break;
            case 3:
                axisIdx = (u8)i;
                side = maxIdx;
                kind = 1;
                break;
            }
        }
        i = 0;
        slab.q0 = slab.q1 = DotProduct(&p->m_plane, &a->m_corners[0]);
        u32 k;
        for (k = 1; k < 8; k++) {
            float d = DotProduct(&p->m_plane, &a->m_corners[k]);
            if (d < slab.q0) {
                slab.q0 = d;
                i = (u8)k;
            } else if (d > slab.q1) {
                slab.q1 = d;
            }
        }
        slab.d = -((void)0, DotProduct(&p->m_plane, vel));
        slab.p1 = slab.p0 = nd;
        switch (Collision_ProcessDividingAxis(&slab)) {
        case 0:
            return t;
        case 2: ;
        case 3:
            kind = 2;
            break;
        }
        int e;
        int prev;
        for (e = 0, prev = p->m_count - 1; e < (int)p->m_count; prev = e, e++) {
            Vector_Base edge;
            Vector_Base axis;
            edge.Sub(&p->m_verts[e], &p->m_verts[prev]);
            int j;
            for (j = 0; j < 3; j++) {
                u8 maxIdx = 0;
                u8 minIdx = 0;
                axis.Cross(a->m_axes[j], &edge);
                slab.q0 = slab.q1 = DotProduct(&axis, a->m_corners);
                int m;
                for (m = 1; m < 8; m++) {
                    float d = DotProduct(&axis, &a->m_corners[m]);
                    if (d < slab.q0) {
                        slab.q0 = d;
                        minIdx = (u8)m;
                    } else if (d > slab.q1) {
                        slab.q1 = d;
                        maxIdx = (u8)m;
                    }
                }
                float d0 = ((void)0, DotProduct(&axis, p->VertP(e).p));
                float d1 = DotProduct(&axis, p->VertP((int)p->m_verts[e].w).p);
                u8 va;
                u8 vb;
                if (d0 > d1) {
                    slab.p0 = d1;
                    slab.p1 = d0;
                    va = (u8)p->m_verts[e].w;
                    vb = (u8)e;
                } else {
                    slab.p1 = d1;
                    slab.p0 = d0;
                    vb = (u8)p->m_verts[e].w;
                    va = (u8)e;
                }
                slab.d = -((void)0, DotProduct(&axis, vel));
                switch (Collision_ProcessDividingAxis(&slab)) {
                case 0:
                    return t;
                case 2:
                    kind = 3;
                    edgeV = (u8)e;
                    side2 = va;
                    axisIdx = (u8)j;
                    i = maxIdx;
                    break;
                case 3:
                    kind = 3;
                    edgeV = (u8)e;
                    side2 = vb;
                    axisIdx = (u8)j;
                    i = minIdx;
                    break;
                }
            }
        }
        if (hit && slab.tmin < t) {
            hit->m_material = ((MaterialsB040*&)gCollisionProcess)->Lookup(p->m_material);
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
            a->m_cc = p;
#else
            a->m_cc = (u32)(__UINTPTR_TYPE__)p;
#endif
            Vector_Base* pos;
 Vector_Base* normal;
            switch (kind) {
            default: {
                normal = &hit->m_normal;
                pos = &hit->m_pos;
                if (!CollisionTriCache_Get(a, p, pos, normal)) {
                    *pos = p->m_verts[0];
                    *normal = p->m_plane;
                }
                tmp = *normal;
                break;
            }
            case 3: {
                Vector_Base v0;
                v0 = p->m_verts[edgeV];
                Vector_Base v1;
                v1 = p->m_verts[(p->m_count - 1 + edgeV) % p->m_count];
                Vector_Base* const* axp;
                axp = &a->m_axes[axisIdx];
                Vector_Base cr;
                cr.Cross(*axp, vel);
                Vector_Base plane;
                plane.SetPlane(&cr, &a->m_corners[i]);
                Vector_Base v2;
                v2 = p->m_verts[side2];
                Vector_Base ed;
                ed.Sub(&v1, &v0);
                Vector_Base mid;
                mid.Add(&v2, &ed);
                float da = v2.Distance(&plane);
                float db = mid.Distance(&plane);
                float dq;
                float dr;
                {
                    Vector_Base q;
                    q = a->m_corners[i];
                    Vector_Base r;
                    r.x = q.x + (*axp)->x;
                    r.y = q.y + (*axp)->y;
                    r.z = q.z + (*axp)->z;
                    dq = q.Distance(&p->m_plane);
                    dr = r.Distance(&p->m_plane);
                }
                if (FloatsEqual(dq, 0.0f, 0.1f) && FloatsEqual(dr, 0.0f, 0.1f)) {
                    pos = &hit->m_pos;
                    *pos = a->m_corners[i];
                    pos->x += slab.tmin * vel->x;
                    hit->m_pos.y += slab.tmin * vel->y;
                    hit->m_pos.z += slab.tmin * vel->z;
                    normal = &hit->m_normal;
                    *normal = p->m_plane;
                    CollisionTriCache_Set(a, p, pos, normal);
                    return slab.tmin;
                } else {
                    float diff = da - db;
                    if (FloatsEqual(diff, 0.0f, 1e-5f)) {
                        pos = &hit->m_pos;
                        *pos = p->m_verts[side2];
                        hit->m_normal.x = -vel->x;
                        hit->m_normal.y = -vel->y;
                        hit->m_normal.z = -vel->z;
                        hit->m_normal.PlaneNormalize();
                        normal = &hit->m_normal;
                    } else {
                        float s = da / diff;
                        pos = &hit->m_pos;
                        hit->m_pos.x = ed.x * s + v2.x;
                        hit->m_pos.y = ed.y * s + v2.y;
                        hit->m_pos.z = ed.z * s + v2.z;
                        Vector_Base n;
                        n.Cross(*axp, &ed);
                        n.Normalize();
                        if (DotProduct(&n, vel) > 0.0f) {
                            n.x *= -1.0f;
                            n.y *= -1.0f;
                            n.z *= -1.0f;
                        }
                        normal = &hit->m_normal;
                        normal->SetPoint(&n, 1.0f);
                    }
                    CollisionTriCache_Set(a, p, pos, normal);
                    return slab.tmin;
                }
            }
            case 2:
                pos = &hit->m_pos;
                *pos = a->m_corners[i];
                pos->x += slab.tmin * vel->x;
                hit->m_pos.y += slab.tmin * vel->y;
                hit->m_pos.z += slab.tmin * vel->z;
                normal = &hit->m_normal;
                *normal = p->m_plane;
                CollisionTriCache_Set(a, p, pos, normal);
                break;
            case 1:
                pos = &hit->m_pos;
                *pos = *p->VertP(side).p;
                normal = &hit->m_normal;
                normal->SetPoint(a->m_axes[axisIdx % 3], 1.0f);
                if (axisIdx >= 3) {
                    hit->m_normal.x *= -1.0f;
                    hit->m_normal.y *= -1.0f;
                    hit->m_normal.z *= -1.0f;
                }
                CollisionTriCache_Set(a, p, pos, normal);
                return slab.tmin;
            }
        }
    }
    return *(volatile float*)&slab.tmin;
}

#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(BoxB040, m_cc) == 0xDC, "BoxB040::m_cc is not at OBox::m_cc's native place");
#endif
