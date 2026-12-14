#ifndef PMR_KARTEXTRAPOLATOR_H
#define PMR_KARTEXTRAPOLATOR_H

#include "pmr/ViewSize.h"

#define PMR_SIZEOF_KsWheel           PMR_VIEW_SIZE(0xC0, 0xE0)
#define PMR_KSWHEEL_HIT              0x10                             // CollisionLib::CollisionInfo
#define PMR_KSWHEEL_PLANE            PMR_VIEW_SIZE(0xA0, 0xC0)        // the ground plane
#define PMR_KSWHEEL_B0               PMR_VIEW_SIZE(0xB0, 0xD0)

// KartPositionExtrapolator
#define PMR_KPE_KART                 0x40                             // Thing_PMR_Kart*
#define PMR_KPE_44                   PMR_VIEW_SIZE(0x44, 0x48)
#define PMR_KPE_48                   PMR_VIEW_SIZE(0x48, 0x4C)
#define PMR_KPE_4C                   PMR_VIEW_SIZE(0x4C, 0x50)
#define PMR_KPE_WHEEL                PMR_VIEW_SIZE(0x50, 0x60)        // KsWheel (16-aligned)
#define PMR_KPE_110                  PMR_VIEW_SIZE(0x110, 0x140)
#define PMR_KPE_120                  PMR_VIEW_SIZE(0x120, 0x150)
#define PMR_KPE_130                  PMR_VIEW_SIZE(0x130, 0x160)
#define PMR_SIZEOF_KartPositionExtrapolator PMR_VIEW_SIZE(0x140, 0x170)

#if defined(_MSC_VER) && !defined(__clang__)
#define PMR_KPE_OFFSET(type, member, off)
#else
#define PMR_KPE_OFFSET(type, member, off) static_assert(__builtin_offsetof(type, member) == (off), #type "::" #member " is not at its pmr/KartExtrapolator.h place");
#endif

#endif
