#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Process_Base.h"
#include "pmr/InterfaceManager_Process.h"
#include "pmr/ThingManager_Process.h"

#define PMR_V1(n) virtual void n();

#include "pmr/StateManager.h"
class TextConsole_Listener { public: PMR_V1(AcquireKeyboardFocus) PMR_V1(ReleaseKeyboardFocus) PMR_V1(SendMessage) };
class GameBase { public: virtual StateManager* GetStateManager() = 0; };
class GameSettings_Process_Game;
struct EngineProcesses { __w64 unsigned int m_slots[0x84 / 4]; };
struct GameProcessesPad { __w64 unsigned int pad[2]; };
struct GameProcesses : GameProcessesPad, EngineProcesses {};
class Game : public TextConsole_Listener, public GameBase
{
public:
    State_Base* GetState(u32 hash);
    class Process_Base* GetProcess(u32 hash);
    GameProcesses* GetProcesses() { return &m_processes; }
    u8 pad8[0x1D8 - 8 + (sizeof(void*) == 8 ? 0x38 : 0)];
    GameProcesses m_processes;
};
struct GameHolder { void* m_0; GameBase* m_game; };

class ThingInterfaceInfo { public: u8 pad0[PMR_VIEW_SIZE(0x30, 0x40)]; struct ThingInterfaceControl { u8 pad0[0x54]; u32 m_value; }* m_control; };
struct Script_Ele_Button_Info { u8 m_type; };

class GhostKartBuffer;
class GameSettings_Process
{
public:
    void GetLoadedProgression(int* a, int* b);
    u32 GetCodeVariable(u32 id, u32 a, u32 b, u32 c, u32 d);
};
class GameSettings_Process_Game : public GameSettings_Process
{
public:
    bool LoadGhostData(GhostKartBuffer* buffer, u32 progression);
    u8 pad0[PMR_GS_GHOSTSTATE];
    u8 m_661c;
    u8 pad661d[3];
    void* m_6620;
    u8 m_6624[PMR_VIEW_SIZE(8, 0x10)];
    u8 m_662c[PMR_GS_GHOSTSLOT - PMR_GS_GHOSTSTATE - PMR_VIEW_SIZE(0x10, 0x20)];
    u32 m_b174;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(GameSettings_Process_Game, m_6620) == PMR_GS_GHOSTSTATE + 8 && __builtin_offsetof(GameSettings_Process_Game, m_662c) == PMR_GS_GHOSTSTATE + 0x20
              && __builtin_offsetof(GameSettings_Process_Game, m_b174) == PMR_GS_GHOSTSLOT), "GameSettings_Process_Game::m_ghostState natively (pmr/ViewSize.h)");
#endif

class InterfaceManager_Process_Game : public InterfaceManager_Process
{
public:
    bool Create(Game* game);
    virtual void SignalGameStateChange(InterfaceManager_StateTypes state);
    virtual InterfaceManager_StateTypes GetCurrentGameState();
    virtual void MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* object, ThingInterfaceInfo* info, float f, float* out);
    virtual void DrawRadarObject_PauseScreen(InterfaceData* data, InterfaceObject* object, Script_Ele_Radar_Blip* blip, float x, float y);
    virtual int SetTargetArrow_Internal(TACScript_A_SetTarget_Arrow* arrow);
    virtual int ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button);
    Game* m_game;
};

// FUNCTION: PMR 0x004140C0
void InterfaceManager_Process_Game::SignalGameStateChange(InterfaceManager_StateTypes state)
{
    Game* game = static_cast<Game*>(((GameHolder*)m_processManager)->m_game);
    if (game)
    {
        StateManager* sm = game->GetStateManager();
        switch (state)
        {
        case IMST_0: sm->SetNextState(game->GetState(0x1882BFAC), game->GetState(0x1882BFAC)); break;
        case IMST_1: sm->SetNextState(game->GetState(0x1299AD18), game->GetState(0x1299AD18)); break;
        case IMST_2: sm->SetNextState(game->GetState(0x1DFD7B9F), game->GetState(0x1299AD18)); break;
        case IMST_3: sm->SetNextState(game->GetState(0x17E9FEF3), game->GetState(0x1299AD18)); break;
        case IMST_4: sm->SetNextState(game->GetState(0x1299AD16), game->GetState(0x1299AD18)); break;
        case IMST_5: sm->SetNextState(game->GetState(0x1882BF45), game->GetState(0x1299AD18)); break;
        }
    }
}

// FUNCTION: PMR 0x00414200
InterfaceManager_StateTypes InterfaceManager_Process_Game::GetCurrentGameState()
{
    Game* game = static_cast<Game*>(((GameHolder*)m_processManager)->m_game);
    InterfaceManager_StateTypes state = IMST_4;
    if (game)
    {
        switch (game->GetStateManager()->m_current->m_id)
        {
        case 0x1882BFAC: state = IMST_0; break;
        case 0x1882BF45: state = IMST_5; break;
        case 0x1299AD18: state = IMST_1; break;
        case 0x1299AD16: state = IMST_4; break;
        }
    }
    return state;
}

// FUNCTION: PMR 0x00414270
void InterfaceManager_Process_Game::DrawRadarObject_PauseScreen(InterfaceData* data, InterfaceObject* object, Script_Ele_Radar_Blip* blip, float x, float y)
{
}

// FUNCTION: PMR 0x00414280
int InterfaceManager_Process_Game::SetTargetArrow_Internal(TACScript_A_SetTarget_Arrow* arrow)
{
    return 0;
}

// FUNCTION: PMR 0x00414290
void InterfaceManager_Process_Game::MoveObject_Internal_HandleControlInfo(InterfaceData* data, InterfaceObject* object, ThingInterfaceInfo* info, float f, float* out)
{
    if (info->m_control && object->m_21cu == 0x7D1)
        *out = (float)info->m_control->m_value;
}

// FUNCTION: PMR 0x004142D0 // PSP: InterfaceManager_Process_Game::Create(Game*)
bool InterfaceManager_Process_Game::Create(Game* game)
{
    bool r = false;
    if (InterfaceManager_Process::Create(game->GetProcesses(), 1, 9, 10))
    {
        m_game = game;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00414320
int InterfaceManager_Process_Game::ButtonAction_Internal(InterfaceData* data, InterfaceObject* object, Script_Interface_Triggers* triggers, Script_Ele_Button_Info* info, u16 button)
{
    GameSettings_Process_Game* gs = static_cast<GameSettings_Process_Game*>(FxCtx()->m_pGameSettings);
    if (info->m_type == '+' && gs)
    {
        gs->GetCodeVariable(0x1F7, 0, 0, 0, 0);
        int level;
        u32 progression;
        gs->GetLoadedProgression(&level, (int*)&progression);
        if (gs->LoadGhostData((GhostKartBuffer*)gs->m_662c, progression))
        {
            gs->m_6620 = gs->m_6624;
            gs->m_b174 = progression;
            gs->m_661c = 0;
        }
    }
    return 1;
}
