#ifndef PMR_VSLOTS_H
#define PMR_VSLOTS_H

#if defined(_MSC_VER)
#define PMR_VDTOR_2ND
#define PMR_THING_DTOR_SLOTS
#define PMR_THING_TYPE_SLOTS
#define PMR_GS_SERIALIZER_SLOTS
#else
#define PMR_VDTOR_2ND virtual void PmrDtorDeleting();
#define PMR_THING_DTOR_SLOTS virtual void PmrThingDtor0(); virtual void PmrThingDtor1();
#define PMR_THING_TYPE_SLOTS virtual void PmrThingIsOfType(); virtual void PmrThingGetTypeID();
#define PMR_GS_SERIALIZER_SLOTS virtual void PmrGsSaveProcess(); virtual void PmrGsRestoreProcess();
#endif

#include "pmr/ViewSize.h"
#define PMR_THING_TYPEDATA PMR_VIEW_SIZE(0x10, 0x20)    // m_pThingTypeData
#define PMR_THING_D0       PMR_VIEW_SIZE(0xD0, 0x110)
#define PMR_THING_MANAGER  PMR_VIEW_SIZE(0x18, 0x30)
#define PMR_THING_PLAYER   PMR_VIEW_SIZE(0x28, 0x50)
#define PMR_THING_FLAGS    PMR_VIEW_SIZE(0x30, 0x5C)    // m_thingFlags
#define PMR_THING_TEAM     PMR_VIEW_SIZE(0x34, 0x60)
#define PMR_THING_SLAVEMATRIX PMR_VIEW_SIZE(0xE0, 0x120) // m_slaveMatrix
#define PMR_THING_END      PMR_VIEW_SIZE(0x130, 0x178)  // the first member of a derived thing

#endif
