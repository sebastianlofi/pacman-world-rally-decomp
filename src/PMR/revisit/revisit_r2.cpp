#include "pmr/types.h"
#include "pmr/ViewSize.h"

class C451DF0_Target { public: void SetValue(u8 v); };

class Triggers_Process
{
public:
    u8 pad0[PMR_TRIGGERS_ACTIVE];
    u8 m_enabled;
    u8 pad19[PMR_TRIGGERS_ACTMGR - PMR_TRIGGERS_ACTIVE - 1];
    C451DF0_Target* m_target;
    void* pad30;
    u8 m_value;
    u8 m_saved;
    u8 pad36[PMR_TRIGGERS_OBJECTIVES - PMR_TRIGGERS_PAUSED - 2];
    __w64 unsigned int m_linked;

    void Apply(u8 v)
    {
        m_value = v;
        if (m_linked)
            m_target->SetValue(v);
    }
    void Freeze(bool on);
};

// FUNCTION: PMR 0x00451DF0 // PSP: Triggers_Process::Freeze(char)
void Triggers_Process::Freeze(bool on)
{
    if (m_enabled)
    {
        if (on)
        {
            m_saved = m_value;
            Apply(1);
        }
        else
            Apply(m_saved);
    }
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_enabled) == PMR_TRIGGERS_ACTIVE
              && __builtin_offsetof(Triggers_Process, m_target) == PMR_TRIGGERS_ACTMGR
              && __builtin_offsetof(Triggers_Process, m_value) == PMR_TRIGGERS_PAUSED
              && __builtin_offsetof(Triggers_Process, m_linked) == PMR_TRIGGERS_OBJECTIVES, "Triggers_Process view (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
