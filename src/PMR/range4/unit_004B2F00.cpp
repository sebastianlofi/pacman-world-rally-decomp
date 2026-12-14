#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/TimeHandler.h"
#include <math.h>
#include <string.h>

// FUNCTION: PMR 0x004B3A10 // PSP: BlendValue(float, float, float, float, float, float)
float BlendValue(float x, float scale, float deadZone, float rampStart, float rampEnd, float minOut)
{
    if (scale == 0.0f)
        return 0.0f;
    float ax = fabsf(x);
    float r;
    if (ax < deadZone)
        r = ((-1.0f / deadZone) * x) * scale;
    else if (rampStart != 0.0f && ax > rampStart) {
        r = (ax - rampStart) / (rampEnd - rampStart);
        if (!(r < 1.0f))
            r = 1.0f;
        float lo = scale * 0.5f;
        r = (1.0f - r) * scale;
        if (!(r > lo))
            r = lo;
        if (x > 0.0f)
            r *= -1.0f;
    } else
        r = x > 0.0f ? -scale : scale;
    r *= g_fDeltaTimeSec ;
    if (fabsf(r) < minOut)
        r = x > 0.0f ? -minOut : minOut;
    if (fabsf(r) > ax)
        r = -x;
    return r;
}
