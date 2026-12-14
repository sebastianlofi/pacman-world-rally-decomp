#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/ForceFeedbackModel.h"

namespace IO { class InputManager
{
public:
    int FFCreateEffect(int owner, int type);
    int FFDestroyEffect(int owner, int handle);
    bool FFStartConstant(int owner, int handle, int a, int b, s16 x, s16 y, int c, int d, int e, int f);
#if defined(_MSC_VER)
    bool FFStartPeriodic(int owner, int handle, u16 a, int b, u16 v, int c, u16 d, int e, int f, int g, int h, int i, int j);
#else
    bool FFStartPeriodic(int item, u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period,
                         u16 phase, s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
#endif
    bool FFStartCondition(int owner, int handle, u16 a, int b, u16 c, int d, u16 e, u16 f, u16 g, u16 h);
    bool FFStopEffect(int owner, int handle);
    bool FFIsPlaying(int owner, int handle);
    void FFPause(int owner, bool pause);
}; }

class C4A0EE0 { public: u32 m_0; s16 m_4; s16 m_6; s16 m_8; int Equals(s16 a, s16 b, s16 c); };
// FUNCTION: PMR 0x004A0EE0
int C4A0EE0::Equals(s16 a, s16 b, s16 c)
{
    if (a == m_4 && b == m_6 && c == m_8)
        return 1;
    return 0;
}

class C4A0F10 { public: u32 m_0; int m_4; s16 m_8; s16 m_a; int Equals(int a, s16 b, s16 c); };
// FUNCTION: PMR 0x004A0F10
int C4A0F10::Equals(int a, s16 b, s16 c)
{
    if (a == m_4 && b == m_8 && c == m_a)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x004A0F40 // PSP: DrivingFFModel::DrivingFFModel(IO::InputSetID)
DrivingFFModel::DrivingFFModel(int inputSetID) : ForceFeedbackModel(inputSetID)
{
    m_spring.m_handle = -1;
    m_constant = -1;
    m_damper = -1;
    m_side = -1;
    m_front = -1;
    m_dirtRoad = -1;
    m_bumpyRoad = -1;
    m_slipperyRoad = -1;
    m_surface.m_handle = -1;
    m_slipperyDamper = false;
    m_slipperySpring = false;
    m_airborne = false;
    m_airborneSpring = false;
    m_airborneConstant = false;
    m_airborneDamper = false;
    m_airborneDirtRoad = false;
    m_airborneBumpyRoad = false;
    m_airborneSlippery = false;
    m_airborneSurface = false;
}

// FUNCTION: PMR 0x004A0FA0 // PSP: DrivingFFModel::GetEffectID(unsigned int)
int DrivingFFModel::GetEffectID(int what)
{
    switch (what) {
    case 1: return m_spring.m_handle;
    case 3: return m_damper;
    case 2: return m_constant;
    case 5: return m_side;
    case 4: return m_front;
    case 6: return m_dirtRoad;
    case 7: return m_bumpyRoad;
    case 8: return m_slipperyRoad;
    case 9: return m_surface.m_handle;
    }
    return -1;
}

// FUNCTION: PMR 0x004A1020 // PSP: DrivingFFModel::SlipperyRoad_WasPlaying(unsigned int)
bool DrivingFFModel::SlipperyRoad_WasPlaying(int what)
{
    switch (what) {
    case 1: return m_slipperySpring;
    case 3: return m_slipperyDamper;
    }
    return false;
}

// FUNCTION: PMR 0x004A1040 // PSP: DrivingFFModel::SlipperyRoad_WasPlaying(unsigned int, bool)
void DrivingFFModel::SlipperyRoad_WasPlaying(int what, bool v)
{
    switch (what) {
    case 1: m_slipperySpring = v; break;
    case 3: m_slipperyDamper = v; break;
    }
}

// FUNCTION: PMR 0x004A1070 // PSP: DrivingFFModel::Airborne_WasPlaying(unsigned int)
bool DrivingFFModel::Airborne_WasPlaying(int what)
{
    switch (what) {
    case 1: return m_airborneSpring;
    case 3: return m_airborneDamper;
    case 2: return m_airborneConstant;
    case 6: return m_airborneDirtRoad;
    case 7: return m_airborneBumpyRoad;
    case 8: return m_airborneSlippery;
    case 9: return m_airborneSurface;
    }
    return false;
}

// FUNCTION: PMR 0x004A10E0 // PSP: DrivingFFModel::Airborne_WasPlaying(unsigned int, bool)
void DrivingFFModel::Airborne_WasPlaying(int what, bool v)
{
    switch (what) {
    case 1: m_airborneSpring = v; break;
    case 3: m_airborneDamper = v; break;
    case 2: m_airborneConstant = v; break;
    case 6: m_airborneDirtRoad = v; break;
    case 7: m_airborneBumpyRoad = v; break;
    case 8: m_airborneSlippery = v; break;
    case 9: m_airborneSurface = v; break;
    }
}

// FUNCTION: PMR 0x004A1160 // PSP: DrivingFFModel::StartAirborne()
void DrivingFFModel::StartAirborne()
{
    if (!m_airborne) {
        m_airborne = true;
        m_airborneConstant = StopEffect(2);
        m_airborneDirtRoad = StopEffect(6);
        m_airborneBumpyRoad = StopEffect(7);
        if (IsPlaying(8)) {
            m_airborneSpring = m_slipperySpring;
            m_airborneDamper = m_slipperyDamper;
            m_slipperySpring = false;
            m_slipperyDamper = false;
            m_airborneSlippery = StopEffect(8);
        } else {
            m_airborneSpring = StopEffect(1);
            m_airborneDamper = StopEffect(3);
            m_airborneSlippery = false;
        }
        m_airborneSurface = StopEffect(9);
    }
}

// FUNCTION: PMR 0x004A1200 // PSP: DrivingFFModel::PauseAllEffects(bool)
void DrivingFFModel::PauseAllEffects(bool pause)
{
    Singleton<IO::InputManager>::pSingleton->FFPause(m_inputSetID, pause);
}

// FUNCTION: PMR 0x004A1220 // PSP: DrivingFFModel::StopEffect(unsigned int)
bool DrivingFFModel::StopEffect(int what)
{
    switch (what)
    {
    case 1:
    case 3:
        if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, GetEffectID(what)))
            return Singleton<IO::InputManager>::pSingleton->FFStopEffect(m_inputSetID, GetEffectID(what));
        if (IsPlaying(8))
        {
            if (SlipperyRoad_WasPlaying(what))
            {
                SlipperyRoad_WasPlaying(what, false);
                return true;
            }
        }
        else if (IsPlaying(10) && Airborne_WasPlaying(what))
        {
            Airborne_WasPlaying(what, false);
            return true;
        }
        break;
    case 2:
    case 6:
    case 7:
    case 9:
        if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, GetEffectID(what)))
            return Singleton<IO::InputManager>::pSingleton->FFStopEffect(m_inputSetID, GetEffectID(what));
        if (IsPlaying(10) && Airborne_WasPlaying(what))
        {
            Airborne_WasPlaying(what, false);
            return true;
        }
        break;
    case 8:
        if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, GetEffectID(what)))
        {
            if (Singleton<IO::InputManager>::pSingleton->FFStopEffect(m_inputSetID, GetEffectID(what)))
            {
                if (m_slipperyDamper)
                {
                    StartDamper(m_damperValue);
                    m_slipperyDamper = false;
                }
                if (m_slipperySpring)
                {
                    StartSpring(m_spring.m_a, m_spring.m_b, m_spring.m_c);
                    m_slipperySpring = false;
                }
                return true;
            }
        }
        else if (IsPlaying(10) && Airborne_WasPlaying(what))
        {
            Airborne_WasPlaying(what, false);
            return true;
        }
        break;
    case 10:
        if (IsPlaying(10))
        {
            m_airborne = false;
            if (m_airborneConstant)
            {
                StartConstant(m_constantForce, m_constantAngle);
                m_airborneConstant = false;
            }
            if (m_airborneDirtRoad)
            {
                StartDirtRoad(m_dirtRoadValue);
                m_airborneDirtRoad = false;
            }
            if (m_airborneBumpyRoad)
            {
                StartBumpyRoad(m_bumpyRoadValue);
                m_airborneBumpyRoad = false;
            }
            if (m_airborneSlippery)
            {
                StartSlipperyRoad(m_slipperyRoadValue);
                m_airborneSlippery = false;
                m_slipperySpring = m_airborneSpring;
                m_slipperyDamper = m_airborneDamper;
                m_airborneSpring = false;
                m_airborneDamper = false;
            }
            else
            {
                if (m_airborneSpring)
                {
                    StartSpring(m_spring.m_a, m_spring.m_b, m_spring.m_c);
                    m_airborneSpring = false;
                }
                if (m_airborneDamper)
                {
                    StartDamper(m_damperValue);
                    m_airborneDamper = false;
                }
            }
            if (m_airborneSurface)
            {
                StartSurface(m_surface.m_type, m_surface.m_a, m_surface.m_b);
                m_airborneSurface = false;
            }
            return true;
        }
        break;
    default:
        return ForceFeedbackModel::StopEffect(what);
    }
    return false;
}

