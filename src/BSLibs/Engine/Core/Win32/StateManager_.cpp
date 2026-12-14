#include "pmr/types.h"
#include "pmr/StateManager.h"

// FUNCTION: PMR 0x004A4690 // PSP: StateManager_HandleSetStateFailure_(StateManager*, State_Base*, State_Base*)
State_Base* StateManager_HandleSetStateFailure_(StateManager* sm, State_Base* next, State_Base* restore)
{
    return sm->SetNextState(restore, restore);
}
