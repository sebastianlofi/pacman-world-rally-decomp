#ifndef PMR_PLANE_H
#define PMR_PLANE_H

#include "pmr/Vector.h"

class __declspec(align(16)) Plane_Base : public Vector
{
public:
    Plane_Base& operator()(const Vector& n, const float d);
    Plane_Base& operator()(const Vector& n, const Vector& p);
    Plane_Base& FastCreate(const Vector& n, const Vector& p);
    void Normalize();
    float Angle(const Vector& a, const Vector& b) const;
    void Reverse();

    static ProfileContainer m_stats;
    struct _Prof;
};

class __declspec(align(16)) Plane : public Plane_Base
{
};

void DistancePlane4(const Plane* planes, const Vector& point, float* out);

#endif
