#include "pmr/types.h"
#include "pmr/TimeHandler.h"

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceFrequency(__int64* freq);
extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64* count);
extern u16 g_iFrameRateLock;

// GLOBAL: PMR 0x00869B4C
u32 g_perfFreqRefreshMS;
// GLOBAL: PMR 0x00869B50
__int64 g_perfFreq;
// GLOBAL: PMR 0x00869B58
__int64 g_perfLastCount;
// GLOBAL: PMR 0x00869B60
float g_fDeltaTimeSec;
// GLOBAL: PMR 0x00869B64
float g_fDeltaTimeSec_inv;
// GLOBAL: PMR 0x00869B68
float g_fDeltaTimeMS;
// GLOBAL: PMR 0x00869B6C
u32 g_iDeltaTimeMS;
// GLOBAL: PMR 0x00869B70
float g_fDeltaTime60th;
// GLOBAL: PMR 0x00869B74
u32 g_iLastDeltaTimeMS;
// GLOBAL: PMR 0x00869B78
u32 g_iDeltaTime60th;
// GLOBAL: PMR 0x00869B7C
u32 g_iFPS;

// GLOBAL: PMR 0x0050B438
__int64 g_frameStart = -1;

// FUNCTION: PMR 0x0047D180 // PSP: TimeHandler_Init
void TimeHandler_Init()
{
    QueryPerformanceFrequency(&g_perfFreq);
    QueryPerformanceCounter(&g_perfLastCount);
    g_perfFreqRefreshMS = 200;
    g_iDeltaTimeMS = 1;
    g_fTimeMult = 1.0f;
    g_iFPS = 0;
}

// FUNCTION: PMR 0x0047D1C0 // PSP: TimeHandler_Heartbeat
void TimeHandler_Heartbeat()
{
    __int64 now;
    QueryPerformanceCounter(&now);
    g_iLastDeltaTimeMS = g_iDeltaTimeMS;
    g_iDeltaTimeMS = (u32)((unsigned __int64)((now - g_perfLastCount) * 1000) / (unsigned __int64)g_perfFreq);
    g_perfLastCount = now;
    if (g_iFrameRateLock > 0) {
        if (g_iDeltaTimeMS <= g_iFrameRateLock)
            g_iDeltaTimeMS = g_iFrameRateLock;
    } else if (g_iDeltaTimeMS >= 100) {
        g_iDeltaTimeMS = 100;
        goto fps;
    }
    if (g_iDeltaTimeMS == 0)
        g_iFPS = 0;
    else {
fps:
        g_iFPS = (int)(1000.0f / (float)g_iDeltaTimeMS);
        if (g_iDeltaTimeMS > 50)
            g_iDeltaTimeMS = 50;
    }
    if (g_fTimeMult != 1.0f) {
        g_iDeltaTimeMS = (int)((float)g_iDeltaTimeMS * g_fTimeMult);
        if (g_iDeltaTimeMS == 0 && g_fTimeMult != 0.0f)
            g_iDeltaTimeMS = 1;
    }
    g_fDeltaTimeSec = (g_fDeltaTimeMS = (float)g_iDeltaTimeMS) * 0.001f;
    g_fDeltaTime60th = (float)g_iDeltaTimeMS * (60.0f * 0.001f);
    g_iDeltaTime60th = (int)g_fDeltaTime60th;
    if (g_fDeltaTimeSec == 0.0f)
        g_fDeltaTimeSec_inv = 1.0f;
    else
        g_fDeltaTimeSec_inv = 1.0f / g_fDeltaTimeSec;
    g_perfFreqRefreshMS -= g_iDeltaTimeMS;
    if ((int)g_perfFreqRefreshMS <= 0) {
        QueryPerformanceFrequency(&g_perfFreq);
        g_perfFreqRefreshMS = 200;
    }
}

// FUNCTION: PMR 0x0047D3E0 // PSP: TimeHandler_SetTimeElapsedSec_f32
void TimeHandler_SetTimeElapsedSec_f32(float sec)
{
    g_iDeltaTimeMS = (int)(sec * 1000.0f);
    g_fDeltaTimeSec = sec;
    g_fDeltaTime60th = g_iDeltaTimeMS * (60.0f * 0.001f);
    g_iDeltaTime60th = (int)g_fDeltaTime60th;
    g_fDeltaTimeSec_inv = 1.0f / sec;
}

// FUNCTION: PMR 0x0047D480 // PSP: TimeHandler_Throttle (empty on the PSP)
void TimeHandler_Throttle(int ms)
{
    if (g_frameStart != -1)
    {
        u32 target = ms * 10000;
        __int64 elapsed = 0;
        while (elapsed < target)
        {
            __int64 now;
            QueryPerformanceCounter(&now);
            elapsed = (now - g_frameStart) * 10000000 / (unsigned __int64)g_perfFreq;
        }
    }
    QueryPerformanceCounter(&g_frameStart);
}
