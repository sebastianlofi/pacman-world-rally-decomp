#include "pmr/types.h"
#include "pmr/InputSet.h"

// FUNCTION: PMR 0x00477040 // PSP: IO::InputSet::InputSet()
// FUNCTION: PMR 0x00477110 sym=??_GInputSet@IO@@UAEPAXI@Z
IO::InputSet::InputSet()
{
    for (u32 i = 0; i < 8; i++)
    {
        m_devices[i].m_buttonMap = 0;
        m_devices[i].m_device = 0;
        for (u32 k = 0; k < 15; k++)
            m_devices[i].m_effects[k] = -1;
    }
    m_buttonCount = 0;
    m_ffEnabled = true;
    m_ffPaused = false;
    for (u32 k = 0; k < 15; k++)
        m_effects[k] = (u32)-1;
}

// FUNCTION: PMR 0x004769F0 // PSP: IO::InputSet::~InputSet()
IO::InputSet::~InputSet()
{
}

// FUNCTION: PMR 0x00476A00 // PSP: IO::InputSet::HasAnyDevice() const
bool IO::InputSet::HasAnyDevice() const
{
    for (u32 i = 0; i < 8; i++)
        if (m_devices[i].m_device)
            return true;
    return false;
}

// FUNCTION: PMR 0x00476A20 // PSP: IO::InputSet::AddDevice(IO::InputDevice&)
int IO::InputSet::AddDevice(InputDevice& device)
{
    for (u32 i = 0; i < 8; i++)
    {
        if (!m_devices[i].m_device)
        {
            m_devices[i].m_device = &device;
            m_devices[i].m_buttonMap = 0;
            if (!m_ffEnabled)
                device.FFEnable(false);
            if (m_ffPaused)
                device.FFPause(true);
            for (int k = 0; k < 15; k++)
            {
                if (m_effects[k] != (u32)-1)
                    m_devices[i].m_effects[k] = m_devices[i].m_device->FFCreateEffect((FF::EffectType)m_effects[k]);
                else
                    m_devices[i].m_effects[k] = -1;
            }
            return i;
        }
    }
    return -1;
}

// FUNCTION: PMR 0x00476AD0 // PSP: IO::InputSet::GetDeviceType(unsigned int) const
u32 IO::InputSet::GetDeviceType(unsigned int slot) const
{
    return m_devices[slot].m_device->GetDeviceType();
}

// FUNCTION: PMR 0x00476AF0 // PSP: IO::InputSet::GetDevicePort(unsigned int) const
u32 IO::InputSet::GetDevicePort(unsigned int slot) const
{
    return m_devices[slot].m_device->m_4;
}

// FUNCTION: PMR 0x00476B10 // PSP: IO::InputSet::SetAxisTable(unsigned int, const unsigned short*, unsigned short)
void IO::InputSet::SetAxisTable(unsigned int slot, const u16* table, u16 count)
{
    m_devices[slot].m_device->SetAxisTable(table, count);
}

// FUNCTION: PMR 0x00476B40 // PSP: IO::InputSet::GetButtonState(int) const
int IO::InputSet::GetButtonState(int button) const
{
    for (u32 i = 0; i < m_buttonCount; i++)
    {
        if (m_buttons[i].m_id == button)
            return m_buttons[i].m_state;
    }
    return 0;
}

// FUNCTION: PMR 0x00476B80 // PSP: IO::InputSet::GetButtonValue(int) const
u16 IO::InputSet::GetButtonValue(int button) const
{
    for (u32 i = 0; i < m_buttonCount; i++)
    {
        if (m_buttons[i].m_id == button)
            return m_buttons[i].m_value;
    }
    return 0;
}

// FUNCTION: PMR 0x00476BC0 // PSP: IO::InputSet::AnyButtonDown() const
bool IO::InputSet::AnyButtonDown() const
{
    for (u32 i = 0; i < m_buttonCount; i++)
        if (m_buttons[i].m_state == 3)
            return true;
    return false;
}

// FUNCTION: PMR 0x00476BF0 // PSP: IO::InputSet::FFEnable(bool)
void IO::InputSet::FFEnable(bool enable)
{
    m_ffEnabled = enable;
    for (int i = 0; i < 8; i++)
        if (m_devices[i].m_device)
            m_devices[i].m_device->FFEnable(enable);
}

