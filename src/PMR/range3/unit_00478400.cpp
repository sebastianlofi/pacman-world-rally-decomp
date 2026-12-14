#include "pmr/types.h"
#include "pmr/TimeHandler.h"
#include "pmr/InputDeviceDI.h"
#include <string.h>

// FUNCTION: PMR 0x00478400
IO::JoystickDI::JoystickDI()
{
    Reset();
}

// FUNCTION: PMR 0x004776F0
IO::JoystickDI::~JoystickDI()
{
}

// FUNCTION: PMR 0x004785E0
C4785E0::C4785E0()
{
}

// FUNCTION: PMR 0x004773B0
IO::KeyboardDI::KeyboardDI(u32 a)
{
    m_4 = a;
    memset(m_keys, 0, sizeof(m_keys));
}

// FUNCTION: PMR 0x00477450
IO::KeyboardDI::~KeyboardDI()
{
}

// FUNCTION: PMR 0x004773E0
bool IO::KeyboardDI::GetButtonState(u32 button) const
{
    return (m_keys[button] & 0x80) != 0;
}

// FUNCTION: PMR 0x00477400
u16 IO::KeyboardDI::GetButtonValue(u32 button) const
{
    return (m_keys[button] & 0x80) ? 0xFFFF : 0;
}

// GLOBAL: PMR 0x0080D8D4
IDIDevice* g_keyboards[4];

// FUNCTION: PMR 0x00477570
void IO::KeyboardDI::Poll()
{
    if (g_keyboards[m_4]->GetDeviceState(0x100, m_keys) < 0)
    {
        while (g_keyboards[m_4]->Acquire() == (long)0x8007001E)
            ;
    }
}

struct EnumCtx4775B0
{
    u32 m_owner;
    IDInput* m_di;
};

// GLOBAL: PMR 0x0080D8E4
u32 g_numKeyboards;
int __stdcall EnumDeviceCb_4774E0(const void* inst, void* ref);
struct DIDeviceInstanceHead { u32 dwSize; Guid478400 guidInstance; };
extern "C" const u8 c_dfDIKeyboard[];      // dinput8.lib DIDATAFORMATs
extern "C" const u8 c_dfDIMouse2[];
// GLOBAL: PMR 0x0080D928
IDIDevice* g_mice[4];
// GLOBAL: PMR 0x0080D938
u32 g_numMice;

// FUNCTION: PMR 0x004774E0
int __stdcall EnumDeviceCb_4774E0(const void* inst, void* ref)
{
    if (g_numKeyboards >= 4)
        return 0;
    EnumCtx4775B0* ctx = (EnumCtx4775B0*)ref;
    if (ctx->m_di->CreateDevice(&((const DIDeviceInstanceHead*)inst)->guidInstance, &g_keyboards[g_numKeyboards], 0) < 0)
        return 0;
    if (g_keyboards[g_numKeyboards]->SetDataFormat(c_dfDIKeyboard) < 0)
        return 0;
    if (g_keyboards[g_numKeyboards]->SetCooperativeLevel(ctx->m_owner, 0x16) < 0)
        return 0;
    g_numKeyboards++;
    return 1;
}

// FUNCTION: PMR 0x00478720
int __stdcall EnumDeviceCb_478720(const void* inst, void* ref)
{
    if (g_numMice >= 4)
        return 0;
    EnumCtx4775B0* ctx = (EnumCtx4775B0*)ref;
    if (ctx->m_di->CreateDevice(&((const DIDeviceInstanceHead*)inst)->guidInstance, &g_mice[g_numMice], 0) < 0)
        return 0;
    if (g_mice[g_numMice]->SetDataFormat(c_dfDIMouse2) < 0)
        return 0;
    if (g_mice[g_numMice]->SetCooperativeLevel(ctx->m_owner, 6) < 0)
        return 0;
    g_numMice++;
    return 1;
}

