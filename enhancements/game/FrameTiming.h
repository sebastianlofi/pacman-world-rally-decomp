// Fixed logic step at every Frame Rate Limit; drawing at the display / cap rate.
//
// Original: Game::Loop (PSP name, PC 0x00406DE0) calls TimeHandler_Throttle (0x0047D480,
// a QueryPerformanceCounter busy-wait to the minimum frame time Game +0x19C = 17 ms), then runs logic and drawing
// in one pass. The logic takes a variable step: the frame time in whole ms (g_iDeltaTimeMS), floored to the 16 ms
// of g_iFrameRateLock and clamped to 50. At 60 the steps are therefore 17 ms: 58.8 logic frames per second.
//
// Enhanced (hook set 05 frame-timer / game-loop): Frame Rate Limit 1..60 keeps that loop as it is. Off and the caps
// above 60 keep the same logic: LogicClock runs one logic frame each time 17 ms (Game +0x19C) of the logic clock
// have passed, and the game's frame delta is measured on that clock, so the logic sees the very steps of the 60
// setting (17 ms, the same 16 ms floor). The loop runs at the cap; a frame without a logic step only draws
// (Game::Loop's game-loop hook). FrameLimiter / SleepPortion: the wait sleeps instead of busy-waiting.
#pragma once

#include <cstdint>

namespace pmr { namespace enh {

// The logic clock of the fixed step (Frame Rate Limit Off and above 60). One logic frame per `tickNs` of real
// time, at most one per drawn frame. A frame that starts two or more steps late (a load, a stall) is one logic frame
// with the whole delay as its delta, as the 60 setting's loop has it (the game clamps it to 50 ms).
class LogicClock
{
public:
    // Starts the clock at `nowNs`; the next Frame() is a logic frame.
    void Reset(uint64_t nowNs);
    bool Started() const { return m_started; }
    // Once per loop, at the frame's start: true = this frame runs a logic step (the clock then moves on).
    bool Frame(uint64_t nowNs, uint64_t tickNs);
    // The logic clock: the time of the last logic step. The game's frame delta is measured on it.
    uint64_t LogicNs() const { return m_logic; }
    // How far drawing is past the last logic step, in steps, 0..1 (the interpolation factor).
    float Alpha(uint64_t nowNs, uint64_t tickNs) const;

private:
    uint64_t m_logic = 0;
    bool m_started = false;
    bool m_due = false;
};

// Frame cap (Options): 0 = off.
class FrameLimiter
{
public:
    void SetCap(int fps);
    // Nanoseconds to wait before presenting the frame started at `frameStartNs` (0 = none).
    uint64_t WaitNs(uint64_t frameStartNs, uint64_t nowNs) const;
private:
    uint64_t m_frameNs = 0;
};

// Whole-millisecond frame deltas without losing the fraction (the original truncates every frame).
class MsAccumulator
{
public:
    void Reset(uint64_t nowNs) { m_last = nowNs; m_remNs = 0; m_started = true; }
    // Milliseconds since the previous call, fraction carried; the first call returns 0.
    unsigned Advance(uint64_t nowNs);
private:
    uint64_t m_last = 0;
    uint64_t m_remNs = 0;
    bool m_started = false;
};

// The game's own 60 Hz frame lock: Game +0x19C = 17 ms, the minimum frame time Game::Loop hands to
// TimeHandler_Throttle (0x0047D480), and g_iFrameRateLock = 16 ms (GFX_Base::LockFrameRate(60) from
// TimeHandler_Process::Create), the floor TimeHandler_Heartbeat (0x0047D1C0) clamps the frame delta up to.
// Frame caps 1..60 (60 is the default) run the original loop, logic and drawing together at most every 17 ms; Off
// (0) and caps above 60 draw at the cap and step the logic with LogicClock (the same 17 ms steps).
inline bool GameFrameLockFor(int frameCap) { return frameCap > 0 && frameCap <= 60; }

// Off without V-Sync: no frame is shorter than this (1 ms = at most 1000 drawn frames per second).
const uint64_t kMinUnlockedFrameNs = 1000000ull;

// How long to sleep before spinning for the rest of a wait: the OS sleep is coarse, so the last
// `spinNs` are spun. Returns 0 when the wait is too short to sleep at all.
uint64_t SleepPortion(uint64_t waitNs, uint64_t spinNs = 1000000ull);

// Linear / spherical interpolation helpers for the render pass.
float Lerp(float a, float b, float t);
// Quaternions as x, y, z, w; shortest path, normalised result.
void Slerp(const float a[4], const float b[4], float t, float out[4]);

} }
