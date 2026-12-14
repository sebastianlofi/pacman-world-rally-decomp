#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"

static int ToByte(float f)
{
    int v = (int)(f * 255.0f);
    if (v >= 255)
        return 255;
    return v > 0 ? v : 0;
}

// FUNCTION: PMR 0x0047DE40 // PSP: Color::operator=(const Vector&)
Color Color::operator=(const Vector& c)
{
    r = ToByte(c.x);
    g = ToByte(c.y);
    b = ToByte(c.z);
    a = ToByte(c.w);
    return *this;
}

// GLOBAL: PMR 0x0050B440
Color Color::red(0xFF, 0x00, 0x00, 0xFF);
// GLOBAL: PMR 0x0050B444
Color Color::orange(0xFF, 0x80, 0x00, 0xFF);
// GLOBAL: PMR 0x0050B448
Color Color::yellow(0xFF, 0xFF, 0x00, 0xFF);
// GLOBAL: PMR 0x0050B44C
Color Color::green(0x00, 0xFF, 0x00, 0xFF);
// GLOBAL: PMR 0x0050B450
Color Color::cyan(0x00, 0xFF, 0xFF, 0xFF);
// GLOBAL: PMR 0x0050B454
Color Color::blue(0x00, 0x00, 0xFF, 0xFF);
// GLOBAL: PMR 0x0050B458
Color Color::magenta(0xFF, 0x00, 0xFF, 0xFF);
// GLOBAL: PMR 0x0050B45C
Color Color::ltBrown(0xCB, 0xA6, 0x74, 0xFF);
// GLOBAL: PMR 0x0050B460
Color Color::brown(0x74, 0x55, 0x2C, 0xFF);
// GLOBAL: PMR 0x0050B464
Color Color::rust(0xBB, 0x58, 0x37, 0xFF);
// GLOBAL: PMR 0x0050B468
Color Color::white(0xFF, 0xFF, 0xFF, 0xFF);
// GLOBAL: PMR 0x0050B46C
Color Color::black(0x00, 0x00, 0x00, 0xFF);