// FUNCTION: PMR 0x004775B0
bool EnumControllers_4775B0(u32 owner, IDInput* di)
{
    EnumCtx4775B0 ctx;
    ctx.m_owner = owner;
    g_numKeyboards = 0;
    ctx.m_di = di;
#if defined(_MSC_VER)
    return di->EnumDevices(3, EnumDeviceCb_4774E0, &ctx, 1) >= 0 ? true : false;
#else
    return di->EnumDevices(3, (void*)EnumDeviceCb_4774E0, &ctx, 1) >= 0 ? true : false;
#endif
}

int __stdcall EnumDeviceCb_478720(const void* inst, void* ref);

// FUNCTION: PMR 0x004787B0
bool EnumDevices_4787B0(u32 owner, IDInput* di)
{
    EnumCtx4775B0 ctx;
    ctx.m_owner = owner;
    g_numMice = 0;
    ctx.m_di = di;
#if defined(_MSC_VER)
    return di->EnumDevices(2, EnumDeviceCb_478720, &ctx, 1) >= 0 ? true : false;
#else
    return di->EnumDevices(2, (void*)EnumDeviceCb_478720, &ctx, 1) >= 0 ? true : false;
#endif
}

struct EnumCtx4786E0
{
    C4785E0* m_mgr;
    IDInput* m_di;
    u32 m_owner;
    u32 m_found;
};

int __stdcall EnumDeviceCb_478600(const void* inst, void* ref);

// FUNCTION: PMR 0x004786E0
bool C4785E0::EnumDevices(u32 owner, IDInput* di)
{
    EnumCtx4786E0 ctx = { this, di, owner, 0 };
#if defined(_MSC_VER)
    return di->EnumDevices(4, EnumDeviceCb_478600, &ctx, 1) >= 0 ? true : false;
#else
    return di->EnumDevices(4, (void*)EnumDeviceCb_478600, &ctx, 1) >= 0 ? true : false;
#endif
}

// FUNCTION: PMR 0x004783D0
void C4785E0::UpdateActive()
{
    IO::JoystickDI* dev = m_devices;
    for (int n = 4; n != 0; n--)
    {
        if (dev->m_17C)
            dev->Update();
        dev++;
    }
}

// FUNCTION: PMR 0x00477630
int C4785E0::FindDevice(u32 n, const u32* types)
{
    if (n >= 4)
        return -1;
    if (!types)
        return n;
    u32 k = 0;
    u32 seen = 0;
    u32 i;
    for (u32 j = 0; types[j]; j++)
    {
        for (i = 0; i < 4; i++)
        {
            if (m_devices[i].m_17C && m_devices[i].m_128 == types[j])
            {
                if (n == k)
                    return i;
                k++;
            }
        }
        seen |= 1 << types[j];
    }
    for (i = 0; i < 4; i++)
    {
        if (m_devices[i].m_17C && !(seen & (1 << m_devices[i].m_128)))
        {
            if (n == k)
                return i;
            k++;
        }
    }
    return -1;
}

// FUNCTION: PMR 0x00477710
void IO::JoystickDI::Reset()
{
    m_128 = 0;
    m_productName[0] = 0;
    memset(&m_state, 0, sizeof(m_state));
    m_state.m_pov[0] = 0xFFFF;
    m_state.m_pov[1] = 0xFFFF;
    m_state.m_pov[2] = 0xFFFF;
    m_state.m_pov[3] = 0xFFFF;
    m_17C = false;
    m_17D = 0;
    m_17E = 0;
    m_180 = 0;
    for (int i = 0; i < 15; i++)
        m_effects[i].m_effect = 0;
}

long StopEffect_478AA0(IDIEffect* effect, IDIDevice* device);

// FUNCTION: PMR 0x00477870
void IO::JoystickDI::Update()
{
    if (m_device->Poll() < 0)
    {
        while (m_device->Acquire() == (long)0x8007001E)
            ;
        return;
    }
    m_device->GetDeviceState(0x50, &m_state);
    for (int i = 0; i < 15; i++)
    {
        Effect478400* e = &m_effects[i];
        if (e->m_effect && e->m_time != 0xFFFF && e->m_time > 0)
        {
            e->m_time -= g_iDeltaTimeMS ;
            if (e->m_time <= 0)
                StopEffect_478AA0(e->m_effect, m_device);
        }
    }
}

