#ifndef PMR_SPHERE_H
#define PMR_SPHERE_H

#include "pmr/Vector.h"

class __declspec(align(16)) Sphere : public Vector
{
public:
    Sphere& operator=(const Sphere& o) { Vector::operator=(o); return *this; }
    void operator+=(const Sphere& o);
    Sphere& SetSwept(const Sphere& s, const Vector& dir, const float len);
};

#endif
