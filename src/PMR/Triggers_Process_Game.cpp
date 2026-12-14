#include "pmr/types.h"

class Thing_Base;
class WGX_TileBase;
class TACScript_T_TileStatus;
class TACScript_Trigger;

#if defined(_MSC_VER)
class Triggers_Process_Game
#else
#include "pmr/Process_Base.h"
class Triggers_Process : public Process_Base, public Process_Serializer
{
public:
    Triggers_Process();
    ~Triggers_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority();
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile);
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual bool SaveProcess();
    virtual bool RestoreProcess();
};
class Triggers_Process_Game : public Triggers_Process
#endif
{
public:
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile);
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
};

// FUNCTION: PMR 0x00432B10 // PSP: Triggers_Process_Game::TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus*, WGX_TileBase*)
WGX_TileBase* Triggers_Process_Game::TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile)
{
    return 0;
}

// FUNCTION: PMR 0x00432B20 // PSP: Triggers_Process_Game::TestTileStatus_Internal_Comparison(TACScript_T_TileStatus*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process_Game::TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b)
{
    return false;
}

// FUNCTION: PMR 0x00432B30 // PSP: Triggers_Process_Game::TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process_Game::TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b)
{
    return false;
}

// FUNCTION: PMR 0x00432B40 // PSP: Triggers_Process_Game::ThingPickedUp_Internal(Thing_Base*, Thing_Base*, TACScript_Trigger*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process_Game::ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b)
{
    return false;
}

// FUNCTION: PMR 0x00432B50 // PSP: Triggers_Process_Game::ThingDropped_Internal(Thing_Base*, Thing_Base*, unsigned int*, TACScript_Trigger*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process_Game::ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b)
{
    return false;
}
