#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/ForceFeedbackModel.h"

namespace IO { class InputManager
{
public:
    int FFCreateEffect(int owner, int type);
    int FFDestroyEffect(int owner, int handle);
#if defined(_MSC_VER)
    bool FFStartPeriodic(int owner, int handle, u16 a, int b, u16 v, int c, u16 d, int e, int f, int g, int h, int i, int j);
#else
    bool FFStartPeriodic(int item, u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period,
                         u16 phase, s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
#endif
    bool FFStopEffect(int owner, int handle);
    bool FFIsPlaying(int owner, int handle);
}; }

class C4A46A0 { public: u32 m_0; int m_4; s16 m_8; s16 m_a; s16 m_c; int Equals(int a, s16 b, s16 c, s16 d); };
// FUNCTION: PMR 0x004A46A0
int C4A46A0::Equals(int a, s16 b, s16 c, s16 d)
{
    if (a == m_4 && b == m_8 && c == m_a && d == m_c)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x004A46E0 // PSP: ForceFeedbackModel::ForceFeedbackModel(IO::InputSetID)
ForceFeedbackModel::ForceFeedbackModel(int inputSetID) : m_inputSetID(inputSetID)
{
    m_periodic.m_handle = -1;
}

// FUNCTION: PMR 0x004A4700 // PSP: ForceFeedbackModel::IsPlaying(unsigned int)
bool ForceFeedbackModel::IsPlaying(int what)
{
    if (what == 0 && m_periodic.m_handle != -1)
        return Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_periodic.m_handle);
    return false;
}

// FUNCTION: PMR 0x004A4730 // PSP: ForceFeedbackModel::StopEffect(unsigned int)
bool ForceFeedbackModel::StopEffect(int what)
{
    if (what == 0 && IsPlaying(0))
        return Singleton<IO::InputManager>::pSingleton->FFStopEffect(m_inputSetID, m_periodic.m_handle);
    return false;
}

// FUNCTION: PMR 0x004A4770 // PSP: ForceFeedbackModel::StartPeriodic(ForceFeedbackModel::PeriodicType, unsigned short, unsigned short, unsigned short)
void ForceFeedbackModel::StartPeriodic(int type, u16 a, u16 b, u16 c)
{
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
        StopEffect(0);
        return;
    }
    if (m_periodic.m_handle == -1) {
        m_periodic.m_handle = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, effect);
        if (m_periodic.m_handle == -1)
            return;
    } else if (m_periodic.m_type != type) {
        if (!Singleton<IO::InputManager>::pSingleton->FFDestroyEffect(m_inputSetID, m_periodic.m_handle))
            return;
        m_periodic.m_handle = Singleton<IO::InputManager>::pSingleton->FFCreateEffect(m_inputSetID, effect);
        if (m_periodic.m_handle == -1)
            return;
    } else if (Singleton<IO::InputManager>::pSingleton->FFIsPlaying(m_inputSetID, m_periodic.m_handle)) {
        if (m_periodic.IsSame(type, a, b, c))
            return;
    }
    if (Singleton<IO::InputManager>::pSingleton->FFStartPeriodic(m_inputSetID, m_periodic.m_handle, c, 0, a, 0x5A, b, 0, 0, 0, 0, 0, 0)) {
        m_periodic.m_type = type;
        m_periodic.m_a = a;
        m_periodic.m_b = b;
        m_periodic.m_c = c;
    }
}
