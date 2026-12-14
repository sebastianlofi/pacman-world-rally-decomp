#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/Memory.h"

// FUNCTION: PMR 0x00474d40 sym=?C474D40_Empty@@
void C474D40_Empty() {}

// FUNCTION: PMR 0x00474dc0 sym=?C474DC0_Empty@@
void C474DC0_Empty() {}

// FUNCTION: PMR 0x00474dd0 sym=?C474DD0_Empty@@
void C474DD0_Empty() {}

// FUNCTION: PMR 0x00476390 sym=?Forward@C476390@@
class C476390 { public: void Target(); void Forward(); };
void C476390::Forward() { Target(); }

// FUNCTION: PMR 0x004763a0 sym=?Forward@C4763A0@@
class C4763A0 { public: void Target(); void Forward(); };
void C4763A0::Forward() { Target(); }

// FUNCTION: PMR 0x004763b0 sym=?Forward@C4763B0@@
class C4763B0 { public: void Target(); void Forward(); };
void C4763B0::Forward() { Target(); }
