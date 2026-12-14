#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process_Game.h"
#include <string.h>

namespace IO
{
    class InputManager
    {
    public:
        int GetDeviceType(InputSetID set, u32 device) const;
        void SetButtonMap(InputSetID set, u32 device, const ButtonMap* map);
        void SetAxisTable(InputSetID set, u32 device, const u16* table, u16 count);
        const char* GetDeviceName(InputSetID set, u32 device);
        int GetNumAxes(InputSetID set, u32 device);
#if defined(_MSC_VER)
        u8 pad0[0x9FB0];
#else
        u8 pad0[sizeof(void*) == 8 ? 0xA2B8 : 0x9FB0];
#endif
        const u32* m_padTypeOrder;
    };
}

// FUNCTION: PMR 0x00413AD0 // PSP: GameSettings_Process_Game::DeviceDetached(IO::InputSetID, unsigned int)
void GameSettings_Process_Game::DeviceDetached(IO::InputSetID set, u32 device)
{
}

// GLOBAL: PMR 0x004FC110
const u32 g_padTypeOrder[4] = { 3, 2, 1, 4 };

// FUNCTION: PMR 0x00413AE0 // PSP: GameSettings_Process_Game::InitializeInput()
void GameSettings_Process_Game::InitializeInput()
{
    Singleton<IO::InputManager>::pSingleton->m_padTypeOrder = g_padTypeOrder;
}

// FUNCTION: PMR 0x00413AF0 // PSP: GameSettings_Process_Game::DeviceAttached(IO::InputSetID, unsigned int)
void GameSettings_Process_Game::DeviceAttached(IO::InputSetID set, u32 device)
{
    switch (Singleton<IO::InputManager>::pSingleton->GetDeviceType(set, device))
    {
    case 0:
        if (set <= 1)
            Singleton<IO::InputManager>::pSingleton->SetButtonMap(set, device, &m_buttonMaps[set]);
        break;
    case 2:
    {
        IO::InputManager* im = Singleton<IO::InputManager>::pSingleton;
        if (!strcmp("Logitech Cordless RumblePad 2 USB", im->GetDeviceName(set, device))
            || !strcmp("Logitech RumblePad 2 USB", im->GetDeviceName(set, device)))
            Singleton<IO::InputManager>::pSingleton->SetButtonMap(set, device, &m_buttonMaps[3]);
        else if (!strcmp("Logitech MOMO Force USB", im->GetDeviceName(set, device)))
            Singleton<IO::InputManager>::pSingleton->SetButtonMap(set, device, &m_buttonMaps[4]);
        else if (!strcmp("Logitech Driving Force Pro USB", im->GetDeviceName(set, device))
                 || !strcmp("Logitech Driving Force USB", im->GetDeviceName(set, device)))
            Singleton<IO::InputManager>::pSingleton->SetButtonMap(set, device, &m_buttonMaps[5]);
        else
            Singleton<IO::InputManager>::pSingleton->SetButtonMap(set, device, &m_buttonMaps[2]);
        if (im->GetNumAxes(set, device) == 3)
            im->SetAxisTable(set, device, m_axisTable3, 0x100);
        else
            im->SetAxisTable(set, device, m_axisTable, 0x100);
        break;
    }
    }
}

// Loads the settings file from "My Documents\Pac-Man World Rally\Settings.ini" (Game::Init calls it after Game.ini /
// Win32.ini).
extern "C" __declspec(dllimport) int __stdcall SHGetSpecialFolderPathA(void* hwnd, char* path, int csidl, int create);
class INIParser { public: void Parse(const char* path); };
// FUNCTION: PMR 0x00413C70
void LoadSettings_00413C70()
{
    char path[260];
    SHGetSpecialFolderPathA(0, path, 5, 1);
    strcat(path, "\\Pac-Man World Rally\\Settings.ini");
    Singleton<INIParser>::pSingleton->Parse(path);
}
