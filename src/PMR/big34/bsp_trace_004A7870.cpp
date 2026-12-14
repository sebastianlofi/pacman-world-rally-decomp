#include "pmr/types.h"
#include "pmr/Plane.h"
#include "pmr/ViewSize.h"

struct BspNode
{
    Plane m_plane;
    u32 m_id;
    u16 m_front;
    u16 m_back;
    u8 pad18[8];
};

struct RayVsBSPInfo
{
    void* m_nodes;
    void* m_node;
    __w64 int m_clip;
    int m_c;
    PMR_VIEW_ALIGN16 float m_min[4];
    float m_max[4];
    float m_hitPlane[4];
    float m_hitPoint[4];
    u32 m_hitId;
    float m_frac;
    int m_58;
    float m_radius;
    u8 pad60[0x10];
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(RayVsBSPInfo, m_min) == 0x20 && __builtin_offsetof(RayVsBSPInfo, m_hitPoint) == 0x50
              && alignof(RayVsBSPInfo) == 16), "RayVsBSPInfo: the Vector members 16-byte aligned natively");
#endif
// GLOBAL: PMR 0x0081D050
RayVsBSPInfo g_RayVsBSPInfo;

// FUNCTION: PMR 0x004A7870 // PSP: RayHitsBSP2(const Vector&, const Vector&)
bool RayHitsBSP2(Vector* a, Vector* b)
{
    Vector p;
    Vector d;
    for (;;) {
        BspNode* node = ((BspNode*&)g_RayVsBSPInfo.m_node);
        float d1, d2;
        if (g_RayVsBSPInfo.m_radius > 0.0f) {
            p.Sub(*b, *a);
            p.Normalize();
            d1 = a->Distance(node->m_plane);
            d2 = b->Distance(node->m_plane);
            if (DotProduct(node->m_plane, p) < 0.9f) {
                d1 -= g_RayVsBSPInfo.m_radius;
                d2 -= g_RayVsBSPInfo.m_radius;
            }
            if (d1 > -0.0001f && d1 < 0.0001f)
                d1 = 0.0f;
            if (d2 > -0.0001f && d2 < 0.0001f)
                d2 = 0.0f;
        } else {
            d1 = a->Distance(node->m_plane);
            d2 = b->Distance(node->m_plane);
        }
        if (d1 == 0.0f && d2 == 0.0f) {
            if (node->m_back != 0xFFFF) {
                ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_back];
                if (RayHitsBSP2(a, b))
                    return true;
            }
            goto front;
        }
        if (d1 > 0.0f && d2 < 0.0f)
            goto crossFront;
        if (d1 < 0.0f && d2 > 0.0f)
            goto crossBack;
        if (d1 > 0.0f || d2 > 0.0f)
            goto front;
        if (node->m_back == 0xFFFF) {
            if (g_RayVsBSPInfo.m_clip && !(a->x > ((Vector&)g_RayVsBSPInfo.m_min).x && a->x < ((Vector&)g_RayVsBSPInfo.m_max).x && a->y > ((Vector&)g_RayVsBSPInfo.m_min).y && a->y < ((Vector&)g_RayVsBSPInfo.m_max).y
                               && a->z > ((Vector&)g_RayVsBSPInfo.m_min).z && a->z < ((Vector&)g_RayVsBSPInfo.m_max).z))
                return false;
            ((Vector&)g_RayVsBSPInfo.m_hitPoint) = *a;
            g_RayVsBSPInfo.m_frac = 0.0f;
            ((Vector&)g_RayVsBSPInfo.m_hitPlane) = node->m_plane;
            g_RayVsBSPInfo.m_hitId = node->m_id;
            return true;
        }
        ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_back];
        continue;
    front:
        if (node->m_front == 0xFFFF)
            return false;
        ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_front];
        continue;
    crossFront:
        d1 = d1 / (d1 - d2);
        p = *a;
        d.Sub(*b, *a);
        p.ScaleAdd(d, d1);
        if (node->m_front != 0xFFFF) {
            ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_front];
            if (RayHitsBSP2(a, &p))
                goto scale;
        }
        if (node->m_back != 0xFFFF) {
            ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_back];
            if (!RayHitsBSP2(&p, b))
                return false;
            g_RayVsBSPInfo.m_frac = (1.0f - d1) * g_RayVsBSPInfo.m_frac + d1;
            if (d1 != g_RayVsBSPInfo.m_frac)
                return true;
            ((Vector&)g_RayVsBSPInfo.m_hitPoint) = p;
            ((Vector&)g_RayVsBSPInfo.m_hitPlane) = node->m_plane;
            g_RayVsBSPInfo.m_hitId = node->m_id;
            return true;
        }
        if (g_RayVsBSPInfo.m_clip) {
            if (!(p.x > ((Vector&)g_RayVsBSPInfo.m_min).x))
                return false;
            if (!(p.x < ((Vector&)g_RayVsBSPInfo.m_max).x))
                return false;
            if (!(p.y > ((Vector&)g_RayVsBSPInfo.m_min).y))
                return false;
            if (!(p.y < ((Vector&)g_RayVsBSPInfo.m_max).y))
                return false;
            if (!(p.z > ((Vector&)g_RayVsBSPInfo.m_min).z))
                return false;
            if (!(p.z < ((Vector&)g_RayVsBSPInfo.m_max).z))
                return false;
        }
        ((Vector&)g_RayVsBSPInfo.m_hitPoint) = p;
        g_RayVsBSPInfo.m_frac = d1;
        ((Vector&)g_RayVsBSPInfo.m_hitPlane) = node->m_plane;
        g_RayVsBSPInfo.m_hitId = node->m_id;
        return true;
    crossBack:
        d1 = d1 / (d1 - d2);
        p = *a;
        d.Sub(*b, *a);
        p.ScaleAdd(d, d1);
        if (node->m_back != 0xFFFF) {
            ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_back];
            if (RayHitsBSP2(a, &p)) {
            scale:
                g_RayVsBSPInfo.m_frac = g_RayVsBSPInfo.m_frac * d1;
                return true;
            }
        } else if (!g_RayVsBSPInfo.m_clip || (a->x > ((Vector&)g_RayVsBSPInfo.m_min).x && a->x < ((Vector&)g_RayVsBSPInfo.m_max).x && a->y > ((Vector&)g_RayVsBSPInfo.m_min).y && a->y < ((Vector&)g_RayVsBSPInfo.m_max).y
                                  && a->z > ((Vector&)g_RayVsBSPInfo.m_min).z && a->z < ((Vector&)g_RayVsBSPInfo.m_max).z)) {
            goto inside;
        }
        if (node->m_front == 0xFFFF)
            return false;
        ((BspNode*&)g_RayVsBSPInfo.m_node) = &((BspNode*&)g_RayVsBSPInfo.m_nodes)[node->m_front];
        if (!RayHitsBSP2(&p, b))
            return false;
        g_RayVsBSPInfo.m_frac = (1.0f - d1) * g_RayVsBSPInfo.m_frac + d1;
        if (d1 == g_RayVsBSPInfo.m_frac) {
            ((Vector&)g_RayVsBSPInfo.m_hitPoint) = p;
            ((Vector&)g_RayVsBSPInfo.m_hitPlane) = node->m_plane;
            g_RayVsBSPInfo.m_hitId = node->m_id;
            return true;
        }
        return true;
    inside:
        ((Vector&)g_RayVsBSPInfo.m_hitPoint) = *a;
        g_RayVsBSPInfo.m_frac = 0.0f;
        ((Vector&)g_RayVsBSPInfo.m_hitPlane) = node->m_plane;
        g_RayVsBSPInfo.m_hitId = node->m_id;
        return true;
    }
}