// FUNCTION: PMR 0x004A14A0 // PSP: DrivingFFModel::IsPlaying(unsigned int)
bool DrivingFFModel::IsPlaying(int what)
{
    switch (what) {
    case 1:
        if (m_spring.m_handle != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_spring.m_handle); return false;
    case 2:
        if (m_constant != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_constant); return false;
    case 3:
        if (m_damper != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_damper); return false;
    case 5:
        if (m_side != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_side); return false;
    case 4:
        if (m_front != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_front); return false;
    case 6:
        if (m_dirtRoad != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_dirtRoad); return false;
    case 7:
        if (m_bumpyRoad != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_bumpyRoad); return false;
    case 8:
        if (m_slipperyRoad != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_slipperyRoad); return false;
    case 9:
        if (m_surface.m_handle != -1) return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_surface.m_handle); return false;
    case 10:
        return m_airborne;
    }
    return ForceFeedbackModel::IsPlaying(what);
}

// FUNCTION: PMR 0x004A15D0 // PSP: DrivingFFModel::StartSpring(short, unsigned short, short)
void DrivingFFModel::StartSpring(s16 x, u16 y, s16 z)
{
    if (m_airborne) {
        m_airborneSpring = true;
        m_spring.m_a = x;
        m_spring.m_b = y;
        m_spring.m_c = z;
        return;
    }
    if (IsPlaying(8)) {
        m_slipperySpring = true;
        m_spring.m_a = x;
        m_spring.m_b = y;
        m_spring.m_c = z;
        return;
    }
    if (m_spring.m_handle == -1) {
        m_spring.m_handle = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 6);
        if (m_spring.m_handle == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_spring.m_handle)) {
        if (m_spring.IsSame(x, y, z))
            return;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartCondition(m_inputSetID, m_spring.m_handle, 0xFFFF, 0, x, 0, y, y, z, z)) {
        m_spring.m_a = x;
        m_spring.m_b = y;
        m_spring.m_c = z;
    }
}

