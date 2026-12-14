#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"

class Plane_Base;
extern "C" bool FloatsEqual(float a, float b, float eps);

extern const float g_4F84B8;    // 0.0f
extern const float g_4F853C;    // -1.0f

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
u8 Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo* s);

struct Box4AB950
{
    Vector m_center;
    Vector m_corners[8];
    float m_ext[4];
    Vector* m_axes[3];
    __w64 unsigned int m_ac;   // (Script_OuterBox*)
    float m_centerDot[3];
    u32 m_bc;
    float m_velDot[3];
    u32 m_cc;
    Vector* Axis(int i) { return m_axes[i]; }
};
struct Hit4AB950
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Plane m_normal;
};
bool BoxSegment4AB950(Box4AB950* box, Vector* seg, Hit4AB950* hit);
#if defined(_MSC_VER) || __SIZEOF_POINTER__ == 4
void CollisionTriCache_Set(Box4AB950* box, Vector* seg, Vector* pos, Vector* normal);
#else
class CVec4_4A9B40;
void CollisionTriCache_Set(int a, int b, const CVec4_4A9B40* pos, const CVec4_4A9B40* normal);
static inline void CollisionTriCache_Set(Box4AB950* box, Vector* seg, Vector* pos, Vector* normal)
{
    CollisionTriCache_Set((int)(__INTPTR_TYPE__)box, (int)(__INTPTR_TYPE__)seg, (const CVec4_4A9B40*)pos, (const CVec4_4A9B40*)normal);
}
#endif

// FUNCTION: PMR 0x004AB950 // PSP: OBoxHitsSegment(const CollisionLib::OBox*, const Vector*, Vector*, float, CollisionLib::CollisionInfo*)
float OBoxHitsSegment(Box4AB950* box, Vector* vel, Vector* seg, float t, Hit4AB950* hit)
{
    u8 kind = 0;
    u32 corner = 0;
    u8 axisIdx = 0;
    u8 side = 99;
    CollisionLib::DividingAxisInfo slab;
    slab.tmax = t;
    slab.tmin = 0.0f;
    int i;
    for (i = 0; i < 3; i++) {
        float d0 = (DotProduct(*box->Axis(i), seg[0]));
        float d1 = DotProduct(*box->Axis(i), seg[1]);
        u8 hi, lo;
        if (d0 > d1) {
            slab.p0 = d1;
            hi = 1;
            lo = 0;
            slab.p1 = d0;
        } else {
            slab.p1 = d1;
            hi = 0;
            lo = 1;
            slab.p0 = d0;
        }
        slab.d = box->m_velDot[i];
        float c = box->m_centerDot[i];
        slab.q1 = c + box->m_ext[i];
        slab.q0 = c - box->m_ext[i];
        switch (Collision_ProcessDividingAxis(&slab)) {
        case 0:
            return t;
        case 2:
            axisIdx = (u8)(i + 3);
            side = hi;
            kind = 1;
            break;
        case 3:
            axisIdx = (u8)i;
            side = lo;
            kind = 1;
            break;
        }
    }
    Vector axis;
    {
        Vector dir;
        dir.Sub(seg[0], seg[1]);
        u32 j;
        for (j = 0; j < 3; j++) {
            u8 kMax = 0;
            u8 kMin = 0;
            axis.Cross(*box->m_axes[j], dir);
            slab.q0 = slab.q1 = DotProduct(axis, box->m_corners[0]);
            u32 k;
            for (k = 1; k < 8; k++) {
                float d = DotProduct(axis, box->m_corners[k]);
                if (d < slab.q0) {
                    slab.q0 = d;
                    kMin = (u8)k;
                } else if (d > slab.q1) {
                    slab.q1 = d;
                    kMax = (u8)k;
                }
            }
            slab.p0 = slab.p1 = DotProduct(axis, seg[0]);
            slab.d = -(DotProduct(axis, *vel));
            switch (Collision_ProcessDividingAxis(&slab)) {
            case 0:
                return t;
            case 2:
                axisIdx = (u8)j;
                corner = kMax;
                kind = 3;
                break;
            case 3:
                axisIdx = (u8)j;
                corner = kMin;
                kind = 3;
                break;
            }
        }
    }
    if (hit && slab.tmin < t) {
        box->m_cc = 0;
        switch (kind) {
        default:
            slab.tmin = 0.0f;
            BoxSegment4AB950(box, seg, hit);
            return slab.tmin;
        case 3: {
            Vector** ax = &box->m_axes[axisIdx];
            Vector n;
            n.Cross(*(*ax), *vel);
            Plane plane;
            plane(n, box->m_corners[corner]);
            float da = seg[0].Distance(plane);
            float db = seg[1].Distance(plane);
            if (FloatsEqual(da - db, 0.0f, 1e-5f)) {
                hit->m_pos = seg[0];
                hit->m_normal.x = -vel->x;
                hit->m_normal.y = -vel->y;
                hit->m_normal.z = -vel->z;
                hit->m_normal.Normalize();
            } else {
                float s = da / (da - db);
                Vector d;
                d.Sub(seg[1], seg[0]);
                hit->m_pos.x = d.x * s + seg->x;
                hit->m_pos.y = d.y * s + seg->y;
                hit->m_pos.z = d.z * s + seg->z;
                axis.Cross(*(*ax), d);
                axis.Normalize();
                if (DotProduct(axis, *vel) > g_4F84B8) {
                    axis.x *= g_4F853C;
                    axis.y *= g_4F853C;
                    axis.z *= g_4F853C;
                }
                hit->m_normal(axis, 1.0f);
            }
            CollisionTriCache_Set(box, seg, &hit->m_pos, &hit->m_normal);
            break;
        }
        case 1:
            hit->m_pos = seg[side];
            hit->m_normal(*(box->m_axes[axisIdx % 3]), 1.0f);
            if (axisIdx >= 3) {
                hit->m_normal.x *= -1.0f;
                hit->m_normal.y *= -1.0f;
                hit->m_normal.z *= -1.0f;
            }
            CollisionTriCache_Set(box, seg, &hit->m_pos, &hit->m_normal);
            break;
        }
    }
    return slab.tmin;
}
