#include "pmr/types.h"
#line 3 "C:\\Projects_PMR\\BSLibs\\IO\\InputDevice.cpp"
namespace IO { class InputDevice { public: static void GenerateAxisTable(u16* out, u16 count, u16 lo, u16 hi, float shape); }; }
void* operator new[](size_t size, const char* file, int line);
void operator delete[](void* p, const char* file, int line);
int FloatToInt(float f);

// FUNCTION: PMR 0x004763C0 // PSP: static IO::InputDevice::GenerateAxisTable(unsigned short*, unsigned short, unsigned short, unsigned short, float)
void IO::InputDevice::GenerateAxisTable(u16* out, u16 count, u16 lo, u16 hi, float shape)
{
    float signedShape = shape;
    if (shape < 0.0f)
        shape = -shape;
    for (u16 i = 0; i < count; i++)
    {
        float t = (float)i / (float)(count - 1);
        float cubic = t * t * t * shape;
        float lin = (1.0f - shape) * t;
        out[i] = FloatToInt((cubic + lin) * (float)(hi - lo) + (float)lo);
    }
    if (signedShape < 0.0f)
    {
        u16* tmp = new (__FILE__, 0x33) u16[count];
        for (u16 i = 0; i < count; i++)
            tmp[i] = 0xFFFF - out[count - 1 - i];
        for (u16 j = 0; j < count; j++)
            out[j] = tmp[j];
        delete[] tmp;
    }
}
