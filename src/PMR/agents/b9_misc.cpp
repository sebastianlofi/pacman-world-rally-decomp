#include "pmr/types.h"

extern u32 g_iDeltaTimeMS;

// FUNCTION: PMR 0x004B3960 // PSP: BlendValue(unsigned int, unsigned int, float)
u32 BlendValue(u32 cur, u32 target, float rate)
{
    u32 step = (int)(g_iDeltaTimeMS * rate);
    if (target > cur) {
        if (target - cur > step)
            return cur + step;
    } else {
        if (cur - target > step)
            return cur - step;
    }
    return target;
}

// FUNCTION: PMR 0x004B39D0
float Min(float a, float b) { return a < b ? a : b; }

// FUNCTION: PMR 0x004B39F0
float Max(float a, float b) { return a > b ? a : b; }
