#include "pmr/types.h"
#include "pmr/InputSet.h"
#include "pmr/Singleton.h"

namespace IO { class InputManager : public Singleton<InputManager>
{
public:
    InputManager(InputSet* sets, unsigned int count);
    virtual ~InputManager() {}
    virtual bool Create_() = 0;
    virtual void Heartbeat();
    u32 GetDeviceType(int item, int slot);
    int ConnectedSeqInputSets();
    bool HasAnyDevice(int item);
    void SetButtonMap(int item, unsigned int slot, const ButtonMap* map);
    void SetAxisTable(int item, unsigned int slot, const u16* table, u16 count);
    int GetButtonState(int item, u32 key);
    u16 GetButtonValue(int item, u32 key);
    bool AnyButtonDown(int item);
    void FFEnable(int item, bool enable);
    void FFPause(int item, bool pause);
    int FFCreateEffect(int item, FF::EffectType type);
    int FFDestroyEffect(int item, u32 a);
    bool FFStartConstant(int item, u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime,
                         u16 fadeTime, u16 attack, u16 fade);
    bool FFStartPeriodic(int item, u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period,
                         u16 phase, s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade);
    bool FFStartCondition(int item, u32 effect, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat,
                          u16 posSat, s16 negCoef, s16 posCoef);
    bool FFStopEffect(int item, u32 a);
    bool FFIsPlaying(int item, u32 a);

    u32 m_count;
    int m_size;
    InputSet* m_items;
    void (*m_10)(int item, u32 slot);
    void (*m_14)(int item, u32 slot);
}; }

// FUNCTION: PMR 0x004761F0 // PSP: IO::InputManager::InputManager(IO::InputSet*, unsigned int)
// FUNCTION: PMR 0x00476220 sym=??_GInputManager@IO@@UAEPAXI@Z
// FUNCTION: PMR 0x00476240 sym=??1InputManager@IO@@UAE@XZ // PSP: IO::InputManager::~InputManager()
IO::InputManager::InputManager(InputSet* sets, unsigned int count)
{
    m_items = sets;
    m_size = count;
    m_10 = 0;
    m_14 = 0;
    m_count = m_size;
}

// FUNCTION: PMR 0x00475C70 // PSP: IO::InputManager::GetDeviceType(IO::InputSetID, unsigned int) const
u32 IO::InputManager::GetDeviceType(int item, int slot)
{
    if (item < 0 || item >= m_size)
        return 0;
    return m_items[item].GetDeviceType(slot);
}

// FUNCTION: PMR 0x00475CA0 // PSP: IO::InputManager::ConnectedSeqInputSets() const
int IO::InputManager::ConnectedSeqInputSets()
{
    int n = 0;
    for (u32 i = 0; i < m_size; i++)
    {
        if (!m_items[i].HasAnyDevice())
            break;
        n++;
    }
    return n;
}

