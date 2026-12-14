#include "pmr/types.h"

namespace IO {
namespace FF {
enum EffectType { };
class IForceFeedback
{
public:
    virtual bool FFEnable(bool enable);
    virtual bool FFPause(bool pause);
    virtual u32 FFCreateEffect(EffectType type);
    virtual bool FFDestroyEffect(u32 effect);
    virtual bool FFStartConstant(u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime, u16 fadeTime,
                                 u16 attack, u16 fade);
    virtual bool FFStartPeriodic(u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                 s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
    virtual bool FFStartCondition(u32 effect, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat, u16 posSat,
                                  s16 negCoef, s16 posCoef);
    virtual bool FFStopEffect(u32 effect);
    virtual bool FFIsPlaying(u32 effect) const;
};
}
}

// FUNCTION: PMR 0x004765A0 // PSP: IO::FF::IForceFeedback::FFCreateEffect(IO::FF::EffectType)
u32 IO::FF::IForceFeedback::FFCreateEffect(IO::FF::EffectType type)
{
    return (u32)-1;
}

// FUNCTION: PMR 0x004765B0 // PSP: IO::FF::IForceFeedback::FFStartPeriodic(unsigned int, unsigned short, unsigned short, unsigned short, short, unsigned short, unsigned short, short, unsigned short, unsigned short, unsigned short, unsigned short)
bool IO::FF::IForceFeedback::FFStartPeriodic(u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                     s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade)
{
    return false;
}

// FUNCTION: PMR 0x004765C0 // PSP: IO::FF::IForceFeedback::FFStartConstant(unsigned int, unsigned short, unsigned short, short, short, unsigned short, unsigned short, unsigned short, unsigned short)
bool IO::FF::IForceFeedback::FFStartConstant(u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime,
                                             u16 fadeTime, u16 attack, u16 fade)
{
    return false;
}
