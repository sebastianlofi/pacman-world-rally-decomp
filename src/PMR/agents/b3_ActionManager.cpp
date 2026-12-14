#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include <string.h>

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

extern u32 g_iDeltaTimeMS;

// FUNCTION: PMR 0x00438E50 // STANDIN: emitted through a dead if (0) reference in Startup
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00438E80 // STANDIN: emitted through a dead if (0) reference in Startup; name unknown
static void EmptyHelper()
{
}

struct TACScript_Action
{
    void* pad0;
    int m_type;
    void* pad8;
    u32* m_data;
    u32 m_count;
    u8 pad14[4];
};
struct TACScript_Action_ARRAY
{
    u32 m_count;
    TACScript_Action* m_data;
};
class WGX_TileBase;
struct ActionEntry
{
    char m_active;
    TACScript_Action_ARRAY* m_actions;
    WGX_TileBase* m_tile;
    u32 m_index;
    u32 m_delay;
};

class ActionManager_Process : public Process_Base
{
public:
#if !defined(_MSC_VER)
    virtual ~ActionManager_Process();
#endif
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    char IsActionSystemPaused();
    void ActivateAction(TACScript_Action* a, WGX_TileBase* tile);
    ProcessManager* m_1c;
    Process_Base* m_20;
    Process_Base* m_24;
    Process_Base* m_28;
    u16 m_2c;
    u8 pad2e[0x38 - 0x2E];
    u32 m_count;
    ActionEntry* m_entries;
    char m_paused;
    __w64 int m_44;
    __w64 int m_48;
};
#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(ActionManager_Process, m_count) == PMR_ACTMGR_COUNT && __builtin_offsetof(ActionManager_Process, m_entries) == PMR_ACTMGR_ENTRIES
              && __builtin_offsetof(ActionManager_Process, m_paused) == PMR_ACTMGR_PAUSED && __builtin_offsetof(ActionManager_Process, m_44) == PMR_ACTMGR_CALLBACK
              && __builtin_offsetof(ActionManager_Process, m_48) == PMR_ACTMGR_CBDATA && sizeof(ActionManager_Process) == PMR_SIZEOF_ActionManager_Process,
              "ActionManager_Process (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(ActionManager_Process, m_1c) == PMR_ACTMGR_1C && __builtin_offsetof(ActionManager_Process, m_20) == PMR_ACTMGR_20
              && __builtin_offsetof(ActionManager_Process, m_24) == PMR_ACTMGR_24 && __builtin_offsetof(ActionManager_Process, m_28) == PMR_ACTMGR_28
              && __builtin_offsetof(ActionManager_Process, m_2c) == PMR_ACTMGR_2C && sizeof(ActionEntry) == PMR_SIZEOF_ActionEntry,
              "ActionManager_Process members (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(TACScript_Action, m_type) == 8 && __builtin_offsetof(TACScript_Action, m_data) == 0x18
              && __builtin_offsetof(TACScript_Action, m_count) == 0x20 && sizeof(TACScript_Action) == 0x28, "TACScript_Action (pmr/PackRecords_Course.h)");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x004362F0 // PSP: ActionManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void ActionManager_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        m_paused = 0;
        m_44 = 0;
        memset(m_entries, 0, m_count * sizeof(ActionEntry));
        m_1c = mgr;
        m_20 = mgr->GetProcess(0x128ABB0F);
        m_24 = mgr->GetProcess(0x17E8EF0B);
        m_28 = mgr->GetProcess(0x128C19DB);
        m_2c = 0;
        m_active = 1;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x17E8EF0B:
            m_24 = p;
            break;
        case 0x128C19DB:
            m_28 = p;
            break;
        case 0x128ABB0F:
            m_20 = p;
            break;
        }
    }
}

// FUNCTION: PMR 0x004363D0 // PSP: ActionManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void ActionManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        m_20 = 0;
        m_24 = 0;
        m_28 = 0;
        m_active = 0;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x17E8EF0B:
            m_24 = 0;
            break;
        case 0x128C19DB:
            m_28 = 0;
            break;
        case 0x128ABB0F:
            m_20 = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x00436430 // PSP: ActionManager_Process::IsActionSystemPaused()
char ActionManager_Process::IsActionSystemPaused()
{
    return m_paused;
}

// FUNCTION: PMR 0x00437760 // PSP: ActionManager_Process::Shutdown(ProcessManager*)
bool ActionManager_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00437770 // PSP: ActionManager_Process::Startup(ProcessManager*)
bool ActionManager_Process::Startup(ProcessManager* mgr)
{
    m_2c = 0;
    if (0)
    {
        Clamp_f32(0.0f, 0.0f, 0.0f);
        EmptyHelper();
    }
    return true;
}

// FUNCTION: PMR 0x00438D00 // PSP: ActionManager_Process::Heartbeat(ProcessManager*)
void ActionManager_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_paused)
        return;
    for (u32 i = 0; i < m_count; i++)
    {
        bool wait = false;
        if (!m_entries[i].m_active)
            continue;
        if (m_entries[i].m_delay > g_iDeltaTimeMS)
        {
            m_entries[i].m_delay -= g_iDeltaTimeMS;
            continue;
        }
        m_entries[i].m_delay = 0;
        do
        {
            u32 idx = m_entries[i].m_index;
            TACScript_Action_ARRAY* arr = m_entries[i].m_actions;
            TACScript_Action* a = &arr->m_data[idx];
            if (idx >= arr->m_count)
            {
                m_entries[i].m_active = 0;
                break;
            }
            if (m_entries[i].m_actions->m_data[idx].m_count != (u32)-1)
            {
                if (a->m_type == 0xF)
                {
                    m_entries[i].m_delay = *a->m_data;
                    wait = true;
                }
                else
                    ActivateAction(&m_entries[i].m_actions->m_data[idx], m_entries[i].m_tile);
                if (m_entries[i].m_actions->m_data[idx].m_count > 1)
                    m_entries[i].m_actions->m_data[idx].m_count--;
                else if (m_entries[i].m_actions->m_data[idx].m_count == 1)
                    m_entries[i].m_actions->m_data[idx].m_count = (u32)-1;
            }
            m_entries[i].m_index++;
        } while (!wait);
    }
}
