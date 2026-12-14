#include "pmr/types.h"
#include "pmr/Singleton.h"
#include "pmr/State_Base.h"
#include "pmr/StateManager.h"
#include "pmr/FMVideo.h"
#include "pmr/GameSettings_Process_Game.h"
#include <string.h>

namespace IO { class InputManager { public: int GetButtonState(int pad, int button); }; }

// The game settings (GameSettings_Process_Game): the profile block, the movie list and its playback settings.
struct GameSettings_Profile { u8 pad0[0x35]; u8 m_35; };

struct GP_Tag0 {}; struct GP_Tag1 {}; struct GP_Tag2 {}; struct GP_Tag3 {}; struct GP_Tag4 {}; struct GP_Tag5 {}; struct GP_Tag6 {};
template <class T, int OFFSET> struct ProcessSlot { T* m_process; };
#if !defined(_MSC_VER)
struct GP_Pad08 { void* pad[2]; };
#endif
#define PMR_SLOT(off) public ProcessSlot<void, off>
class GameProcesses : public GP_Tag0, public GP_Tag1, public GP_Tag2, public GP_Tag3, public GP_Tag4, public GP_Tag5, public GP_Tag6,
#if !defined(_MSC_VER)
                      public GP_Pad08,
#endif
                      PMR_SLOT(0x08), PMR_SLOT(0x0C), PMR_SLOT(0x10), PMR_SLOT(0x14), PMR_SLOT(0x18), PMR_SLOT(0x1C),
                      PMR_SLOT(0x20), PMR_SLOT(0x24), PMR_SLOT(0x28), PMR_SLOT(0x2C), PMR_SLOT(0x30), PMR_SLOT(0x34),
                      PMR_SLOT(0x38), PMR_SLOT(0x3C), PMR_SLOT(0x40), PMR_SLOT(0x44), PMR_SLOT(0x48), PMR_SLOT(0x4C),
                      PMR_SLOT(0x50), PMR_SLOT(0x54), PMR_SLOT(0x58), PMR_SLOT(0x5C), PMR_SLOT(0x60), PMR_SLOT(0x64),
                      PMR_SLOT(0x68), PMR_SLOT(0x6C), PMR_SLOT(0x70), public ProcessSlot<GameSettings_Process_Game, 0x74>,
                      PMR_SLOT(0x78), PMR_SLOT(0x7C), PMR_SLOT(0x80)
{
};
class ProcessManager
{
public:
    void Heartbeat(int a);
    void* pad0[0x1C / 4];
    GameProcesses m_processes;
    GameProcesses* GetProcesses() { return &m_processes; }
    template <class Tag> Tag* GetTag() { return static_cast<Tag*>(GetProcesses()); }
};

class Game
{
public:
    State_Base* GetState(u32 hash);
    u8 pad0[sizeof(void*) == 8 ? 0x1E0 : 0x1BC];
    ProcessManager m_processManager;
};

class State_Movie : public State_Base
{
public:
    State_Movie();
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* sm, char* done);
    virtual bool Shutdown(StateManager* sm, State_Base* next);
    const char* GetNextMovie();

    __forceinline GameSettings_Process_Game* Rules()
    {
        return static_cast<ProcessSlot<GameSettings_Process_Game, 0x74>*>(static_cast<GameProcesses*>(m_processManager->GetTag<GP_Tag2>()))->m_process;
    }
    // A movie that fails to open ends the state: back to the state it came from, the progression manager if that
    // refuses.
    __forceinline void ShowError(StateManager* sm)
    {
        Game* game = sm->m_10;
        Rules()->SetMovieToPlay(0, 0, 0);
        sm->SetNextState(m_prev, game->GetState(0x1299AD18));
    }

    ProcessManager* m_processManager;
    u8 m_wait;
    u8 pad2d[3];
    u32 m_listPos;
    float m_aspect;
    int m_flags;
    char m_movie[0x5C - 0x3C];
    State_Base* m_prev;
    u8 m_60;
    u8 m_failed;
};

// FUNCTION: PMR 0x0041C600 // PSP: State_Movie::State_Movie()
State_Movie::State_Movie() : State_Base(0x1DFD7B9F, "StateMovie")
{
    m_processManager = 0;
    m_listPos = 0;
    m_prev = 0;
    m_60 = 100;
}