void SinCosDeg_47B840(float degrees, float* s, float* c);

// FUNCTION: PMR 0x00477EB0
int IO::JoystickDI::ToEffectDirection(int magnitude, s16* angle, u32* flags)
{
    *angle %= 360;
    if (*angle < 0)
        *angle += 360;
    *flags = 2;
    if (m_180 == 2)
    {
        *angle *= 100;
        *flags |= 0x20;
        return magnitude;
    }
    float s, c;
    SinCosDeg_47B840(*angle, &s, &c);
    *angle = 0;
    *flags |= 0x10;
    return (int)(magnitude * s);
}

long ReleaseEffect_478AC0(IDIEffect* effect, IDIDevice* device);

// FUNCTION: PMR 0x00477C10
void IO::JoystickDI::FFPause(bool pause)
{
    if (m_17E)
        m_device->SendForceFeedbackCommand(pause ? 4 : 8);   // DISFFC_PAUSE / DISFFC_CONTINUE
}

// FUNCTION: PMR 0x00477E70
bool IO::JoystickDI::FFDestroyEffect(u32 slot)
{
    if (ReleaseEffect_478AC0(m_effects[slot].m_effect, m_device) >= 0) {
        m_effects[slot].m_effect = 0;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00477700
u32 IO::JoystickDI::GetDeviceType() const
{
    return 2;
}

// FUNCTION: PMR 0x004778F0
bool IO::JoystickDI::GetButtonState(u32 button) const
{
    if (button < 0x20)
        return (m_state.m_buttons[button] & 0x80) != 0;
    if (button >= 0x30 && button <= 0x3F && (u16)m_state.m_pov[button & 3] == 0xFFFF)
        return false;
    int v;
    u32 pov;
    switch (button) {
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27:
        v = m_state.m_axes[button - 0x20];
        return v > 0 ? LookupAxisValue(v) > 0 : 0;
    case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:
        v = m_state.m_axes[button - 0x28];
        return v < 0 ? LookupAxisValue(-v) > 0 : 0;
    case 0x30: case 0x31: case 0x32: case 0x33:
        pov = m_state.m_pov[button - 0x30];
        return pov > 27000 || pov < 9000;
    case 0x34: case 0x35: case 0x36: case 0x37:
        pov = m_state.m_pov[button - 0x34];
        return pov > 0 && pov < 18000;
    case 0x38: case 0x39: case 0x3A: case 0x3B:
        pov = m_state.m_pov[button - 0x38];
        return pov > 9000 && pov < 27000;
    case 0x3C: case 0x3D: case 0x3E: case 0x3F:
        pov = m_state.m_pov[button - 0x3C];
        return pov > 18000 && pov < 36000;
    }
    return false;
}

// FUNCTION: PMR 0x00477A10
u16 IO::JoystickDI::GetButtonValue(u32 button) const
{
    if (button < 0x20)
        return (m_state.m_buttons[button] & 0x80) ? 0xFFFF : 0;
    if (button >= 0x30 && button <= 0x3F && (u16)m_state.m_pov[button & 3] == 0xFFFF)
        return 0;
    int v;
    u32 pov;
    switch (button) {
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27:
        v = m_state.m_axes[button - 0x20];
        return v > 0 ? LookupAxisValue(v) : 0;
    case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:
        v = m_state.m_axes[button - 0x28];
        return v < 0 ? LookupAxisValue(-v) : 0;
    case 0x30: case 0x31: case 0x32: case 0x33:
        pov = m_state.m_pov[button - 0x30];
        return pov > 27000 || pov < 9000 ? 0xFFFF : 0;
    case 0x34: case 0x35: case 0x36: case 0x37:
        pov = m_state.m_pov[button - 0x34];
        return pov > 0 && pov < 18000 ? 0xFFFF : 0;
    case 0x38: case 0x39: case 0x3A: case 0x3B:
        pov = m_state.m_pov[button - 0x38];
        return pov > 9000 && pov < 27000 ? 0xFFFF : 0;
    case 0x3C: case 0x3D: case 0x3E: case 0x3F:
        pov = m_state.m_pov[button - 0x3C];
        return pov > 18000 && pov < 36000 ? 0xFFFF : 0;
    }
    return 0;
}

// GLOBAL: PMR 0x0080D8E8
char g_inputName[0x40];
const char* g_joyInputNames[64] = {
    "0", "1", "2", "3", "4", "5", "6", "7",
    "8", "9", "10", "11", "12", "13", "14", "15",
    "16", "17", "18", "19", "20", "21", "22", "23",
    "24", "25", "26", "27", "28", "29", "30", "31",
    "X Axis +", "Y Axis +", "Z Axis +", "Rot X Axis +", "Rot Y Axis +", "Rot Z Axis +", "Slider0 +", "Slider1 +",
    "X Axis -", "Y Axis -", "Z Axis -", "Rot X Axis -", "Rot Y Axis -", "Rot Z Axis -", "Slider0 -", "Slider1 -",
    "POV0 Up", "POV1 Up", "POV2 Up", "POV3 Up", "POV0 Right", "POV1 Right", "POV2 Right", "POV3 Right",
    "POV0 Down", "POV1 Down", "POV2 Down", "POV3 Down", "POV0 Left", "POV1 Left", "POV2 Left", "POV3 Left",
};

// FUNCTION: PMR 0x00477B30
const char* IO::JoystickDI::GetButtonDownName() const
{
    for (u32 i = 0; i < 0x40; i++)
    {
        if ((i < 0x20 || i > 0x2F) && GetButtonState(i))
        {
            strcpy(g_inputName, "Joystick Button ");
            return strcat(g_inputName, g_joyInputNames[i]);
        }
    }
    return 0;
}

struct DIEnvelope478400
{
    u32 dwSize, dwAttackLevel, dwAttackTime, dwFadeLevel, dwFadeTime;
};
struct DIEffect478400
{
    u32 dwSize, dwFlags, dwDuration, dwSamplePeriod, dwGain, dwTriggerButton, dwTriggerRepeatInterval;
    u32 cAxes;
    u32* rgdwAxes;
    int* rglDirection;
    DIEnvelope478400* lpEnvelope;
    u32 cbTypeSpecificParams;
    void* lpvTypeSpecificParams;
    u32 dwStartDelay;
};
struct IDIEffectParams
{
    virtual long __stdcall QueryInterface(const void* iid, void** out) = 0;
    virtual u32 __stdcall AddRef() = 0;
    virtual u32 __stdcall Release() = 0;
    virtual long __stdcall Initialize(void* inst, u32 ver, const void* guid) = 0;
    virtual long __stdcall GetEffectGuid(void* guid) = 0;
    virtual long __stdcall GetParameters(DIEffect478400* eff, u32 flags) = 0;
    virtual long __stdcall SetParameters(const DIEffect478400* eff, u32 flags) = 0;
};

// FUNCTION: PMR 0x004787F0
long SetConstantForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags, u32 axes, int direction,
                      int magnitude, u32 attackLevel, u32 attackTime, u32 fadeLevel, u32 fadeTime)
{
    int dir[2];
    dir[0] = direction;
    dir[1] = 0;
    int force = magnitude;
    DIEnvelope478400 env;
    env.dwSize = sizeof(env);
    env.dwAttackLevel = attackLevel;
    env.dwAttackTime = attackTime;
    env.dwFadeLevel = fadeLevel;
    env.dwFadeTime = fadeTime;
    DIEffect478400 eff;
    memset(&eff, 0, sizeof(eff));
    eff.dwStartDelay = startDelay;
    eff.dwSize = sizeof(eff);
    eff.dwFlags = flags;
    eff.cAxes = axes;
    eff.rglDirection = dir;
    eff.lpEnvelope = &env;
    eff.cbTypeSpecificParams = sizeof(force);
    eff.lpvTypeSpecificParams = &force;
    u32 set = 0x3C0;
    if (start)
        set = 0x200003C0;
    return effect->SetParameters(&eff, set);
}

struct EnumCtx478600
{
    IO::JoystickDI* m_pads;
    IDInput* m_4;
    u32 m_8;
    u32 m_found;
};

// FUNCTION: PMR 0x00478600
int __stdcall EnumJoystick_478600(const DIDeviceInstance478400* inst, EnumCtx478600* ctx)
{
    int free = -1;
    for (int i = 3; i >= 0; i--) {
        if (ctx->m_pads[i].m_17C) {
            Guid478400 g = ctx->m_pads[i].m_guid;
            if (g == inst->guidInstance) {
                ctx->m_found |= 1 << i;
                return 1;
            }
        } else
            free = i;
    }
    if (free != -1 && ctx->m_pads[free].Open(inst, free, ctx->m_8, ctx->m_4))
        ctx->m_found |= 1 << free;
    return 1;
}

struct DIPeriodic478400 { u32 dwMagnitude; int lOffset; u32 dwPhase; u32 dwPeriod; };

// FUNCTION: PMR 0x004788B0
long SetPeriodicForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags, u32 axes, int direction,
                      u32 magnitude, int offset, u32 phase, u32 period,
                      u32 attackLevel, u32 attackTime, u32 fadeLevel, u32 fadeTime)
{
    int dir[2];
    dir[0] = direction;
    dir[1] = 0;
    DIPeriodic478400 wave;
    wave.dwMagnitude = magnitude;
    wave.lOffset = offset;
    wave.dwPhase = phase;
    wave.dwPeriod = period;
    DIEnvelope478400 env;
    env.dwSize = sizeof(env);
    env.dwAttackLevel = attackLevel;
    env.dwAttackTime = attackTime;
    env.dwFadeLevel = fadeLevel;
    env.dwFadeTime = fadeTime;
    DIEffect478400 eff;
    memset(&eff, 0, sizeof(eff));
    eff.dwStartDelay = startDelay;
    eff.dwSize = sizeof(eff);
    eff.dwFlags = flags;
    eff.cAxes = axes;
    eff.rglDirection = dir;
    eff.lpEnvelope = &env;
    eff.cbTypeSpecificParams = sizeof(wave);
    eff.lpvTypeSpecificParams = &wave;
    u32 set = 0x3C0;
    if (start)
        set = 0x200003C0;
    return effect->SetParameters(&eff, set);
}

