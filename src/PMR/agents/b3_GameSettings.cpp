#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"

class ProcessManager;

void Dprintf(const char* fmt, ...);
extern "C" int __cdecl _stricmp(const char* a, const char* b);
namespace IO { class InputManager { public: static int GetButtonByName_(u32 inputSet, const char* name); }; }

struct ButtonName { int m_id; const char* m_name; };

// FUNCTION: PMR 0x00446D60 // STANDIN: emitted through a dead if (0) reference in Startup
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00444420 // PSP: GameSettings_Process_WasAVolatileMemoryCycle()
bool GameSettings_Process_WasAVolatileMemoryCycle()
{
    return false;
}

// FUNCTION: PMR 0x00444430 // PSP: GameSettings_Process::Destroy()
void GameSettings_Process::Destroy()
{
}

// FUNCTION: PMR 0x00444770 // PSP: GameSettings_Process::SetDefaultControllerState()
void GameSettings_Process::SetDefaultControllerState()
{
    for (u32 i = 0; i < 8; i++)
        m_state.m_controllerState[i + 1] = 1;
}

// FUNCTION: PMR 0x00444930 // PSP: GameSettings_Process::DetermineIfOverwritingFile()
void GameSettings_Process::DetermineIfOverwritingFile()
{
    if (m_slotUsed[m_state.m_currentSlot - 1])
        m_state.m_overwritingFile = 1;
    else
        m_state.m_overwritingFile = 0;
}

// FUNCTION: PMR 0x00444E00 // PSP: GameSettings_Process::Shutdown(ProcessManager*)
bool GameSettings_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00444E10 // PSP: GameSettings_Process::Startup(ProcessManager*)
bool GameSettings_Process::Startup(ProcessManager* mgr)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    return true;
}

// FUNCTION: PMR 0x004459C0 // PSP: static GameSettings_Process::ButtonMapPair(const char*, const char*)
void GameSettings_Process::ButtonMapPair(const char* gameButton, const char* physicalButton)
{
    GameSettings_Process* gs = Singleton<GameSettings_Process>::pSingleton;
    if (gs->m_currentButtonMap == -1)
        return;
    int game = 0x7FFFFFFF;
    for (int i = 0; mButtonNames[i].m_name; i++)
    {
        if (!_stricmp(gameButton, mButtonNames[i].m_name))
        {
            game = mButtonNames[i].m_id;
            break;
        }
    }
    if (game == 0x7FFFFFFF)
    {
        Dprintf("Unknown game button: %s\n", gameButton);
        return;
    }
    u32 inputSet = gs->m_buttonMaps[gs->m_currentButtonMap].m_inputSet;
    int physical = IO::InputManager::GetButtonByName_(inputSet, physicalButton);
    if (physical == -1)
    {
        Dprintf("Unknown physical button: %s\n", physicalButton);
        return;
    }
    gs->OverrideButtonMapEntries(gs->m_currentButtonMap, game, physical);
    ButtonMap* map = &gs->m_buttonMaps[gs->m_currentButtonMap];
    map->m_entries[map->m_count].m_game = game;
    map->m_entries[map->m_count].m_physical = physical;
    map->m_count++;
}

// FUNCTION: PMR 0x00446CE0 // PSP: GameSettings_Process::GetProgScript(unsigned int)
ProgScript* GameSettings_Process::GetProgScript(u32 id)
{
    return 0;
}

// FUNCTION: PMR 0x00446CF0 // PSP: GameSettings_Process::SetCodeVariable_Internal(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
void GameSettings_Process::SetCodeVariable_Internal(u32 a, u32 b, u32 c, u32 d, u32 e, u32 f)
{
}

// FUNCTION: PMR 0x00446D00 // PSP: GameSettings_Process::GetCodeVariable_Internal(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
u32 GameSettings_Process::GetCodeVariable_Internal(u32 a, u32 b, u32 c, u32 d, u32 e)
{
    return 0;
}