// FUNCTION: PMR 0x004A16D0 // PSP: DrivingFFModel::StartConstant(short, short)
void DrivingFFModel::StartConstant(s16 x, s16 y)
{
    if (m_airborne) {
        m_airborneConstant = true;
        m_constantForce = x;
        m_constantAngle = y;
        return;
    }
    if (m_constant == -1) {
        m_constant = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 0);
        if (m_constant == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_constant)) {
        if (x == m_constantForce && y == m_constantAngle)
            return;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartConstant(m_inputSetID, m_constant, 0xFFFF, 0, x, y, 0, 0, 0, 0)) {
        m_constantForce = x;
        m_constantAngle = y;
    }
}

// FUNCTION: PMR 0x004A1770 // PSP: DrivingFFModel::StartDamper(short)
void DrivingFFModel::StartDamper(s16 v)
{
    if (m_airborne) {
        m_airborneDamper = true;
        m_damperValue = v;
        return;
    }
    if (IsPlaying(8)) {
        m_slipperyDamper = true;
        m_damperValue = v;
        return;
    }
    if (m_damper == -1) {
        m_damper = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 7);
        if (m_damper == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_damper) && v == m_damperValue)
        return;
    if (Singleton<IO::InputManager>::pSingleton->FFStartCondition(m_inputSetID, m_damper, 0xFFFF, 0, 0, 0, 0xFFFF, 0xFFFF, v, v))
        m_damperValue = v;
}

// FUNCTION: PMR 0x004A1820 // PSP: DrivingFFModel::SideCollision(short)
void DrivingFFModel::SideCollision(s16 d)
{
    if (m_side == -1) {
        m_side = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 0);
        if (m_side == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_side)) {
        if (m_sideForce + d > 0x7FFF)
            d = 0x7FFF;
        else if (m_sideForce + d < -0x8000)
            d = -0x8000;
        else
            d += m_sideForce;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartConstant(m_inputSetID, m_side, 0x96, 0, d, 0x10E, 0, 0, 0, 0))
        m_sideForce = d;
}

