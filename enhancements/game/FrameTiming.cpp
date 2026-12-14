#include "game/FrameTiming.h"

#include <cmath>

namespace pmr { namespace enh {

void LogicClock::Reset(uint64_t nowNs)
{
    m_logic = nowNs;
    m_started = true;
    m_due = true;
}

bool LogicClock::Frame(uint64_t nowNs, uint64_t tickNs)
{
    if (!m_started)
        Reset(nowNs);
    if (m_due) {   // the first frame after a start: a logic frame at once (delta measured from the previous one)
        m_due = false;
        m_logic = nowNs > m_logic ? nowNs : m_logic;
        return true;
    }
    if (nowNs < m_logic + tickNs)
        return false;
    if (nowNs - m_logic >= 2 * tickNs)
        m_logic = nowNs;     // late by a whole step or more: one frame with the whole delay, as the 60 setting has it
    else
        m_logic += tickNs;   // on time: exactly one step, whatever the drawn frame rate
    return true;
}

float LogicClock::Alpha(uint64_t nowNs, uint64_t tickNs) const
{
    if (!tickNs || nowNs <= m_logic)
        return 0.0f;
    double a = (double)(nowNs - m_logic) / (double)tickNs;
    return a >= 1.0 ? 1.0f : (float)a;
}

void FrameLimiter::SetCap(int fps)
{
    m_frameNs = fps > 0 ? 1000000000ull / (uint64_t)fps : 0;
}

uint64_t FrameLimiter::WaitNs(uint64_t frameStartNs, uint64_t nowNs) const
{
    if (!m_frameNs)
        return 0;
    uint64_t due = frameStartNs + m_frameNs;
    return nowNs < due ? due - nowNs : 0;
}

unsigned MsAccumulator::Advance(uint64_t nowNs)
{
    if (!m_started) {
        Reset(nowNs);
        return 0;
    }
    uint64_t total = (nowNs > m_last ? nowNs - m_last : 0) + m_remNs;
    m_last = nowNs;
    uint64_t ms = total / 1000000ull;
    m_remNs = total % 1000000ull;
    if (ms > 1000) {          // a stall (debugger, load): drop it, the game clamps anyway
        ms = 1000;
        m_remNs = 0;
    }
    return (unsigned)ms;
}

uint64_t SleepPortion(uint64_t waitNs, uint64_t spinNs)
{
    return waitNs > spinNs ? waitNs - spinNs : 0;
}

float Lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

void Slerp(const float a[4], const float b[4], float t, float out[4])
{
    float bb[4] = { b[0], b[1], b[2], b[3] };
    float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (d < 0.0f) {
        d = -d;
        for (float& v : bb)
            v = -v;
    }
    float wa, wb;
    if (d > 0.9995f) {
        wa = 1.0f - t;
        wb = t;
    } else {
        float th = std::acos(d);
        float s = std::sin(th);
        wa = std::sin((1.0f - t) * th) / s;
        wb = std::sin(t * th) / s;
    }
    float len = 0.0f;
    for (int i = 0; i < 4; i++) {
        out[i] = a[i] * wa + bb[i] * wb;
        len += out[i] * out[i];
    }
    len = std::sqrt(len);
    if (len > 0.0f)
        for (int i = 0; i < 4; i++)
            out[i] /= len;
}

} }
