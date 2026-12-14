#include "pmr/types.h"

struct TimeStats;
class TimeService { public: static TimeStats* const s_pStats; };

// GLOBAL: PMR 0x004FF638
TimeStats* const TimeService::s_pStats = 0;
