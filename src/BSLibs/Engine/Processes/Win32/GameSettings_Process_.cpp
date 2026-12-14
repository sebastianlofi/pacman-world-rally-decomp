#include "pmr/types.h"
#include "pmr/GameSettings_Process.h"
#include <string.h>
#include <stdlib.h>

extern "C" void C46AB90_Error(const char* fmt, ...);

// FUNCTION: PMR 0x0046AB60 // PSP: GameSettings_Process_ProcessAdded_(GameSettings_Process*)
bool GameSettings_Process_ProcessAdded_(GameSettings_Process* settings)
{
    return true;
}

// FUNCTION: PMR 0x0046AB70 // PSP: GameSettings_ApplyDefaultGameData_(GameSettings_Process*)
void GameSettings_ApplyDefaultGameData_(GameSettings_Process* settings)
{
}

// FUNCTION: PMR 0x0046AB80 // PSP: GameSettings_GetNumPlayersPerDevice_()
int GameSettings_GetNumPlayersPerDevice_()
{
    return 4;
}

// FUNCTION: PMR 0x0046AB90 // PSP: static GameSettings_Process::ButtonMapSection_(const char*)
void GameSettings_Process::ButtonMapSection_(const char* name)
{
    GameSettings_Process* in = Singleton<GameSettings_Process>::pSingleton;
    if (strlen(name) > 10) {
        const char* s = name + 10;
        if (strncmp(s, "KEYBOARD", 8) == 0) {
#if defined(_MSC_VER)
            u32 idx = atol(s + 8);
#else
            u32 idx = (u32)atol(s + 8);
#endif
            if (idx && idx <= 2) {
                in->m_buttonMaps[idx - 1].m_inputSet = 0;
                in->m_currentButtonMap = idx - 1;
                return;
            }
            C46AB90_Error("ButtonMap Keyboard index unsupported: %lu", idx);
        } else if (strncmp(s, "JOYSTICK", 8) == 0) {
#if defined(_MSC_VER)
            u32 idx = atol(s + 8);
#else
            u32 idx = (u32)atol(s + 8);
#endif
            if (idx && idx <= 4) {
                in->m_buttonMaps[idx + 1].m_inputSet = 2;
                in->m_currentButtonMap = idx + 1;
                return;
            }
            C46AB90_Error("ButtonMap Joystick index unsupported: %lu", idx);
        } else {
            C46AB90_Error("Unknown ButtonMap section: %s", s);
        }
    }
    in->m_currentButtonMap = -1;
}
