#include "input/Rumble.h"

#include <cstdlib>

namespace pmr { namespace enh {

static uint16_t Scale(int magnitude, float gain)
{
    int m = std::abs(magnitude);
    if (m > 10000)
        m = 10000;
    if (gain < 0.0f)
        gain = 0.0f;
    if (gain > 1.0f)
        gain = 1.0f;
    return (uint16_t)((float)m / 10000.0f * 65535.0f * gain + 0.5f);
}

RumbleCommand RumbleFromConstant(int magnitude, uint32_t durationMs, float gain)
{
    RumbleCommand r;
    r.low = Scale(magnitude, gain);
    r.high = (uint16_t)(r.low / 2);
    r.durationMs = durationMs;
    return r;
}

RumbleCommand RumbleFromPeriodic(int magnitude, uint32_t periodUs, uint32_t durationMs, float gain)
{
    RumbleCommand r;
    uint16_t s = Scale(magnitude, gain);
    // Below 50 ms per cycle (20 Hz and up): buzz on the light motor; slower: the heavy motor.
    if (periodUs < 50000) {
        r.high = s;
        r.low = (uint16_t)(s / 4);
    } else {
        r.low = s;
        r.high = (uint16_t)(s / 4);
    }
    r.durationMs = durationMs;
    return r;
}

} }