// FUNCTION: PMR 0x004A18D0 // PSP: DrivingFFModel::FrontCollision(unsigned short)
void DrivingFFModel::FrontCollision(u16 d)
{
    if (m_front == -1) {
        m_front = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 2);
        if (m_front == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_front)) {
        if (d + m_frontForce > 0xFFFF)
            d = 0xFFFF;
        else
            d += m_frontForce;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(m_inputSetID, m_front, 0x96, 0, d, 0x5A, 0x4B, 0, 0, 0, 0x14, 0, 0))
        m_frontForce = d;
}

// FUNCTION: PMR 0x004A1970 // PSP: DrivingFFModel::StartDirtRoad(unsigned short)
void DrivingFFModel::StartDirtRoad(u16 v)
{
    if (m_airborne) {
        m_airborneDirtRoad = true;
        m_dirtRoadValue = v;
        return;
    }
    if (m_dirtRoad == -1) {
        m_dirtRoad = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 1);
        if (m_dirtRoad == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_dirtRoad) && v == m_dirtRoadValue)
        return;
    if (Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(m_inputSetID, m_dirtRoad, 0xFFFF, 0, v, 0x5A, 0x41, 0, 0, 0, 0, 0, 0))
        m_dirtRoadValue = v;
}

// FUNCTION: PMR 0x004A1A10 // PSP: DrivingFFModel::StartBumpyRoad(unsigned short)
void DrivingFFModel::StartBumpyRoad(u16 v)
{
    if (m_airborne) {
        m_airborneBumpyRoad = true;
        m_bumpyRoadValue = v;
        return;
    }
    if (m_bumpyRoad == -1) {
        m_bumpyRoad = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 2);
        if (m_bumpyRoad == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_bumpyRoad) && v == m_bumpyRoadValue)
        return;
    if (Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(m_inputSetID, m_bumpyRoad, 0xFFFF, 0, v, 0x5A, 0x64, 0, 0, 0, 0, 0, 0))
        m_bumpyRoadValue = v;
}

// FUNCTION: PMR 0x004A1AB0 // PSP: DrivingFFModel::StartSlipperyRoad(unsigned short)
void DrivingFFModel::StartSlipperyRoad(u16 v)
{
    if (m_airborne) {
        m_airborneSlippery = true;
        m_slipperyRoadValue = v;
        return;
    }
    if (m_slipperyRoad == -1) {
        m_slipperyRoad = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, 7);
        if (m_slipperyRoad == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_slipperyRoad) && v == m_slipperyRoadValue)
        return;
    u16 x = (u16)(int)(v * -0.500007629f);
    if (Singleton<IO::InputManager>::pSingleton->FFStartCondition(m_inputSetID, m_slipperyRoad, 0xFFFF, 0, 0, 0, 0xFFFF, 0xFFFF, x, x)) {
        m_slipperyRoadValue = v;
        if (IsPlaying(3)) {
            StopEffect(3);
            m_slipperyDamper = true;
        }
        if (IsPlaying(1)) {
            StopEffect(1);
            m_slipperySpring = true;
        }
    }
}

// FUNCTION: PMR 0x004A1B90 // PSP: DrivingFFModel::StartSurface(ForceFeedbackModel::PeriodicType, unsigned short, unsigned short)
void DrivingFFModel::StartSurface(int type, u16 a, u16 b)
{
    if (m_airborne) {
        m_airborneDirtRoad = true;
        m_surface.m_type = type;
        m_surface.m_a = a;
        m_surface.m_b = b;
        return;
    }
    int effect;
    switch (type) {
    case 0: effect = 1; break;
    case 1: effect = 2; break;
    case 2: effect = 3; break;
    case 3: effect = 4; break;
    case 4: effect = 5; break;
    default: return;
    }
    if (a == 0) {
        StopEffect(9);
        return;
    }
    if (m_surface.m_handle == -1) {
        m_surface.m_handle = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, effect);
        if (m_surface.m_handle == -1)
            return;
    } else if (m_surface.m_type != type) {
        if (!Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(m_inputSetID, m_surface.m_handle))
            return;
        m_surface.m_handle = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, effect);
        if (m_surface.m_handle == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_surface.m_handle)) {
        if (m_surface.IsSame(type, a, b))
            return;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(m_inputSetID, m_surface.m_handle, 0xFFFF, 0, a, 0, b, 0, 0, 0, 0, 0, 0)) {
        m_surface.m_type = type;
        m_surface.m_a = a;
        m_surface.m_b = b;
    }
}
