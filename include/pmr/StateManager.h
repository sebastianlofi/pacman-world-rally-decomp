#ifndef PMR_STATEMANAGER_H
#define PMR_STATEMANAGER_H

#include "pmr/types.h"
#include "pmr/State_Base.h"

class ProcessManager;

class StateManager
{
public:
    StateManager();
    virtual ~StateManager();
    virtual int GetRestorePriority() { return 15; }
    void Destroy();
    State_Base* SetNextState(State_Base* next, State_Base* restore);
    State_Base* SetState(State_Base* next, ProcessManager* processes);
    bool Heartbeat(ProcessManager* processes);
    bool SaveState();
    bool RestoreState();

    State_Base* m_current;
    State_Base* m_next;
    State_Base* m_restore;
    class Game* m_10;
    char m_ready;
};

State_Base* StateManager_HandleSetStateFailure_(StateManager* sm, State_Base* next, State_Base* restore);

#endif