// FUNCTION: PMR 0x00476C30 // PSP: IO::InputSet::FFPause(bool)
void IO::InputSet::FFPause(bool pause)
{
    m_ffPaused = pause;
    for (int i = 0; i < 8; i++)
        if (m_devices[i].m_device)
            m_devices[i].m_device->FFPause(pause);
}

// FUNCTION: PMR 0x00476C70 // PSP: IO::InputSet::FFCreateEffect(IO::FF::EffectType)
u32 IO::InputSet::FFCreateEffect(FF::EffectType type)
{
    int idx = -1;
    for (u32 k = 0; k < 15; k++)
    {
        if (m_effects[k] == (u32)-1)
        {
            idx = k;
            break;
        }
    }
    if (idx != -1)
    {
        bool any = false;
        for (int i = 0; i < 8; i++)
        {
            if (m_devices[i].m_device)
            {
                int effect = m_devices[i].m_device->FFCreateEffect(type);
                m_devices[i].m_effects[idx] = effect;
                if (effect != -1)
                    any = true;
            }
        }
        if (any)
        {
            m_effects[idx] = type;
            return idx;
        }
    }
    return -1;
}

// FUNCTION: PMR 0x00476D10 // PSP: IO::InputSet::FFDestroyEffect(unsigned int)
bool IO::InputSet::FFDestroyEffect(u32 effect)
{
    for (int i = 0; i < 8; i++)
    {
        if (m_devices[i].m_device && m_devices[i].m_effects[effect] != -1)
        {
            m_devices[i].m_device->FFDestroyEffect(m_devices[i].m_effects[effect]);
            m_devices[i].m_effects[effect] = -1;
        }
    }
    m_effects[effect] = (u32)-1;
    return true;
}

// FUNCTION: PMR 0x00476D80 // PSP: IO::InputSet::FFStartConstant(unsigned int, unsigned short, unsigned short, short, short, unsigned short, unsigned short, unsigned short, unsigned short)
bool IO::InputSet::FFStartConstant(u32 effect, u16 time, u16 delay, s16 force, s16 angle, u16 attackTime,
                                   u16 fadeTime, u16 attack, u16 fade)
{
    bool any = false;
    for (int i = 0; i < 8; i++)
    {
        if (m_devices[i].m_device && m_devices[i].m_effects[effect] != -1)
        {
            if (m_devices[i].m_device->FFStartConstant(m_devices[i].m_effects[effect], time, delay, force, angle,
                                                       attackTime, fadeTime, attack, fade))
                any = true;
        }
    }
    return any;
}

// FUNCTION: PMR 0x00476E20 // PSP: IO::InputSet::FFStartPeriodic(unsigned int, unsigned short, unsigned short, unsigned short, short, unsigned short, unsigned short, short, unsigned short, unsigned short, unsigned short, unsigned short)
bool IO::InputSet::FFStartPeriodic(u32 effect, u16 time, u16 delay, u16 magnitude, s16 angle, u16 period, u16 phase,
                                   s16 offset, u16 attackTime, u16 fadeTime, u16 attack, u16 fade)
{
    bool any = false;
    for (int n = 0; n < 8; n++)
    {
        if (m_devices[n].m_device && m_devices[n].m_effects[effect] != -1)
        {
            if (m_devices[n].m_device->FFStartPeriodic(m_devices[n].m_effects[effect], time, delay, magnitude, angle,
                                                       period, phase, offset, attackTime, fadeTime, attack, fade))
                any = true;
        }
    }
    return any;
}

// FUNCTION: PMR 0x00476ED0 // PSP: IO::InputSet::FFStartCondition(unsigned int, unsigned short, unsigned short, short, unsigned short, unsigned short, unsigned short, short, short)
bool IO::InputSet::FFStartCondition(u32 effect, u16 time, u16 delay, s16 offset, u16 deadBand, u16 negSat,
                                    u16 posSat, s16 negCoef, s16 posCoef)
{
    bool any = false;
    for (int i = 0; i < 8; i++)
    {
        if (m_devices[i].m_device && m_devices[i].m_effects[effect] != -1)
        {
            if (m_devices[i].m_device->FFStartCondition(m_devices[i].m_effects[effect], time, delay, offset, deadBand,
                                                        negSat, posSat, negCoef, posCoef))
                any = true;
        }
    }
    return any;
}

