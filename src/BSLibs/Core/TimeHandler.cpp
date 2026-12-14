#include "pmr/types.h"
#include "pmr/TimeHandler.h"

// GLOBAL: PMR 0x0050B3B0
float g_fTimeMult = 1.0f;
// GLOBAL: PMR 0x0080DB38
u16 g_iFrameRateLock;
// GLOBAL: PMR 0x0050B3B4
int g_timer300 = 300;
// GLOBAL: PMR 0x0050B3B8
int g_timer163 = 163;
// GLOBAL: PMR 0x0050B3BC
int g_timer78 = 78;

// FUNCTION: PMR 0x0047C110 // PSP: TimeHandler_GetSlowMotion
extern "C" float TimeHandler_GetSlowMotion()
{
    return g_fTimeMult;
}

// FUNCTION: PMR 0x0047C120 // PSP: TimeHandler_SetSlowMotion
extern "C" void TimeHandler_SetSlowMotion(float v)
{
    g_fTimeMult = v;
    if (v < 0.0f)
        g_fTimeMult = 0.0f;
}

// FUNCTION: PMR 0x0047C150 // PSP: Timer_Heartbeat
extern "C" void Timer_Heartbeat()
{
    if (g_timer300 < 0)
        g_timer300 += 300;
    g_timer300 -= g_iDeltaTimeMS;
    if (g_timer163 < 0)
        g_timer163 += 163;
    g_timer163 -= g_iDeltaTimeMS;
    if (g_timer78 < 0)
        g_timer78 += 78;
    g_timer78 -= g_iDeltaTimeMS;
}

// FUNCTION: PMR 0x0047C1A0 // PSP: Timer_Interrupt300
extern "C" bool Timer_Interrupt300()
{
    return g_timer300 < 0 ? true : false;
}

// FUNCTION: PMR 0x0047C1B0 // PSP: Timer_Interrupt163
extern "C" bool Timer_Interrupt163()
{
    if (g_timer163 < 0)
        return true;
    return false;
}

// FUNCTION: PMR 0x0047C1C0 // PSP: TimeHandler_LockFrameRate
extern "C" void TimeHandler_LockFrameRate(u16 ms)
{
    g_iFrameRateLock = ms;
}
