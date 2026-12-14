#ifndef PMR_INPUTDEVICEDI_H
#define PMR_INPUTDEVICEDI_H

#include "pmr/types.h"
#include "pmr/InputDevice.h"
#include <string.h>

struct IDIEffect;

struct IDIDevice
{
    virtual long __stdcall QueryInterface(const void* iid, void** out) = 0;
    virtual u32 __stdcall AddRef() = 0;
    virtual u32 __stdcall Release() = 0;
    virtual long __stdcall GetCapabilities(void* caps) = 0;
    virtual long __stdcall EnumObjects(void* cb, void* ref, u32 flags) = 0;
    virtual long __stdcall GetProperty(const void* guid, void* prop) = 0;
    virtual long __stdcall SetProperty(const void* guid, const void* prop) = 0;
    virtual long __stdcall Acquire() = 0;
    virtual long __stdcall Unacquire() = 0;
    virtual long __stdcall GetDeviceState(u32 size, void* data) = 0;
    virtual long __stdcall M10() = 0; virtual long __stdcall SetDataFormat(const void* fmt) = 0;
    virtual long __stdcall M12() = 0; virtual long __stdcall SetCooperativeLevel(u32 hwnd, u32 flags) = 0;
    virtual long __stdcall M14() = 0; virtual long __stdcall M15() = 0;
    virtual long __stdcall M16() = 0; virtual long __stdcall M17() = 0;
    virtual long __stdcall CreateEffect(const void* guid, const void* eff, IDIEffect** out, void* outer) = 0;
    virtual long __stdcall M19() = 0;
    virtual long __stdcall M20() = 0; virtual long __stdcall M21() = 0;
    virtual long __stdcall SendForceFeedbackCommand(u32 cmd) = 0; virtual long __stdcall M23() = 0;
    virtual long __stdcall M24() = 0;
    virtual long __stdcall Poll() = 0;
};

struct PadState478400
{
    u32 m_axes[8];
    u32 m_pov[4];
    u8 m_buttons[32];
};

struct Guid478400 { u32 d[4]; };
inline bool operator==(const Guid478400& a, const Guid478400& b) { return memcmp(&a, &b, sizeof(Guid478400)) == 0; }
struct DIDeviceInstance478400
{
    u32 dwSize; Guid478400 guidInstance; Guid478400 guidProduct;
    u32 dwDevType;
    char tszInstanceName[260];
    char tszProductName[260];
};

struct Effect478400
{
    IDIEffect* m_effect;
    u32 m_type;
    int m_time;
};

struct IDInput
{
    virtual long __stdcall QueryInterface(const void* iid, void** out) = 0;
    virtual u32 __stdcall AddRef() = 0;
    virtual u32 __stdcall Release() = 0;
    virtual long __stdcall CreateDevice(const void* guid, IDIDevice** out, void* outer) = 0;
    virtual long __stdcall EnumDevices(u32 type, void* cb, void* ref, u32 flags) = 0;
};

namespace IO { class JoystickDI : public IO::InputDevice
{
public:
    IDIDevice* m_device;
    Guid478400 m_guid;
    char m_productName[0x104];
    u32 m_128;
    PadState478400 m_state;
    bool m_17C;
    u8 m_17D;
    u8 m_17E;
    u32 m_180;
    Effect478400 m_effects[15];
    void Update();
    __declspec(noinline) int ToEffectDirection(int magnitude, s16* angle, u32* flags);
    JoystickDI();
    ~JoystickDI();
    __declspec(noinline) void Reset();
    virtual void FFEnable(bool enable);
    virtual void FFPause(bool pause);
    virtual u32 FFCreateEffect(FF::EffectType type);
    virtual bool FFDestroyEffect(u32 slot);
    virtual bool FFStartConstant(u32 slot, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime,
                                 u16 fadeTime, u16 attack, u16 fade);
    virtual bool FFStartPeriodic(u32 slot, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                 s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
    virtual bool FFStartCondition(u32 slot, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat,
                                  u16 posSat, s16 negCoef, s16 posCoef);
    virtual bool FFStopEffect(u32 slot);
    virtual bool FFIsPlaying(u32 slot) const;
    virtual u32 GetDeviceType() const;
    virtual bool GetButtonState(u32 button) const;
    virtual u16 GetButtonValue(u32 button) const;
    virtual const char* GetButtonDownName() const;
    bool Open(const DIDeviceInstance478400* inst, int slot, u32 hwnd, IDInput* di);
}; }

class C4785E0
{
public:
    IO::JoystickDI m_devices[4];
    C4785E0();
    void UpdateActive();
    bool EnumDevices(u32 owner, IDInput* di);
    int FindDevice(u32 n, const u32* types);
};

namespace IO { class KeyboardDI : public IO::InputDevice
{
public:
    char m_keys[0x100];
    KeyboardDI(u32 a);
    ~KeyboardDI();
    virtual u32 GetDeviceType() const { return 0; }
    virtual bool GetButtonState(u32 button) const;
    virtual u16 GetButtonValue(u32 button) const;
    virtual const char* GetButtonDownName() const;
    void Poll();
}; }

#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(sizeof(IO::KeyboardDI) == 0x120, "IO::KeyboardDI natively");
static_assert(sizeof(IO::JoystickDI) == 0x288, "IO::JoystickDI natively");
static_assert(sizeof(C4785E0) == 0xA20, "C4785E0 natively");
#endif

#endif
