#ifndef PMR_MOTIONVIEW_H
#define PMR_MOTIONVIEW_H

#include "pmr/types.h"
#include "pmr/ViewSize.h"

#define PMR_MOTION_SCRIPT       PMR_VIEW_SIZE(0x10, 0x08)   // Script_Motion* (the current clip)
#define PMR_MOTION_FLAGS        PMR_VIEW_SIZE(0x14, 0x10)   // u8 loop counter, u8 bone count, u8 state bits, u8
#define PMR_MOTION_BONES        PMR_VIEW_SIZE(0x18, 0x18)   // the bone matrices
#define PMR_MOTION_SLAVES       PMR_VIEW_SIZE(0x1C, 0x20)
#define PMR_MOTION_BLEND        PMR_VIEW_SIZE(0x28, 0x38)   // BlendAnimation*
#define PMR_MOTION_SCENE        PMR_VIEW_SIZE(0x2C, 0x40)   // ThingManager_Process*
#define PMR_MOTION_TIME         PMR_VIEW_SIZE(0x30, 0x14)   // float time
#define PMR_MOTION_TIME2        PMR_VIEW_SIZE(0x34, 0x48)   // float previous time, raw time
#define PMR_MOTION_BONECTL      PMR_VIEW_SIZE(0x3C, 0x50)   // ArrayStatic<BoneController*, 10, 0>
#define PMR_MOTION_LOCALCTL     PMR_VIEW_SIZE(0x7C, 0xC8)   // ArrayStatic<LocalBoneController*, 8, 0>
#define PMR_MOTION_DIFFMODS     PMR_VIEW_SIZE(0xB4, 0x130)  // ArrayStatic<DifferenceAnimModifier*, 4, 0>
#define PMR_MOTION_SCALE        PMR_VIEW_SIZE(0xE0, 0x180)  // Vector (tint / alpha in w)
#define PMR_MOTION_PLAYER       PMR_VIEW_SIZE(0xF0, 0x178)  // Player_Base*
#define PMR_SIZEOF_Motion       PMR_VIEW_SIZE(0x100, 0x190)

#define PMR_MOTIONS_BLENDS      PMR_VIEW_SIZE(0x30, 0x40)

#define PMR_ARRAY_COUNT         PMR_VIEW_SIZE(0x08, 0x0C)
#define PMR_ARRAY_DATA          PMR_VIEW_SIZE(0x10, 0x18)

#define PMR_SCRIPTMOTION_MODELS     PMR_VIEW_SIZE(0x08, 0x10)   // m_8: the LOD model set
#define PMR_SCRIPTMOTION_ANIM       PMR_VIEW_SIZE(0x0C, 0x18)   // Gfx::AnimationData*
#define PMR_SCRIPTMOTION_MASTER     PMR_VIEW_SIZE(0x10, 0x20)   // Gfx::AnimModelMaster* (its first word: the bone count)
#define PMR_SCRIPTMOTION_BLENDSCALE PMR_VIEW_SIZE(0x24, 0x48)   // f32
#define PMR_SCRIPTMOTION_SLAVES     PMR_VIEW_SIZE(0x28, 0x50)   // Script_Slave_ARRAY
#define PMR_SCRIPTMOTION_FLAGS      PMR_VIEW_SIZE(0x30, 0x60)   // m_slaves.m_8: has idle / move / loops / has extra

#define PMR_THING_PREV              PMR_VIEW_SIZE(0x1C, 0x38)
#define PMR_THINGMANAGER_MOTIONS    PMR_VIEW_SIZE(0xD4, 0x110)

#if !defined(_MSC_VER)
typedef float PmrF32Arg;
#else
typedef u32 PmrF32Arg;
#endif
#include "pmr/VSlots.h"

#endif
