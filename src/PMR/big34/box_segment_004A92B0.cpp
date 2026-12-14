#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"

class Plane;

extern const float g_4F84B8;    // 0.0f
extern const float g_4F853C;    // -1.0f

struct Box4A92B0
{
    Vector m_center;
    Vector m_corners[8];
    float m_ext[4];
    Vector* m_axes[3];
    Vector* Axis(int i) { return m_axes[i]; }
};
struct Hit4A92B0
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Plane m_normal;
};

// FUNCTION: PMR 0x004A92B0
bool BoxSegment4A92B0(Box4A92B0* box, Vector* seg, Hit4A92B0* hit)
{
    u8 kind = 0;
    u8 axisA = 0;
    u8 axisB = 0;
    float best = -99999.9f;
    float p0, p1, q0, q1;
    int i;
    for (i = 0; i < 3; i++) {
        float d0 = (DotProduct(*box->Axis(i), seg[0]));
        float d1 = DotProduct(*box->Axis(i), seg[1]);
        u8 flip;
        if (d0 > d1) {
            p0 = d1;
            flip = 1;
            p1 = d0;
        } else {
            p1 = d1;
            flip = 0;
            p0 = d0;
        }
        float c = DotProduct(*box->Axis(i), box->m_center);
        q1 = c + box->m_ext[i];
        q0 = c - box->m_ext[i];
        if (p1 < q0)
            return false;
        if (q1 < p0)
            return false;
        if (p0 < q1) {
            float d = p0 - q1;
            if (d > best) {
                best = d;
                if (hit) {
                    hit->m_pos = seg[flip];
                    hit->m_normal(*box->m_axes[i], 1.0f);
                    hit->m_normal.Reverse();
                }
            }
        }
        if (q0 < p1) {
            float d = q0 - p1;
            if (d > best) {
                best = d;
                if (hit) {
                    hit->m_pos = seg[flip];
                    hit->m_normal(*box->m_axes[i], 1.0f);
                }
            }
        }
    }
    Vector axis;
    Vector dir;
    dir.Sub(seg[0], seg[1]);
    u32 j;
    for (j = 0; j < 3; j++) {
        u8 kMax = 0;
        u8 kMin = 0;
        axis.Cross(*box->m_axes[j], dir);
        axis.Normalize();
        q1 = DotProduct(axis, box->m_corners[0]);
        q0 = q1;
        u32 k;
        for (k = 1; k < 8; k++) {
            float d = DotProduct(axis, box->m_corners[k]);
            if (d < q0) {
                q0 = d;
                kMin = (u8)k;
            } else if (d > q1) {
                q1 = d;
                kMax = (u8)k;
            }
        }
        float p = DotProduct(axis, seg[0]);
        if (p < q0)
            return false;
        if (q1 < p)
            return false;
        if (p < q1) {
            float d = p - q1;
            if (d > best) {
                best = d;
                kind = 3;
                axisA = (u8)j;
                axisB = kMax;
            }
        }
        if (q0 < p) {
            float d = q0 - p;
            if (d > best) {
                best = d;
                kind = 3;
                axisA = (u8)j;
                axisB = kMin;
            }
        }
    }
    if (hit && best < g_4F84B8 && kind == 3) {
        axis = box->m_corners[axisB];
        Vector edge;
        edge.Sub(seg[1], seg[0]);
        dir.Cross(edge, *box->Axis(axisA));
        Vector m;
        m.Cross(edge, dir);
        Plane plane;
        plane(m, seg[0]);
        float a = axis.Distance(plane);
        float t = (g_4F853C / DotProduct(plane, *box->Axis(axisA))) * a;
        Vector* ax = box->m_axes[axisA];
        axis.x = t * ax->x + axis.x;
        axis.y = t * ax->y + axis.y;
        axis.z = t * ax->z + axis.z;
        hit->m_pos = axis;
        Vector nrm;
        nrm = dir;
        nrm.Normalize();
        Vector off;
        off.Sub(box->m_center, hit->m_pos);
        if ((DotProduct(off, nrm)) < g_4F84B8) {
            nrm.x *= g_4F853C;
            nrm.y *= g_4F853C;
            nrm.z *= g_4F853C;
        }
        hit->m_normal(nrm, 1.0f);
    }
    return true;
}
