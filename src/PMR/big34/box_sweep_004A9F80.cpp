#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"
#include <math.h>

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
u8 Collision_ProcessDividingAxis(CollisionLib::DividingAxisInfo* s);

struct Box4A9F80
{
    Vector m_center;
    Vector m_corners[8];
    float m_ext[4];
    Vector* m_axes[3];
    Vector* Axis(int i) { return m_axes[i]; }
};
struct Hit4A9F80
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Plane m_normal;
};
#if defined(_MSC_VER)
void CollisionPairCache_Set(Box4A9F80* a, Box4A9F80* b, Vector* pos, Vector* normal);
bool Overlap4A9B40(Box4A9F80* a, Box4A9F80* b, Vector* pos, Vector* normal);
#else
class CVec4_4A9B40;
void CollisionPairCache_Set(int a, int b, const CVec4_4A9B40* pos, const CVec4_4A9B40* normal);
bool TakeContact4A9B40(int a, int b, CVec4_4A9B40* pos, CVec4_4A9B40* normal);
static inline void CollisionPairCache_Set(Box4A9F80* a, Box4A9F80* b, Vector* pos, Vector* normal)
{
    CollisionPairCache_Set((int)(__INTPTR_TYPE__)a, (int)(__INTPTR_TYPE__)b, (const CVec4_4A9B40*)pos, (const CVec4_4A9B40*)normal);
}
static inline bool Overlap4A9B40(Box4A9F80* a, Box4A9F80* b, Vector* pos, Vector* normal)
{
    return TakeContact4A9B40((int)(__INTPTR_TYPE__)a, (int)(__INTPTR_TYPE__)b, (CVec4_4A9B40*)pos, (CVec4_4A9B40*)normal);
}
#endif

