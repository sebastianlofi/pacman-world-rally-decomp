#include "pmr/types.h"
#include "pmr/StateManager.h"
#include <string.h>

class ProcessManager
{
public:
    void StateChanging(bool enter);
};

int FileManager_GetDeviceStatus(u32 mode);

// FUNCTION: PMR 0x0049F260 // PSP: State_Base::State_Base(unsigned int, const char*)
State_Base::State_Base(u32 id, const char* name)
{
    m_id = id;
    strncpy(m_name, name, 0x20);
}

// FUNCTION: PMR 0x0049F290 // PSP: StateManager::StateManager()
StateManager::StateManager()
{
    m_current = 0;
    m_next = 0;
    m_restore = 0;
    m_10 = 0;
    m_ready = true;
}

// FUNCTION: PMR 0x0049F2B0 // PSP: StateManager::~StateManager()
StateManager::~StateManager()
{
}

// FUNCTION: PMR 0x0049F2C0 // PSP: StateManager::Destroy()
void StateManager::Destroy()
{
    if (m_current)
        m_current->Shutdown(this, 0);
}

// FUNCTION: PMR 0x0049F2E0 // PSP: StateManager::SetNextState(State_Base*, State_Base*)
State_Base* StateManager::SetNextState(State_Base* next, State_Base* restore)
{
    if (m_next == 0)
    {
        if (restore != next && FileManager_GetDeviceStatus(0) != 1)
        {
            StateManager_HandleSetStateFailure_(this, next, restore);
        }
        else
        {
            m_restore = restore;
            m_next = next;
        }
    }
    return m_next;
}

// FUNCTION: PMR 0x0049F330 // PSP: StateManager::SetState(State_Base*, ProcessManager*)
State_Base* StateManager::SetState(State_Base* next, ProcessManager* processes)
{
    if (m_current)
    {
        if (processes)
            processes->StateChanging(true);
        if (!m_current->Shutdown(this, next))
            return m_current;
    }
    State_Base* prev = m_current;
    m_current = next;
    if (next)
    {
        if (!next->Initialize(this, prev))
        {
            m_current = prev;
            return prev;
        }
        if (processes)
            processes->StateChanging(false);
    }
    return m_current;
}

// FUNCTION: PMR 0x0049F3B0 // PSP: StateManager::Heartbeat(ProcessManager*)
bool StateManager::Heartbeat(ProcessManager* processes)
{
    bool r = true;
    if (m_ready && m_next)
    {
        State_Base* s = m_next;
        m_next = 0;
        if (SetState(s, processes) == 0 && m_restore)
        {
            SetState(m_restore, processes);
            r = false;
        }
    }
    if (r && m_current)
        r = m_current->Heartbeat(this, &m_ready);
    return r;
}

// FUNCTION: PMR 0x0049F420 // PSP: StateManager::SaveState()
bool StateManager::SaveState()
{
    bool r = false;
    if (m_current)
        r = m_current->SaveState();
    return r;
}

// FUNCTION: PMR 0x0049F440 // PSP: StateManager::RestoreState()
bool StateManager::RestoreState()
{
    bool r = false;
    if (m_current)
        r = m_current->RestoreState();
    return r;
}

// FUNCTION: PMR 0x0049F460 sym=??_GStateManager@@UAEPAXI@Z