// FUNCTION: PMR 0x00476F70 // PSP: IO::InputSet::FFStopEffect(unsigned int)
bool IO::InputSet::FFStopEffect(u32 effect)
{
    bool any = false;
    for (int i = 0; i < 8; i++)
    {
        if (m_devices[i].m_device && m_devices[i].m_effects[effect] != -1)
        {
            if (m_devices[i].m_device->FFStopEffect(m_devices[i].m_effects[effect]))
                any = true;
        }
    }
    return any;
}

// FUNCTION: PMR 0x00476FD0 // PSP: IO::InputSet::FFIsPlaying(unsigned int) const
bool IO::InputSet::FFIsPlaying(u32 effect) const
{
    if (effect >= 15 || m_effects[effect] == (u32)-1)
        return false;
    for (u32 i = 0; i < 8; i++)
    {
        if (m_devices[i].m_device && m_devices[i].m_effects[effect] != -1 &&
            m_devices[i].m_device->FFIsPlaying(m_devices[i].m_effects[effect]))
            return true;
    }
    return false;
}

struct IO::ButtonMap
{
    struct Entry { u32 m_button; u32 m_key; };
    u8 pad0[4];
    Entry m_entries[128];
    u32 m_count;
};

// FUNCTION: PMR 0x00477130 // PSP: IO::InputSet::SetButtonMap(unsigned int, const IO::ButtonMap*)
void IO::InputSet::SetButtonMap(unsigned int slot, const ButtonMap* map)
{
    m_devices[slot].m_buttonMap = map;
    if (map)
    {
        for (u32 j = 0; j < map->m_count; j++)
        {
            m_devices[slot].m_buttons[j].m_state = 0;
            m_devices[slot].m_buttons[j].m_value = 0;
        }
    }
    m_buttonCount = 0;
    for (int k = 0; k < 8; k++)
    {
        if (m_devices[k].m_buttonMap)
        {
            for (u32 j = 0; j < m_devices[k].m_buttonMap->m_count; j++)
            {
                ButtonState& st = m_devices[k].m_buttons[j];
                u16 a;
                for (a = 0; a < m_buttonCount; a++)
                {
                    const ButtonMap* map = m_devices[k].m_buttonMap;
                    if (m_buttons[a].m_id == map->m_entries[j].m_button)
                        break;
                }
                st.m_button = a;
                if (a < m_buttonCount)
                {
                    if (m_buttons[a].m_state < st.m_state)
                        m_buttons[a].m_state = st.m_state;
                    if (m_buttons[a].m_value < st.m_value)
                        m_buttons[a].m_value = st.m_value;
                }
                else
                {
                    m_buttons[m_buttonCount].m_id = m_devices[k].m_buttonMap->m_entries[j].m_button;
                    m_buttons[m_buttonCount].m_state = st.m_state;
                    m_buttons[m_buttonCount].m_value = st.m_value;
                    m_buttonCount++;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00477290 // PSP: IO::InputSet::Heartbeat()
void IO::InputSet::Heartbeat()
{
    for (u32 i = 0; i < m_buttonCount; i++)
    {
        m_buttons[i].m_state = 0;
        m_buttons[i].m_value = 0;
    }
    for (int k = 0; k < 8; k++)
    {
        if (m_devices[k].m_device && m_devices[k].m_buttonMap)
        {
            for (u32 j = 0; j < m_devices[k].m_buttonMap->m_count; j++)
            {
                ButtonState& st = m_devices[k].m_buttons[j];
                u32 key = m_devices[k].m_buttonMap->m_entries[j].m_key;
                if (m_devices[k].m_device->GetButtonState(key))
                {
                    if (st.m_state >= 0 && st.m_state <= 1)
                        st.m_state = 3;
                    else
                        st.m_state = 2;
                }
                else
                {
                    if (st.m_state >= 2 && st.m_state <= 3)
                        st.m_state = 1;
                    else
                        st.m_state = 0;
                }
                key = m_devices[k].m_buttonMap->m_entries[j].m_key;
                st.m_value = m_devices[k].m_device->GetButtonValue(key);
                if (m_buttons[st.m_button].m_state < st.m_state)
                    m_buttons[st.m_button].m_state = st.m_state;
                if (m_buttons[st.m_button].m_value < st.m_value)
                    m_buttons[st.m_button].m_value = st.m_value;
            }
        }
    }
}
