#ifndef PMR_COLOR_H
#define PMR_COLOR_H

#include "pmr/types.h"
class Vector;

struct Color
{
    u8 r, g, b, a;

    Color() {}
    Color(const u8 r_, const u8 g_, const u8 b_, const u8 a_) : r(r_), g(g_), b(b_), a(a_) {}
    Color(const u32 rgba) { *(u32*)this = rgba; }

    Color operator=(const Vector& c);
    Vector& ToVector(Vector& out) const;
    static Color red, orange, yellow, green, cyan, blue, magenta, ltBrown, brown, rust, white, black;
};

#endif
