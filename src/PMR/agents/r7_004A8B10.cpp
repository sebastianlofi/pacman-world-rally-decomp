#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Plane.h"
#include <math.h>

class Plane;

extern const float g_4F84B8;    // 0.0f
extern const float g_4F853C;    // -1.0f

struct VecP { Vector* p; };
struct Poly8B10
{
    VecP Verts() const { VecP r; r.p = m_verts; return r; }
    VecP PlaneP() { VecP r; r.p = &m_plane; return r; }
    VecP VertP(int i) { VecP r; r.p = &m_verts[i]; return r; }
    Plane m_plane;
    Vector* m_verts;
    u32 m_count;
};
struct Box8B10
{
    Vector m_center;
    Vector m_corners[8];
    float m_ext[4];
    Vector* m_axes[3];
    Vector* Axis(int i) { return m_axes[i]; }
    VecP AxisP(int i) { VecP r; r.p = m_axes[i]; return r; }
    VecP CornerP(int i) { VecP r; r.p = &m_corners[i]; return r; }
    VecP CenterP() { VecP r; r.p = &m_center; return r; }
};
struct Hit8B10
{
    u8 pad0[PMR_VIEW_SIZE(0x30, 0x50)];
    Vector m_pos;
    Plane m_normal;
};

// FUNCTION: PMR 0x004A8B10 // STANDIN: accessor subset found by hill climb, plus comma
bool BoxPoly8B10(Box8B10* box, Poly8B10* poly, Hit8B10* hit)
{
    u8 kind = 0;
    float nd = -poly->m_plane.w;
    u32 idx = 0;
    u8 axisIdx = 0;
    u8 edgeV = 0;
    bool flip = false;
    float best = -99999.9f;
    float p0, p1, q0, q1;
    int i;
    for (i = 0; i < 3; i++) {
        u8 kMin = 0;
        u8 kMax = 0;
        p0 = p1 = DotProduct(*box->Axis(i), poly->Verts().p[0]);
        u32 k;
        for (k = 1; k < poly->m_count; k++) {
            float d = DotProduct(*box->AxisP(i).p, *poly->VertP(k).p);
            if (d < p0) {
                p0 = d;
                kMin = (u8)k;
            } else if (d > p1) {
                p1 = d;
                kMax = (u8)k;
            }
        }
        float c = DotProduct(*box->Axis(i), *box->CenterP().p);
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
                kind = 1;
                idx = kMin;
                axisIdx = (u8)i;
                flip = false;
            }
        }
        if (q0 < p1) {
            float d = q0 - p1;
            if (d > best) {
                best = d;
                kind = 1;
                idx = kMax;
                axisIdx = (u8)i;
                flip = true;
            }
        }
    }
    {
        u8 kMin = 0;
        q0 = q1 = DotProduct(*poly->PlaneP().p, *box->CornerP(0).p);
        u32 k;
        for (k = 1; k < 8; k++) {
            float d = DotProduct(*poly->PlaneP().p, box->m_corners[k]);
            if (d < q0) {
                q0 = d;
                kMin = (u8)k;
            } else if (d > q1) {
                q1 = d;
            }
        }
        if (nd < q0)
            return false;
        if (q1 < nd)
            return false;
        if (nd < q1) {
            float d = nd - q1;
            if (d > best) {
                best = d;
                kind = 2;
                idx = kMin;
            }
        }
        if (q0 < nd) {
            float d = q0 - nd;
            if (d > best) {
                best = d;
                kind = 2;
                idx = kMin;
            }
        }
    }
    int prev;
    int e;
    for (e = 0, prev = poly->m_count - 1; e < (int)poly->m_count; prev = e, e++) {
        Vector edge;
        edge.Sub(poly->m_verts[e], poly->Verts().p[prev]);
        int j;
        for (j = 0; j < 3; j++) {
            u8 kMax = 0;
            u8 kMin = 0;
            Vector axis;
            axis.Cross(*box->m_axes[j], edge);
            float l = axis.MagnitudeSquared();
            if (!(l < 0.0001f)) {
                float inv = 1.0f / sqrtf(l);
                axis.x *= inv;
                axis.y *= inv;
                axis.z *= inv;
                q0 = q1 = DotProduct(axis, box->m_corners[0]);
                int m;
                for (m = 1; m < 8; m++) {
                    float d = DotProduct(axis, *box->CornerP(m).p);
                    if (d < q0) {
                        q0 = d;
                        kMin = (u8)m;
                    } else if (d > q1) {
                        q1 = d;
                        kMax = (u8)m;
                    }
                }
                float d0 = ((void)0, DotProduct(axis, poly->Verts().p[e]));
                float d1 = DotProduct(axis, *(poly->VertP((int)poly->m_verts[e].w).p));
                if (d0 > d1) {
                    p0 = d1;
                    p1 = d0;
                } else {
                    p0 = d0;
                    p1 = d1;
                }
                if (p1 < q0)
                    return false;
                if (q1 < p0)
                    return false;
                if (p0 < q1) {
                    float d = p0 - q1;
                    if (d > best) {
                        best = d;
                        kind = 3;
                        axisIdx = (u8)j;
                        edgeV = (u8)e;
                        idx = kMax;
                    }
                }
                if (q0 < p1) {
                    float d = q0 - p1;
                    if (d > best) {
                        best = d;
                        kind = 3;
                        axisIdx = (u8)j;
                        edgeV = (u8)e;
                        idx = kMin;
                    }
                }
            }
        }
    }
    if (hit && best < g_4F84B8) {
        switch (kind) {
        case 3: {
            Vector c;
            c = box->m_corners[idx];
            Vector ed;
            ed.Sub(poly->m_verts[edgeV], poly->m_verts[(poly->m_count - 1 + edgeV) % poly->m_count]);
            Vector n1;
            n1.Cross(ed, *box->Axis(axisIdx));
            Vector m;
            m.Cross(ed, n1);
            Plane plane;
            plane(m, poly->m_verts[edgeV]);
            float a = c.Distance(plane);
            float t = (g_4F853C / DotProduct(plane, *box->AxisP(axisIdx).p)) * a;
            Vector* ax = box->m_axes[axisIdx];
            c.x = t * ax->x + c.x;
            c.y = t * ax->y + c.y;
            c.z = t * ax->z + c.z;
            hit->m_pos = c;
            Vector nrm;
            nrm = n1;
            nrm.Normalize();
            Vector off;
            off.Sub(*box->CenterP().p, hit->m_pos);
            if (DotProduct(off, nrm) < g_4F84B8) {
                nrm.x *= g_4F853C;
                nrm.y *= g_4F853C;
                nrm.z *= g_4F853C;
            }
            hit->m_normal(nrm, 1.0f);
            return true;
        }
        case 2:
            hit->m_pos = box->m_corners[idx];
            hit->m_normal = poly->m_plane;
            return true;
        case 1:
            hit->m_pos = poly->m_verts[idx];
            hit->m_normal(*box->Axis(axisIdx), 1.0f);
            if (flip) {
                hit->m_normal.x *= -1.0f;
                hit->m_normal.y *= -1.0f;
                hit->m_normal.z *= -1.0f;
            }
            break;
        }
    }
    return true;
}