// FUNCTION: PMR 0x0041C740 // PSP: State_Movie::Initialize(StateManager*, State_Base*)
bool State_Movie::Initialize(StateManager* sm, State_Base* prev)
{
    m_processManager = &sm->m_10->m_processManager;
    m_60 = ((GameSettings_Profile*)Rules()->m_pProfileData)->m_35;
    m_listPos = 0;
    FMVideo* video = Singleton<FMVideo>::pSingleton;
    m_failed = !video->InitMovie(GetNextMovie(), m_aspect, (Gfx::DisplayScale)1, m_flags);
    m_prev = prev;
    m_wait = 0;
    return true;
}

// FUNCTION: PMR 0x0041C7C0 // PSP: State_Movie::Heartbeat(StateManager*, char*)
bool State_Movie::Heartbeat(StateManager* sm, char* done)
{
    if (m_failed)
    {
        ShowError(sm);
        *done = 1;
        return true;
    }
    if (m_processManager)
    {
        *done = 1;
        m_processManager->Heartbeat(0);
        bool skip = Singleton<IO::InputManager>::pSingleton->GetButtonState(-1, 14) == 3;
        int st = Singleton<FMVideo>::pSingleton->Heartbeat();
        u8 settled = st == 3;
        settled |= st == 0;
        if (!settled)
        {
            if (skip)
            {
                if (m_wait <= 10)
                {
                    m_wait = 0;
                    return true;
                }
            }
            else
            {
                m_wait++;
                return true;
            }
        }
        const char* movie = GetNextMovie();
        Singleton<FMVideo>::pSingleton->ReleaseMovie();
        if (movie)
        {
            m_wait = 0;
            m_failed = !Singleton<FMVideo>::pSingleton->InitMovie(movie, m_aspect, (Gfx::DisplayScale)1, m_flags);
            return true;
        }
        ShowError(sm);
    }
    return true;
}

// FUNCTION: PMR 0x0041C630 // PSP: State_Movie::Shutdown(StateManager*, State_Base*) // STANDIN: volatile local keeps the dead store of the process table pointer
bool State_Movie::Shutdown(StateManager* sm, State_Base* next)
{
    GameProcesses* volatile processes = m_processManager->GetProcesses();
    return true;
}

// FUNCTION: PMR 0x0041C640 // PSP: State_Movie::GetNextMovie()
const char* State_Movie::GetNextMovie()
{
    u32 n = 0;
    if (Rules())
    {
        const char* list = Rules()->m_movieName;
        if (list && *list)
        {
            size_t len = strlen(list);
            if (m_listPos >= len)
                return 0;
            while (m_listPos < len)
            {
                if (list[m_listPos] == ',')
                {
                    m_listPos++;
                    break;
                }
                m_movie[n++] = list[m_listPos++];
            }
            m_aspect = Rules()->m_movieScale;
            m_flags = Rules()->m_movieStyle;
            m_movie[n] = 0;
            return m_movie;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x0041C920 // PSP: FMVideo::FMVideo()
FMVideo::FMVideo()
{
}

// FUNCTION: PMR 0x0041C930 // PSP: FMVideo::InitMovie(const char*, float, Gfx::DisplayScale, int)
bool FMVideo::InitMovie(const char* name, float aspect, Gfx::DisplayScale scale, int flags)
{
    return true;
}

// FUNCTION: PMR 0x0041C940
int FMVideo::Heartbeat()
{
    return 3;
}

// FUNCTION: PMR 0x0041C950 // PSP: FMVideo::~FMVideo()
FMVideo::~FMVideo()
{
}
// FUNCTION: PMR 0x0041C970 sym=??_GFMVideo@@UAEPAXI@Z

// DYNINIT: PMR 0x004F6690
FMVideo gFMVideo;

#if !defined(_MSC_VER)
#include <stddef.h>
static_assert(sizeof(void*) != 8 || (offsetof(ProcessManager, m_processes) == 0x38 && sizeof(GameProcesses) == 2 * 0x84), "native process table (Game.cpp)");
#endif