// DIDEVICEOBJECTINSTANCE (head) and DIPROPRANGE / DIPROPDWORD.
struct DIObjectInstance478400 { u32 dwSize; Guid478400 guidType; u32 dwOfs; u32 dwType; u32 dwFlags; char tszName[260]; };
struct DIPropHeader478400 { u32 dwSize, dwHeaderSize, dwObj, dwHow; };
struct DIPropRange478400 { DIPropHeader478400 diph; int lMin, lMax; };
struct DIPropDword478400 { DIPropHeader478400 diph; u32 dwData; };
// DirectInput GUIDs (dxguid.lib / dinput8.lib data, not game data).
extern "C" const Guid478400 GUID_XAxis;
void Log_45B1F0(const char* fmt, ...);

// FUNCTION: PMR 0x00477780
int __stdcall EnumAxis_477780(const DIObjectInstance478400* obj, IO::JoystickDI* pad)
{
    DIPropRange478400 range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(DIPropHeader478400);
    range.diph.dwObj = obj->dwType;
    range.diph.dwHow = 2;   // DIPH_BYID
    range.lMin = -65535;
    range.lMax = 65535;
    if (pad->m_device->SetProperty((const void*)4, &range.diph) < 0)   // DIPROP_RANGE
        return 0;
    if (obj->guidType == GUID_XAxis && pad->m_128 == 3) {
        DIPropDword478400 dz;
        dz.diph.dwSize = sizeof(dz);
        dz.diph.dwHeaderSize = sizeof(DIPropHeader478400);
        dz.diph.dwObj = obj->dwType;
        dz.diph.dwHow = 2;
        dz.dwData = 0;
        if (pad->m_device->SetProperty((const void*)5, &dz.diph) < 0)    // DIPROP_DEADZONE
            Log_45B1F0("Failed to disable X axis dead zone for device: %s\n", pad->m_productName);
    }
    if ((obj->dwFlags & 1) && pad->m_180 < 2)   // DIDOI_FFACTUATOR
        pad->m_180++;
    return 1;
}