// FUNCTION: PMR 0x00475CE0 // PSP: IO::InputManager::HasAnyDevice(IO::InputSetID) const
bool IO::InputManager::HasAnyDevice(int item)
{
    if (item >= 0 && item < m_size)
        return m_items[item].HasAnyDevice();
    if (item == -1)
    {
        for (u32 i = 0; i < m_size; i++)
        {
            if (m_items[i].HasAnyDevice())
                return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x00475D40 // PSP: IO::InputManager::SetButtonMap(IO::InputSetID, unsigned int, const IO::ButtonMap*)
void IO::InputManager::SetButtonMap(int item, unsigned int slot, const ButtonMap* map)
{
    m_items[item].SetButtonMap(slot, map);
}

// FUNCTION: PMR 0x00475D70 // PSP: IO::InputManager::SetAxisTable(IO::InputSetID, unsigned int, const unsigned short*, unsigned short)
void IO::InputManager::SetAxisTable(int item, unsigned int slot, const u16* table, u16 count)
{
    m_items[item].SetAxisTable(slot, table, count);
}

// FUNCTION: PMR 0x00475DA0 // PSP: IO::InputManager::Heartbeat()
void IO::InputManager::Heartbeat()
{
    for (u32 i = 0; i < m_count; i++)
        m_items[i].Heartbeat();
}

// FUNCTION: PMR 0x00475DD0 // PSP: IO::InputManager::GetButtonState(IO::InputSetID, int) const
int IO::InputManager::GetButtonState(int item, u32 key)
{
    if (item >= 0 && item < m_size)
        return m_items[item].GetButtonState(key);
    if (item == -1)
    {
        int best = 0;
        for (u32 i = 0; i < m_size; i++)
        {
            int v = m_items[i].GetButtonState(key);
            if (best < v)
                best = v;
        }
        return best;
    }
    return 0;
}

// FUNCTION: PMR 0x00475E50 // PSP: IO::InputManager::GetButtonValue(IO::InputSetID, int) const (auto pair Thing_Looker::GetButtonValue is its PSP caller)
u16 IO::InputManager::GetButtonValue(int item, u32 key)
{
    if (item >= 0 && item < m_size)
        return m_items[item].GetButtonValue(key);
    if (item == -1)
    {
        u16 best = 0;
        for (u32 i = 0; i < m_size; i++)
        {
            u16 v = m_items[i].GetButtonValue(key);
            if (best < v)
                best = v;
        }
        return best;
    }
    return 0;
}

// FUNCTION: PMR 0x00475ED0 // PSP: IO::InputManager::AnyButtonDown(IO::InputSetID) const
bool IO::InputManager::AnyButtonDown(int item)
{
    if (item >= 0 && item < m_size)
        return m_items[item].AnyButtonDown();
    if (item == -1)
    {
        for (u32 i = 0; i < m_size; i++)
        {
            if (m_items[i].AnyButtonDown())
                return true;
        }
    }
    return false;
}

// FUNCTION: PMR 0x00475F30 // PSP: IO::InputManager::FFEnable(IO::InputSetID, bool)
void IO::InputManager::FFEnable(int item, bool a)
{
    if (item >= 0 && item < m_size)
    {
        m_items[item].FFEnable(a);
        return;
    }
    if (item == -1)
    {
        for (u32 i = 0; i < m_size; i++)
            m_items[i].FFEnable(a);
    }
}

// FUNCTION: PMR 0x00475F90 // PSP: IO::InputManager::FFPause(IO::InputSetID, bool)
void IO::InputManager::FFPause(int item, bool a)
{
    if (item >= 0 && item < m_size)
    {
        m_items[item].FFPause(a);
        return;
    }
    if (item == -1)
    {
        for (u32 i = 0; i < m_size; i++)
            m_items[i].FFPause(a);
    }
}

// FUNCTION: PMR 0x00476000 // PSP: IO::InputManager::FFCreateEffect(IO::InputSetID, IO::FF::EffectType)
int IO::InputManager::FFCreateEffect(int item, FF::EffectType a)
{
    if (item < 0 || item >= m_size)
        return -1;
    return m_items[item].FFCreateEffect(a);
}

// FUNCTION: PMR 0x00476030 // PSP: IO::InputManager::FFDestroyEffect(IO::InputSetID, unsigned int)
int IO::InputManager::FFDestroyEffect(int item, u32 a)
{
    if (item < 0 || item >= m_size)
        return -1;
    return m_items[item].FFDestroyEffect(a);
}

// FUNCTION: PMR 0x00476060 // PSP: IO::InputManager::FFStartConstant(IO::InputSetID, unsigned int, unsigned short, unsigned short, short, short, unsigned short, unsigned short, unsigned short, unsigned short)
bool IO::InputManager::FFStartConstant(int item, u32 a, u16 b, u16 c, s16 d, s16 e, u16 f, u16 g, u16 h, u16 i)
{
    if (item < 0 || item >= m_size)
        return false;
    return m_items[item].FFStartConstant(a, b, c, d, e, f, g, h, i);
}

// FUNCTION: PMR 0x004760C0 // PSP: IO::InputManager::FFStartPeriodic(IO::InputSetID, unsigned int, unsigned short, unsigned short, unsigned short, short, unsigned short, unsigned short, short, unsigned short, unsigned short, unsigned short, unsigned short) (auto pair swapped with 0x00476130; 13 params)
bool IO::InputManager::FFStartPeriodic(int item, u32 a, u16 b, u16 c, u16 d, s16 e, u16 f, u16 g, s16 h,
                                       u16 i, u16 j, u16 k, u16 l)
{
    if (item < 0 || item >= m_size)
        return false;
    return m_items[item].FFStartPeriodic(a, b, c, d, e, f, g, h, i, j, k, l);
}

// FUNCTION: PMR 0x00476130 // PSP: IO::InputManager::FFStartCondition(IO::InputSetID, unsigned int, unsigned short, unsigned short, short, unsigned short, unsigned short, unsigned short, short, short) (auto pair swapped with 0x004760C0; 10 params)
bool IO::InputManager::FFStartCondition(int item, u32 a, u16 b, u16 c, s16 d, u16 e, u16 f, u16 g, s16 h, s16 i)
{
    if (item < 0 || item >= m_size)
        return false;
    return m_items[item].FFStartCondition(a, b, c, d, e, f, g, h, i);
}

// FUNCTION: PMR 0x00476190 // PSP: IO::InputManager::FFStopEffect(IO::InputSetID, unsigned int)
bool IO::InputManager::FFStopEffect(int item, u32 a)
{
    if (item < 0 || item >= m_size)
        return false;
    return m_items[item].FFStopEffect(a);
}

// FUNCTION: PMR 0x004761C0 // PSP: IO::InputManager::FFIsPlaying(IO::InputSetID, unsigned int) const
bool IO::InputManager::FFIsPlaying(int item, u32 a)
{
    if (item < 0 || item >= m_size)
        return false;
    return m_items[item].FFIsPlaying(a);
}
