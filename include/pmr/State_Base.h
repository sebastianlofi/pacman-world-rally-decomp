#ifndef PMR_STATE_BASE_H
#define PMR_STATE_BASE_H

#include "pmr/types.h"

class StateManager;

class State_Base
{
public:
    State_Base(u32 id, const char* name);
    virtual bool Initialize(StateManager* sm, State_Base* prev) = 0;
    virtual bool Heartbeat(StateManager* sm, char* done) = 0;
    virtual bool Shutdown(StateManager* sm, State_Base* next) = 0;
    virtual bool SaveState() { return true; }
    virtual bool RestoreState() { return true; }
    virtual int GetRestorePriority();

    char m_name[0x20];
    u32 m_id;
};

#endif
