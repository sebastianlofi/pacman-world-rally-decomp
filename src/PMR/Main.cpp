#include "pmr/types.h"
#include "pmr/Process_Base.h"

struct DemoModeSettings;
enum GameEventType { GAMEEVENT_PAUSE = 0 };
class __declspec(align(16)) Game
{
public:
    Game();
    virtual ~Game();
    bool Init(DemoModeSettings* demo);
    bool Loop();
    bool ShutDown();
    int GameEvent(GameEventType type, void* data);
    Process_Base* GetProcess(u32 hash);
#if defined(_MSC_VER)
    u8 m_4[0x2E9640 - 0x10];
#else
    u8 m_4[sizeof(void*) == 8 ? 0x400000 : 0x2E9640 - 0x10];
#endif
};

// DYNINIT: PMR 0x004F6670
Game gGame;

// GLOBAL: PMR 0x0050AA00
char g_windowTitle[] = "Pac-Man World Rally (tm)";

// FUNCTION: PMR 0x004143B0 // PSP: Main_Init(DemoModeSettings*)
bool Main_Init(DemoModeSettings* demo)
{
    return gGame.Init(demo);
}

namespace sbi {
class CmdLine
{
public:
#if defined(_MSC_VER)
    virtual char Get(const char* option) const;
    virtual char Get(const char* option, char* value, u32 size) const;
    virtual char Get(int index, char* value, u32 size) const;
#else
    virtual char Get(int index, char* value, u32 size) const;
    virtual char Get(const char* option, char* value, u32 size) const;
    virtual char Get(const char* option) const;
#endif
    static CmdLine* s_pInstance;
};
}
class ViewManager_Process : public Process_Base { public: void ResizeWindow(int width, int height); };

// FUNCTION: PMR 0x004143C0 // PSP: Main_GetCommandLineOption(char*, char*, unsigned int)
char Main_GetCommandLineOption(char* option, char* value, unsigned int size)
{
    return sbi::CmdLine::s_pInstance->Get(option, value, size);
}

// FUNCTION: PMR 0x004143E0 // PSP: Main_Loop()
bool Main_Loop()
{
    return gGame.Loop();
}

// FUNCTION: PMR 0x004143F0 // PSP: Main_Shutdown()
void Main_Shutdown()
{
    gGame.ShutDown();
}

// FUNCTION: PMR 0x00414400 // PSP: Main_PauseSound(char)
void Main_PauseSound(char pause)
{
    char data = pause;
    gGame.GameEvent(GAMEEVENT_PAUSE, &data);
}

// FUNCTION: PMR 0x00414420 // PSP: Main_ResizeWindow(int, int)
void Main_ResizeWindow(int width, int height)
{
    ViewManager_Process* view = static_cast<ViewManager_Process*>(gGame.GetProcess(0x128AB965));
    if (view)
        view->ResizeWindow(width, height);
}