// FUNCTION: PMR 0x004A9F80 // PSP: OBoxHitsOBox(const CollisionLib::OBox*, const Vector*, const CollisionLib::OBox*, const Vector*, float, CollisionLib::CollisionInfo*)
float OBoxHitsOBox(Box4A9F80* a, Vector* velA, Box4A9F80* b, Vector* velB, float t, Hit4A9F80* hit)
{
    u8 kind = 0;
    u8 side = 0;
    u8 side2 = 0;
    u8 axisIdx = 0;
    u8 axisJ = 0;
    CollisionLib::DividingAxisInfo slab;
    slab.tmax = t;
    slab.tmin = 0.0f;
    Vector rel;
    rel.Sub(*velB, *velA);
    int i;
    for (i = 0; i < 3; i++) {
        u8 minIdx = 0;
        u8 maxIdx = 0;
        slab.p0 = slab.p1 = DotProduct(*a->Axis(i), b->m_corners[0]);
        int k;
        for (k = 1; k < 8; k++) {
            float d = DotProduct(*a->Axis(i), b->m_corners[k]);
            if (d < slab.p0) {
                slab.p0 = d;
                minIdx = (u8)k;
            } else if (d > slab.p1) {
                slab.p1 = d;
                maxIdx = (u8)k;
            }
        }
        slab.d = (DotProduct(*a->Axis(i), rel));
        float c = DotProduct(*a->Axis(i), a->m_center);
        slab.q1 = c + a->m_ext[i];
        slab.q0 = c - a->m_ext[i];
        switch (Collision_ProcessDividingAxis(&slab)) {
        case 0:
            return t;
        case 2:
            side = minIdx;
            axisIdx = (u8)(i + 3);
            kind = 1;
            break;
        case 3:
            side = maxIdx;
            axisIdx = (u8)i;
            kind = 1;
            break;
        }
    }
    for (i = 0; i < 3; i++) {
        u8 minIdx = 0;
        u8 maxIdx = 0;
        slab.q0 = slab.q1 = DotProduct(*b->Axis(i), a->m_corners[0]);
        int k;
        for (k = 1; k < 8; k++) {
            float d = DotProduct(*b->Axis(i), a->m_corners[k]);
            if (d < slab.q0) {
                slab.q0 = d;
                minIdx = (u8)k;
            } else if (d > slab.q1) {
                slab.q1 = d;
                maxIdx = (u8)k;
            }
        }
        slab.d = (DotProduct(*b->Axis(i), rel));
        float c = DotProduct(*b->Axis(i), b->m_center);
        slab.p1 = c + b->m_ext[i];
        slab.p0 = c - b->m_ext[i];
        switch (Collision_ProcessDividingAxis(&slab)) {
        case 0:
            return t;
        case 2:
            side = maxIdx;
            axisIdx = (u8)(i + 3);
            kind = 2;
            break;
        case 3:
            side = minIdx;
            axisIdx = (u8)i;
            kind = 2;
            break;
        }
    }
    Vector axis;
    int ia;
    for (ia = 0; ia < 3; ia++) {
        int jb;
        for (jb = 0; jb < 3; jb++) {
            u8 minA = 0;
            u8 maxA = 0;
            u8 minB = 0;
            u8 maxB = 0;
            axis.Cross(*a->m_axes[ia], *b->m_axes[jb]);
            if (DotProduct(axis, axis) < 1e-10f)
                continue;
            slab.q1 = slab.q0 = DotProduct(a->m_corners[0], axis);
            slab.p1 = slab.p0 = DotProduct(b->m_corners[0], axis);
            int k;
            for (k = 1; k < 8; k++) {
                float d = DotProduct(a->m_corners[k], axis);
                if (d < slab.q0) {
                    slab.q0 = d;
                    minA = (u8)k;
                } else if (d > slab.q1) {
                    slab.q1 = d;
                    maxA = (u8)k;
                }
                d = DotProduct(b->m_corners[k], axis);
                if (d < slab.p0) {
                    slab.p0 = d;
                    minB = (u8)k;
                } else if (d > slab.p1) {
                    slab.p1 = d;
                    maxB = (u8)k;
                }
            }
            slab.d = (DotProduct(axis, rel));
            switch (Collision_ProcessDividingAxis(&slab)) {
            case 0:
                return t;
            case 2:
                axisIdx = (u8)ia;
                axisJ = (u8)jb;
                side = maxA;
                side2 = minB;
                kind = 3;
                break;
            case 3:
                axisIdx = (u8)(ia + 3);
                axisJ = (u8)jb;
                side = minA;
                side2 = maxB;
                kind = 3;
                break;
            }
        }
    }
    if (hit && slab.tmin < t) {
        Vector n;
        switch (kind) {
        default: {
            u8 ok = Overlap4A9B40(a, b, &hit->m_pos, &n);
            Plane* hn = &hit->m_normal;
            (*hn)(n, n.w);
            if (!ok) {
                Vector d;
                d.x = a->m_center.x - b->m_center.x;
                d.y = a->m_center.y - b->m_center.y;
                float az = a->m_center.z;
                d.z = az - b->m_center.z;
                d.Normalize();
                (*hn)(d, 1.0f);
                hit->m_pos.x = (a->m_center.x + b->m_center.x) * 0.5f;
                hit->m_pos.y = (a->m_center.y + b->m_center.y) * 0.5f;
                hit->m_pos.z = (a->m_center.z + b->m_center.z) * 0.5f;
                CollisionPairCache_Set(a, b, &hit->m_pos, hn);
            }
            return slab.tmin;
        }
        case 3: {
            Vector pb;
            axis = a->m_corners[side];
            pb = b->m_corners[side2];
            axis.x = slab.tmin * velA->x + axis.x;
            axis.y = slab.tmin * velA->y + axis.y;
            axis.z = slab.tmin * velA->z + axis.z;
            pb.x = slab.tmin * velB->x + pb.x;
            pb.y = slab.tmin * velB->y + pb.y;
            pb.z = slab.tmin * velB->z + pb.z;
            n.Cross(*b->m_axes[axisJ], *(a->m_axes[axisIdx % 3]));
            n.Normalize();
            float l = n.MagnitudeSquared();
            if (!FloatsEqual(l, 1.0f, 0.001f))
                n *= 1.0f / sqrtf(l);
            if (axisIdx >= 3) {
                axisIdx -= 3;
                n.x *= -1.0f;
                n.y *= -1.0f;
                n.z *= -1.0f;
            }
            Vector* e = a->m_axes[axisIdx];
            Vector pa;
            pa.x = e->x * 10.0f + axis.x;
            pa.y = e->y * 10.0f + axis.y;
            pa.z = e->z * 10.0f + axis.z;
            Plane plane;
            plane.FastCreate(*(b->m_axes[(axisJ + 1) % 3]), pb);
            float da = axis.Distance(plane);
            float diff = da - pa.Distance(plane);
            if (fabsf(diff) > 0.0f) {
                float s = da / diff;
                hit->m_pos.x = (pa.x - axis.x) * s + axis.x;
                hit->m_pos.y = (pa.y - axis.y) * s + axis.y;
                hit->m_pos.z = (pa.z - axis.z) * s + axis.z;
            } else {
                hit->m_pos = axis;
            }
            hit->m_normal(n, 1.0f);
            n = hit->m_normal;
            CollisionPairCache_Set(a, b, &hit->m_pos, &n);
            return slab.tmin;
        }
        case 2:
            hit->m_pos = a->m_corners[side];
            hit->m_pos.x += slab.tmin * velA->x;
            hit->m_pos.y += slab.tmin * velA->y;
            hit->m_pos.z += slab.tmin * velA->z;
            n = *b->m_axes[axisIdx % 3];
            if (axisIdx >= 3) {
                n.x *= -1.0f;
                n.y *= -1.0f;
                n.z *= -1.0f;
            }
            hit->m_normal(n, 1.0f);
            CollisionPairCache_Set(a, b, &hit->m_pos, &hit->m_normal);
            break;
        case 1:
            hit->m_pos = b->m_corners[side];
            hit->m_pos.x += slab.tmin * velB->x;
            hit->m_pos.y += slab.tmin * velB->y;
            hit->m_pos.z += slab.tmin * velB->z;
            n = *a->m_axes[axisIdx % 3];
            if (axisIdx >= 3) {
                n.x *= -1.0f;
                n.y *= -1.0f;
                n.z *= -1.0f;
            }
            hit->m_normal(n, 1.0f);
            CollisionPairCache_Set(a, b, &hit->m_pos, &hit->m_normal);
            break;
        }
    }
    return slab.tmin;
}