bool IsStateOne_478AE0(IDIEffect* effect);
__declspec(noinline) long SetConstantForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags,
    u32 axes, int direction, int magnitude, u32 attackLevel, u32 attackTime, u32 fadeLevel, u32 fadeTime);

// FUNCTION: PMR 0x00477F50
bool IO::JoystickDI::FFStartConstant(u32 slot, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime,
                                u16 fadeTime, u16 attack, u16 fade)
{
    u32 delayUs = delay * 1000;
    u32 attackUs = attackTime * 1000;
    u32 fadeUs = fadeTime * 1000;
    attack = (u16)(attack * 0.15259022f);
    fade = (u16)(fade * 0.15259022f);
    u32 flags;
    force = (s16)ToEffectDirection((s16)(force * 0.30518511f), &angle, &flags);
    bool start = true;
    Effect478400* e = &m_effects[slot];
    if (IsStateOne_478AE0(e->m_effect))
        start = false;
    if (SetConstantForce((IDIEffectParams*)e->m_effect, start, delayUs, flags, m_180, angle, force,
                         attack, attackUs, fade, fadeUs) >= 0)
    {
        m_effects[slot].m_time = time;
        return true;
    }
    return false;
}

__declspec(noinline) long SetPeriodicForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags, u32 axes,
    int direction, u32 magnitude, int offset, u32 phase, u32 period,
    u32 attackLevel, u32 attackTime, u32 fadeLevel, u32 fadeTime);
