#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"

inline void ActionManager_EarlyH() { Vector v[1]; (void)v; }

class WGX_TileBase;
class TACScript_A_SetSpawnLimit;
class TACScript_A_ChangeTile;
class TACScript_A_ChangeMode;

class ActionManager_Process : public Process_Base
{
public:
    ActionManager_Process();
    virtual ~ActionManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual void SetSpawnLimit_Internal(TACScript_A_SetSpawnLimit* script, WGX_TileBase* tile);
    virtual void ChangeTile_Internal(TACScript_A_ChangeTile* script, WGX_TileBase* tile) {}
    virtual void ChangeMode_Internal_ModeOn(TACScript_A_ChangeMode* script, WGX_TileBase* tile) {}
    virtual void SetTarget_Internal(TACScript_A_ChangeTile* script, WGX_TileBase* tile) {}
    virtual void ChangeMode(TACScript_A_ChangeMode* script, WGX_TileBase* tile);
    u8 m_1c[PMR_SIZEOF_ActionManager_Process - PMR_VIEW_SIZE(0x1C, 0x20)];
};

class ActionManager_Process_Game : public ActionManager_Process
{
public:
    ActionManager_Process_Game();
    virtual void SetSpawnLimit_Internal(TACScript_A_SetSpawnLimit* script, WGX_TileBase* tile);
};
PMR_VIEW_SIZE_CHECK(ActionManager_Process_Game, PMR_SIZEOF_ActionManager_Process)

// FUNCTION: PMR 0x00401040 // PSP: ActionManager_Process_Game::ActionManager_Process_Game()
ActionManager_Process_Game::ActionManager_Process_Game()
{
}

// FUNCTION: PMR 0x00401060 // PSP: ActionManager_Process_Game::SetSpawnLimit_Internal(TACScript_A_SetSpawnLimit*, WGX_TileBase*)
void ActionManager_Process_Game::SetSpawnLimit_Internal(TACScript_A_SetSpawnLimit* script, WGX_TileBase* tile)
{
}

// FUNCTION: PMR 0x00401070 sym=?GetRestorePriority@Process_Base@@UAEHXZ
// FUNCTION: PMR 0x00401080 sym=??_GActionManager_Process_Game@@UAEPAXI@Z
// FUNCTION: PMR 0x004010A0 sym=??1ActionManager_Process_Game@@UAE@XZ

// FUNCTION: PMR 0x00401000 sym=??_H@YGXPAXIHP6EPAX0@Z@Z
