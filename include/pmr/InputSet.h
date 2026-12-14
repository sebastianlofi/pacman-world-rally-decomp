#ifndef PMR_INPUTSET_H
#define PMR_INPUTSET_H

#include "pmr/types.h"
#include "pmr/InputDevice.h"

namespace IO {

struct ButtonMap;

class InputSet : public FF::IForceFeedback
{
public:
    // One mapped button of a device: 0 up, 1 released, 2 held, 3 pressed; its analogue value and game button.
    struct ButtonState
    {
        int m_state;
        u16 m_value;
        u16 m_button;
    };
    struct DeviceSlot
    {
        InputDevice* m_device;
        const ButtonMap* m_buttonMap;
        ButtonState m_buttons[128];
        int m_effects[15];
    };
    // One game button: the maximum over the devices (Heartbeat).
    struct Button
    {
        int m_id;
        int m_state;
        u16 m_value;
    };

    InputSet();
    virtual void FFEnable(bool enable);
    virtual void FFPause(bool pause);
    virtual u32 FFCreateEffect(FF::EffectType type);
    virtual bool FFDestroyEffect(u32 effect);
    virtual bool FFStartConstant(u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime, u16 fadeTime,
                                 u16 attack, u16 fade);
    virtual bool FFStartPeriodic(u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                 s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
    virtual bool FFStartCondition(u32 effect, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat, u16 posSat,
                                  s16 negCoef, s16 posCoef);
    virtual bool FFStopEffect(u32 effect);
    virtual bool FFIsPlaying(u32 effect) const;
    virtual ~InputSet();

    bool HasAnyDevice() const;
    int AddDevice(InputDevice& device);
    u32 GetDeviceType(unsigned int slot) const;
    u32 GetDevicePort(unsigned int slot) const;
    void SetAxisTable(unsigned int slot, const u16* table, u16 count);
    int GetButtonState(int button) const;
    u16 GetButtonValue(int button) const;
    bool AnyButtonDown() const;
    void SetButtonMap(unsigned int slot, const ButtonMap* map);
    void Heartbeat();

    DeviceSlot m_devices[8];
    Button m_buttons[64];
    u32 m_buttonCount;
    bool m_ffEnabled;
    bool m_ffPaused;
    u32 m_effects[15];
};

} // namespace IO

#endif