__declspec(noinline) long SetConditionForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags, u32 axes,
    int direction, int offset, int posCoef, int negCoef, u32 posSat, u32 negSat, int deadBand);

// FUNCTION: PMR 0x004780A0
bool IO::JoystickDI::FFStartPeriodic(u32 slot, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade)
{
    u32 delayUs = delay * 1000;
    u32 periodUs = period * 1000;
    u32 attackUs = attackTime * 1000;
    u32 fadeUs = fadeTime * 1000;
    offset = (s16)(offset * 0.30518511f);
    attack = (u16)(attack * 0.15259022f);
    fade = (u16)(fade * 0.15259022f);
    u32 flags;
    magnitude = (u16)ToEffectDirection((u16)(magnitude * 0.15259022f), &angle, &flags);
    bool start = true;
    Effect478400* e = &m_effects[slot];
    if (IsStateOne_478AE0(e->m_effect))
        start = false;
    if (SetPeriodicForce((IDIEffectParams*)e->m_effect, start, delayUs, flags, m_180, angle, magnitude, offset,
                         phase, periodUs, attack, attackUs, fade, fadeUs) >= 0)
    {
        m_effects[slot].m_time = time;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00478230
bool IO::JoystickDI::FFStartCondition(u32 slot, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat,
                                 u16 posSat, s16 negCoef, s16 posCoef)
{
    u32 delayUs = delay * 1000;
    offset = (s16)(offset * 0.30518511f);
    deadBand = (u16)(offset * 0.15259022f);
    negSat = (u16)(negSat * 0.15259022f);
    posSat = (u16)(posSat * 0.15259022f);
    negCoef = (s16)(negCoef * 0.30518511f);
    posCoef = (s16)(posCoef * 0.30518511f);
    bool start = true;
    Effect478400* e = &m_effects[slot];
    if (IsStateOne_478AE0(e->m_effect))
        start = false;
    if (SetConditionForce((IDIEffectParams*)e->m_effect, start, delayUs, 0x12, m_180, 1, offset, posCoef, negCoef,
                          posSat, negSat, deadBand) >= 0)
    {
        m_effects[slot].m_time = time;
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00478380
bool IO::JoystickDI::FFStopEffect(u32 slot)
{
    return StopEffect_478AA0(m_effects[slot].m_effect, m_device) >= 0;
}

// FUNCTION: PMR 0x004783B0
bool IO::JoystickDI::FFIsPlaying(u32 slot) const
{
    return IsStateOne_478AE0(m_effects[slot].m_effect);
}

extern "C" const u8 c_dfDIJoystick[];      // dinput8.lib

// FUNCTION: PMR 0x00478420
bool IO::JoystickDI::Open(const DIDeviceInstance478400* inst, int slot, u32 hwnd, IDInput* di)
{
    Reset();
    if (di->CreateDevice(&inst->guidInstance, &m_device, 0) < 0)
        return false;
    if (m_device->SetDataFormat(c_dfDIJoystick) < 0)
        return false;
    if (m_device->SetCooperativeLevel(hwnd, 5) < 0)
        return false;
    switch ((u8)inst->dwDevType) {
    case 0x14: m_128 = 1; break;
    case 0x15: m_128 = 2; break;
    case 0x16: m_128 = 3; break;
    case 0x17: m_128 = 4; break;
    }
    strcpy(m_productName, inst->tszProductName);
    m_4 = slot;
    m_guid = inst->guidInstance;
    m_17C = true;
    DIPropDword478400 prop;
    prop.diph.dwSize = sizeof(prop);
    prop.diph.dwHeaderSize = sizeof(DIPropHeader478400);
    prop.diph.dwObj = 0;
    prop.diph.dwHow = 0;
    prop.dwData = 2000;
    if (m_device->SetProperty((const void*)5, &prop.diph) < 0)    // DIPROP_DEADZONE
        Log_45B1F0("Failed to set dead zone for device: %s\n", m_productName);
#if defined(_MSC_VER)
    if (m_device->EnumObjects(EnumAxis_477780, this, 3) < 0)
#else
    if (m_device->EnumObjects((void*)EnumAxis_477780, this, 3) < 0)
#endif
        return false;
    if (m_180 != 0) {
        while (m_device->Acquire() < 0)
            ;
        m_device->SendForceFeedbackCommand(1);      // DISFFC_RESET
        m_device->SendForceFeedbackCommand(0x10);   // DISFFC_SETACTUATORSON
        prop.diph.dwSize = sizeof(prop);
        prop.diph.dwHeaderSize = sizeof(DIPropHeader478400);
        prop.diph.dwObj = 0;
        prop.diph.dwHow = 0;
        prop.dwData = 0;
        m_device->SetProperty((const void*)9, &prop.diph);              // DIPROP_AUTOCENTER off
        m_17D = 1;
        m_17E = 1;
    }
    return true;
}

// Effect type parameter blocks (DICONSTANTFORCE, DIPERIODIC, DICONDITION).
struct DIConstant478B10 { int lMagnitude; };
struct DICondition478B10 { int lOffset, lPositiveCoefficient, lNegativeCoefficient; u32 dwPositiveSaturation, dwNegativeSaturation; int lDeadBand; };
extern "C" const Guid478400 GUID_ConstantForce;
extern "C" const Guid478400 GUID_Sine;
extern "C" const Guid478400 GUID_Square;
extern "C" const Guid478400 GUID_Triangle;
extern "C" const Guid478400 GUID_SawtoothUp;
extern "C" const Guid478400 GUID_SawtoothDown;
extern "C" const Guid478400 GUID_Spring;
extern "C" const Guid478400 GUID_Damper;

// FUNCTION: PMR 0x00478B10
long CreateEffect_478B10(IDIEffect** out, IDIDevice** device, u32 flags, u32 samplePeriod, u32 gain,
                         u32 trigger, u32 triggerRepeat, u32 axes, u32 axis0, u32 axis1, const Guid478400* guid)
{
    if (*out)
        ReleaseEffect_478AC0(*out, *device);
    u32 axisIds[2];
    axisIds[0] = axis0;
    axisIds[1] = axis1;
    u32 size = 0;
    int dir[2];
    dir[0] = 0;
    dir[1] = 0;
    void* params = 0;
    DIConstant478B10 constant;
    DIPeriodic478400 periodic;
    DICondition478B10 cond[2];
    if (*guid == GUID_ConstantForce) {
        constant.lMagnitude = 0;
        params = &constant;
        size = sizeof(constant);
    } else if (*guid == GUID_Sine || *guid == GUID_Square || *guid == GUID_Triangle
               || *guid == GUID_SawtoothUp || *guid == GUID_SawtoothDown) {
        params = &periodic;
        periodic.dwMagnitude = 0;
        periodic.lOffset = 0;
        periodic.dwPhase = 0;
        periodic.dwPeriod = 0;
        size = sizeof(periodic);
    } else if (*guid == GUID_Spring || *guid == GUID_Damper) {
        cond[0].lOffset = 0;
        cond[0].lPositiveCoefficient = 0;
        cond[0].lNegativeCoefficient = 0;
        cond[0].dwPositiveSaturation = 0;
        cond[0].dwNegativeSaturation = 0;
        cond[0].lDeadBand = 0;
        cond[1].lOffset = 0;
        cond[1].lPositiveCoefficient = 0;
        cond[1].lNegativeCoefficient = 0;
        cond[1].dwPositiveSaturation = 0;
        cond[1].dwNegativeSaturation = 0;
        cond[1].lDeadBand = 0;
        params = cond;
        size = axes * sizeof(DICondition478B10);
    }
    DIEffect478400 eff;
    memset(&eff, 0, sizeof(eff));
    eff.dwSize = sizeof(eff);
    eff.dwFlags = flags;
    eff.dwDuration = 0xFFFFFFFF;
    eff.dwSamplePeriod = samplePeriod;
    eff.dwGain = gain;
    eff.dwTriggerButton = trigger;
    eff.dwTriggerRepeatInterval = triggerRepeat;
    eff.cAxes = axes;
    eff.rgdwAxes = axisIds;
    eff.rglDirection = dir;
    eff.lpEnvelope = 0;
    eff.cbTypeSpecificParams = size;
    eff.lpvTypeSpecificParams = params;
    eff.dwStartDelay = 0;
    return (*device)->CreateEffect(guid, &eff, out, 0);
}

// FUNCTION: PMR 0x004789A0
long SetConditionForce(IDIEffectParams* effect, bool start, u32 startDelay, u32 flags, u32 axes, int direction,
                       int offset, int posCoef, int negCoef, u32 posSat, u32 negSat, int deadBand)
{
    int dir[2];
    dir[0] = direction;
    dir[1] = 0;
    DICondition478B10 cond[2] = {
        { offset, posCoef, negCoef, posSat, negSat, deadBand },
        { offset, posCoef, negCoef, posSat, negSat, deadBand }
    };
    DIEffect478400 eff;
    memset(&eff, 0, sizeof(eff));
    eff.dwSize = sizeof(eff);
    eff.dwFlags = flags;
    eff.cAxes = axes;
    eff.rglDirection = dir;
    eff.cbTypeSpecificParams = axes * sizeof(DICondition478B10);
    eff.lpvTypeSpecificParams = cond;
    eff.dwStartDelay = startDelay;
    u32 set = 0x340;
    if (start)
        set = 0x20000340;
    return effect->SetParameters(&eff, set);
}
