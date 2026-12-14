#ifndef PMR_INPUTDEVICE_H
#define PMR_INPUTDEVICE_H

#include "pmr/types.h"

namespace IO {
namespace FF {

enum EffectType { };

class __declspec(novtable) IForceFeedback
{
public:
    virtual void FFEnable(bool enable) {}
    virtual void FFPause(bool pause) {}
    virtual u32 FFCreateEffect(EffectType type);
    virtual bool FFDestroyEffect(u32 effect) { return false; }
    virtual bool FFStartConstant(u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime, u16 fadeTime,
                                 u16 attack, u16 fade);
    virtual bool FFStartPeriodic(u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                 s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
    virtual bool FFStartCondition(u32 effect, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat, u16 posSat,
                                  s16 negCoef, s16 posCoef) { return false; }
    virtual bool FFStopEffect(u32 effect) { return false; }
    virtual bool FFIsPlaying(u32 effect) const { return false; }
protected:
    ~IForceFeedback() {}
};

} // namespace FF

class InputDevice : public FF::IForceFeedback
{
public:
    InputDevice();
    virtual u32 GetDeviceType() const = 0;
    virtual bool GetButtonState(u32 button) const = 0;
    virtual u16 GetButtonValue(u32 button) const = 0;
    virtual const char* GetButtonDownName() const { return 0; }
    void SetAxisTable(const u16* table, u16 count);
    u16 LookupAxisValue(u16 v) const;

    u32 m_4;
    const u16* m_axisTable;
    u16 m_axisCount;
};

} // namespace IO

#endif
