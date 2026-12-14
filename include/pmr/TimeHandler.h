#ifndef PMR_TIMEHANDLER_H
#define PMR_TIMEHANDLER_H

#include "pmr/types.h"

extern u32 g_perfFreqRefreshMS;
extern __int64 g_perfFreq;
extern __int64 g_perfLastCount;
extern float g_fDeltaTimeSec;
extern float g_fDeltaTimeSec_inv;
extern float g_fDeltaTimeMS;
extern u32 g_iDeltaTimeMS;
extern float g_fDeltaTime60th;
extern u32 g_iLastDeltaTimeMS;
extern u32 g_iDeltaTime60th;
extern u32 g_iFPS;
extern float g_fTimeMult;

#endif
