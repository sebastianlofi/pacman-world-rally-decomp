#include "pmr/types.h"
#include <math.h>

// GLOBAL: PMR 0x004FF3C8
extern const float g_pow10[10] = { 1.0f, 10.0f, 100.0f, 1000.0f, 10000.0f, 100000.0f, 1000000.0f,
                                  10000000.0f, 100000000.0f, 1000000000.0f };

// FUNCTION: PMR 0x00479420 // PSP: SinCosRad(const float, float*, float*)
void SinCosRad(float angle, float* s, float* c)
{
    *s = (float)sin(angle);
    *c = (float)cos(angle);
}

// FUNCTION: PMR 0x00479440 // PSP: FloatsEqual(const float, const float, const float)
int FloatsEqual(float a, float b, float eps)
{
    if (fabs(a - b) < eps)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x00479460 // PSP: FloatToInt(float)
int FloatToInt(float f)
{
    union
    {
        float f;
        int i;
    } u;
    u.f = f;
    int bits = u.i;
    if ((s8)((bits >> 23) - 127) < 31)
    {
        if (bits < 0)
            f -= 0.5f;
        else
            f += 0.5f;
        return (int)f;
    }
    return 0x7FFFFFFF - (bits >> 31);
}

// FUNCTION: PMR 0x004794C0 // PSP: FloatToInt(const float, int*, const unsigned int)
int FloatToInt(float f, int* frac, int digits)
{
    union { float f; int i; } whole;
    whole.f = f;
    int bits = whole.i;
    char e = (char)(bits >> 23) - 127;
    if (e < 23)
    {
        if (e < 0)
            whole.i = 0;
        else
            whole.i &= -1 << (23 - e);
        float scale = g_pow10[digits];
        int unit = (int)scale;
        int fr = (int)(fabsf(f - whole.f) * scale + 0.5f);
        if (fr < unit)
        {
            *frac = fr;
            return (int)whole.f;
        }
        *frac = fr - unit;
        whole.i = (int)whole.f;
        return ((whole.i >> 31) | 1) + whole.i;
    }
    *frac = 0;
    if (e < 31)
        return (int)f;
    return 0x7FFFFFFF - (bits >> 31);
}
