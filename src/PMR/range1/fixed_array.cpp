#include "pmr/types.h"
#include "pmr/Vector.h"
#define PMR_ARRAYTEMPLATE_FILE "..\\..\\..\\..\\BSLibs\\Engine\\Utilities/ArrayTemplate.h"
#include "pmr/Array.h"

class BoneController;
class LocalBoneController;
class DifferenceAnimModifier;
namespace CollisionLib { class CollisionActor_Base; }

// FUNCTION: PMR 0x004324D0 sym=??0?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$09$0A@@@QAE@XZ
// FUNCTION: PMR 0x00432540 sym=??_G?$ArrayStatic@PAVCollisionActor_Base@CollisionLib@@$09$0A@@@UAEPAXI@Z
template class ArrayStatic<CollisionLib::CollisionActor_Base*, 10, 0>;

#if defined(_MSC_VER)
class ThingList { public: ThingList(); void Init(); u32 m_0, m_4, m_8; };
#else
#include "pmr/ThingList.h"
#endif
struct S40A9A0_Flags
{
    S40A9A0_Flags() { active = 0; }
    u32 bits : 23;
    u32 active : 1;            // bit 23
};
class __declspec(novtable) MotionHeader40A9A0
{
public:
    virtual ~MotionHeader40A9A0() {}
#if defined(_MSC_VER)
    u8 pad4[0xC];
    int m_10;
#else
    __w64 int m_10;
#endif
    S40A9A0_Flags m_14;
#if !defined(_MSC_VER)
    float m_30;
#endif
};
class Motion : public MotionHeader40A9A0
{
public:
    Motion();
    virtual ~Motion();
#if defined(_MSC_VER)
    int m_18;
    ThingList m_1c;
    int m_28;
    u8 pad2c[0x10];
#else
    __w64 int m_18;                            // the bones
    ThingList m_1c;
    __w64 int m_28;                            // BlendAnimation*
    void* m_2c;                                // ThingManager_Process*
    float m_34, m_38;
#endif
    ArrayStatic<BoneController*, 10, 0> m_3c;
    ArrayStatic<LocalBoneController*, 8, 0> m_7c;
    ArrayStatic<DifferenceAnimModifier*, 4, 0> m_b4;
#if defined(_MSC_VER)
    u8 paddc[4];
    Vector m_e0;
#else
    void* m_f0;
    Vector m_e0;
#endif
};
#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/MotionView.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(Motion) == PMR_SIZEOF_Motion && offsetof(Motion, m_10) == PMR_MOTION_SCRIPT
    && offsetof(Motion, m_14) == PMR_MOTION_FLAGS && offsetof(Motion, m_18) == PMR_MOTION_BONES
    && offsetof(Motion, m_1c) == PMR_MOTION_SLAVES && offsetof(Motion, m_28) == PMR_MOTION_BLEND
    && offsetof(Motion, m_2c) == PMR_MOTION_SCENE && offsetof(Motion, m_30) == PMR_MOTION_TIME && offsetof(Motion, m_34) == PMR_MOTION_TIME2
    && offsetof(Motion, m_3c) == PMR_MOTION_BONECTL && offsetof(Motion, m_7c) == PMR_MOTION_LOCALCTL
    && offsetof(Motion, m_b4) == PMR_MOTION_DIFFMODS && offsetof(Motion, m_e0) == PMR_MOTION_SCALE
    && offsetof(Motion, m_f0) == PMR_MOTION_PLAYER, "Motion differs from pmr/MotionView.h");
static_assert(offsetof(Motion, m_3c.m_count) - offsetof(Motion, m_3c) == PMR_ARRAY_COUNT
    && offsetof(Motion, m_3c.m_data) - offsetof(Motion, m_3c) == PMR_ARRAY_DATA, "Array differs from pmr/MotionView.h");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x0040AA50 // PSP: Motion::~Motion()
Motion::~Motion()
{
}

// FUNCTION: PMR 0x0040A9A0 // PSP: Motion::Motion()
// FUNCTION: PMR 0x0040AAF0 sym=??_GMotion@@UAEPAXI@Z
Motion::Motion() : m_18(m_10 = 0), m_28(0), m_e0(1.0f, 1.0f, 1.0f, 1.0f)
{
    m_1c.Init();
}
