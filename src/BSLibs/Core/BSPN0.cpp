#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Plane.h"

struct BSPN0
{
    Plane m_plane;
    u8 m_flags;
    u8 pad11;
    u16 m_back;
    u8 pad14[0xC];
    BSPN0* Front() { return this + 1; }
    BSPN0* Back() { return this + m_back; }
};

// FUNCTION: PMR 0x0047DB10 // PSP: BSPN0_CollideWithVector
bool BSPN0_CollideWithVector(BSPN0* node, Vector& point, float radius)
{
    for (;;)
    {
        if (point.Distance(node->m_plane) - radius > 0.0f)
        {
            if (!(node->m_flags & 1))
                return false;
            node++;
        }
        else
        {
            if (!(node->m_flags & 2))
                return true;
            node += node->m_back;
        }
    }
}

// Bounding sphere (centre, radius in w).
class __declspec(align(16)) CSphere47C050 : public Vector
{
public:
    CSphere47C050& operator=(const CSphere47C050& o) { Vector::operator=(o); return *this; }
};

// FUNCTION: PMR 0x0047DB60
extern "C" BSPN0* Shape_HitsSegment(BSPN0* n, BSPN0* last, CSphere47C050* a, CSphere47C050* b)
{
    CSphere47C050 mid;
    float da = a->Distance(n->m_plane);
    float db = b->Distance(n->m_plane);
    if (!(da >= 0.0f && db >= 0.0f))
    {
        if (da < 0.0f && db < 0.0f)
        {
            if (n->m_flags & 2)
                return Shape_HitsSegment(n->Back(), last, a, b);
            if (last)
                *b = *a;
            return n;
        }
        if (da < 0.0f && db >= 0.0f)
        {
            float t = da / (da - db);
            mid.x = (b->x - a->x) * t + a->x;
            mid.y = (b->y - a->y) * t + a->y;
            mid.z = (b->z - a->z) * t + a->z;
            if (n->m_flags & 2)
            {
                BSPN0* r = Shape_HitsSegment(n->Back(), last, a, &mid);
                if (r)
                {
                    *b = mid;
                    return r;
                }
                if (n->m_flags & 1)
                    return Shape_HitsSegment(n->Front(), last, &mid, b);
                return 0;
            }
            if (last)
                *b = *a;
            return last;
        }
        if (da >= 0.0f && db < 0.0f)
        {
            float t = da / (da - db);
            mid.x = (b->x - a->x) * t + a->x;
            mid.y = (b->y - a->y) * t + a->y;
            mid.z = (b->z - a->z) * t + a->z;
            if (n->m_flags & 1)
            {
                BSPN0* r = Shape_HitsSegment(n->Front(), last, a, &mid);
                if (r)
                {
                    *b = mid;
                    return r;
                }
            }
            if (n->m_flags & 2)
                return Shape_HitsSegment(n->Back(), n, &mid, b);
            *b = mid;
            return n;
        }
    }
    else if (n->m_flags & 1)
    {
        return Shape_HitsSegment(n->Front(), last, a, b);
    }
    return 0;
}
