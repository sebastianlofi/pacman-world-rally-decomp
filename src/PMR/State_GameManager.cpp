#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Singleton.h"
#include "pmr/State_Base.h"
#include "pmr/StateManager.h"

namespace Gfx {
enum FogType { FOG_NONE };
class GFX_Base
{
public:
    virtual ~GFX_Base();
    virtual void Init();
    virtual void BeginScene();
    virtual void DrawScene();
    virtual void EndScene();
    void SetFog(FogType type, float start, float end, struct Color color);
};
}

class InterfaceManager_Process;
class InterfaceCallbackData { public: u8 pad0[4]; u16 m_type; };
typedef void (*InterfaceEndCallback)(InterfaceManager_Process* im, unsigned int id, void* user);
class InterfaceManager_Process
{
public:
    int CreateInterface(void* h, void* a, void* cb, void* who);
    int GetTotalActiveInterfaces();
    void SetStateInterfaceEnd_Callback(InterfaceEndCallback cb, void* user);
};

class GameSettings_Process
{
public:
    void SetMovieToPlay(__w64 int id, float scale, int style);
    void LoadProfile(int a, int b);
};
class GameSettings_Process_Game
{
public:
    __w64 int GetMCP();
};

struct S418B00_Set;
class FileStreaming_Process
{
public:
    void ReleaseDataPack(int h, int a, char b);
    S418B00_Set* InitializeDataPack(int q, int a, char b);
    void* GetScript(S418B00_Set* h, int id);
    int LoadDataPack(const char* name, int a, int b, char c, int d);
};

class ViewManager_Process
{
public:
    int GetTotalCameras();
    void CreateCamera(int view, class Player_Base* player, class Thing_Base* emitter, float distance);
};

class Process_Heartbeat { public: virtual ~Process_Heartbeat(); virtual void ProcessAdded(); virtual void Heartbeat(class ProcessManager* pm); };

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
                      PMR_SLOT(0x08), PMR_SLOT(0x0C), PMR_SLOT(0x10),
                      public ProcessSlot<Process_Heartbeat, 0x14>, PMR_SLOT(0x18), PMR_SLOT(0x1C),
                      public ProcessSlot<InterfaceManager_Process, 0x20>,
                      PMR_SLOT(0x24), PMR_SLOT(0x28), PMR_SLOT(0x2C), PMR_SLOT(0x30), PMR_SLOT(0x34), PMR_SLOT(0x38),
                      PMR_SLOT(0x3C), PMR_SLOT(0x40), PMR_SLOT(0x44), PMR_SLOT(0x48), PMR_SLOT(0x4C), PMR_SLOT(0x50),
                      PMR_SLOT(0x54), PMR_SLOT(0x58), PMR_SLOT(0x5C), PMR_SLOT(0x60), PMR_SLOT(0x64), PMR_SLOT(0x68),
                      PMR_SLOT(0x6C), PMR_SLOT(0x70), PMR_SLOT(0x74), PMR_SLOT(0x78), PMR_SLOT(0x7C), PMR_SLOT(0x80)
{
};
struct ProcessManagerState_Sub { ProcessManagerState_Sub() throw(); void* data[0x84 / 4]; };
struct ProcessManagerState { __w64 int m_0; __w64 int m_4; ProcessManagerState_Sub m_8; u32 m_limit; };
class ProcessManager
{
public:
    void* pad0[0x1C / 4];
    GameProcesses m_processes;
    GameProcesses* GetProcesses() { return &m_processes; }
    template <class Tag> Tag* GetTag() { return static_cast<Tag*>(GetProcesses()); }
    void RestoreState(ProcessManagerState* state);
};

struct S41C180_Data { void* w[0x23]; };
struct S41C180_Pad14 { void* pad[0x14 / 4]; };
struct S41C180_B14 { FileStreaming_Process* m_0; };
class S41C180_Set : public S41C180_Pad14, public S41C180_B14 {};
class C41C180_Comp
{
public:
#if defined(_MSC_VER)
    u8 pad0[0x10];
    int m_10;
    u8 pad14[8];
#else
    void* pad0[3];
    u32 m_c;
    int m_10;
    void* pad14[3];
#endif
    S41C180_Data m_1c;
    bool StartSlot(__w64 int a, int b);
    bool StartB2C(__w64 int a, int b);
};
struct S41C180_Copy { S41C180_Data m_data; int m_8c; void Set(const C41C180_Comp* c) { m_data = c->m_1c; m_8c = c->m_10; } };

struct S41C280_E0 {}; struct S41C280_E1 {}; struct S41C280_E2 {}; struct S41C280_E3 {};
struct S41C280_E4 {}; struct S41C280_E5 {}; struct S41C280_E6 {};
struct S41C280_B08 { __w64 int m_0; void* pad[8 / 4]; };
struct S41C280_B14 { FileStreaming_Process* m_0; void* pad[8 / 4]; };
struct S41C280_B20 { InterfaceManager_Process* m_0; void* pad[0x50 / 4]; };
struct S41C280_B74 { GameSettings_Process* m_0; void* pad[4 / 4]; };
#if !defined(_MSC_VER)
struct S41C280_P08 { void* pad[2]; };
#endif
class S41C280_Comp : public S41C280_E0, public S41C280_E1, public S41C280_E2, public S41C280_E3,
                     public S41C280_E4, public S41C280_E5, public S41C280_E6,
#if !defined(_MSC_VER)
                     public S41C280_P08,
#endif
                     public S41C280_B08, public S41C280_B14, public S41C280_B20, public S41C280_B74
{
};
class ProcessManager_3
{
public:
    void Heartbeat(int on);
    void Render(int on);
    void* pad0[0x1C / 4];
    S41C280_Comp m_1c;
    S41C280_Comp* GetComp() { return &m_1c; }
};

class Game
{
public:
    void* GetProcess(u32 hash);
    State_Base* GetState(u32 hash);
    u8 pad0[sizeof(void*) == 8 ? 0x1E0 : 0x1BC];
    C41C180_Comp m_1bc;
    C41C180_Comp* GetComp() { return &m_1bc; }
    S41C180_Set* GetSet() { return (S41C180_Set*)&m_1bc.m_1c; }
};

#if defined(_MSC_VER)
class S41C280_Obj { public: u8 pad0[0x2C]; int m_2c; int m_30; };
#else
class S41C280_Obj : public State_Base { public: u8 m_28; __w64 int m_2c; int m_30; };
static_assert(sizeof(void*) != 8 || (offsetof(S41C280_Obj, m_2c) == 0x30 && offsetof(S41C280_Obj, m_30) == 0x38), "State_TitleScreen m_2c / m_30");
#endif

struct S41C280_Track { const char* m_0; int m_4; };
struct S41C280_Step { u8 m_0; u8 pad1[3]; __w64 int m_4; u8* m_8; S41C280_Track* m_c; };
struct S41C280_Script { void* m_0; u32 m_4; S41C280_Step* m_8; __w64 int m_c; int m_10; };

class State_GameManager : public State_Base
{
public:
    State_GameManager();
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* sm, char* done);
    virtual bool Shutdown(StateManager* sm, State_Base* next);

    ProcessManager* m_processManager;
    ProcessManagerState m_savedState;
    S41C280_Script* m_script;
    u32 m_step;
    u8 m_trackRunning;
    u8 padc5[3];
    int m_dataPack;
};

// FUNCTION: PMR 0x0041C110 // PSP: StateGameManager_InterfaceHandler(InterfaceManager_Process*, InterfaceCallbackData*, void*)
void StateGameManager_InterfaceHandler(InterfaceManager_Process* im, InterfaceCallbackData* data, void* user)
{
    if (data->m_type == 5)
        ((State_GameManager*)user)->m_trackRunning = 0;
}

// FUNCTION: PMR 0x0041C130 // PSP: State_GameManager::State_GameManager()
State_GameManager::State_GameManager() : State_Base(0x1882BF45, "StateGameMan")
{
    m_savedState.m_limit = 0;
    m_script = 0;
    m_step = 0;
    m_trackRunning = 0;
    m_dataPack = -1;
}

// FUNCTION: PMR 0x0041C180 // PSP: State_GameManager::Initialize(StateManager*, State_Base*)
bool State_GameManager::Initialize(StateManager* sm, State_Base* prev)
{
    bool r = false;
    Game* o = sm->m_10;
    if (o && ((C41C180_Comp*&)m_processManager = o->GetComp()) != 0)
    {
        ((S41C180_Copy*)&m_savedState)->Set((C41C180_Comp*)m_processManager);
        ViewManager_Process* res = (ViewManager_Process*)o->GetProcess(0x128AB965);
        ((C41C180_Comp*)m_processManager)->StartSlot((__w64 int)o->GetProcess(0x17E8C612), 3);
        ((C41C180_Comp*)m_processManager)->StartB2C((__w64 int)res, 1);
        if (!res->GetTotalCameras())
            res->CreateCamera(0, 0, 0, 1.0f);
        if (!m_script)
        {
            m_script = (S41C280_Script*)((GameSettings_Process_Game*)o->GetProcess(0x17E8EF0B))->GetMCP();
            if (!m_script)
                return false;
            FileStreaming_Process* p = static_cast<S41C180_B14*>(o->GetSet())->m_0;
            int q = p->LoadDataPack("Kart", 8, 2, 0, 1);
            p->InitializeDataPack(q, 8, 1);
        }
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0041C530 // PSP: State_GameManager::Shutdown(StateManager*, State_Base*)
bool State_GameManager::Shutdown(StateManager* sm, State_Base* next)
{
    if (sm->m_10)
    {
        Process_Heartbeat* world = static_cast<ProcessSlot<Process_Heartbeat, 0x14>*>(m_processManager->GetProcesses())->m_process;
        InterfaceManager_Process* im = static_cast<ProcessSlot<InterfaceManager_Process, 0x20>*>(static_cast<GameProcesses*>(m_processManager->GetTag<GP_Tag3>()))->m_process;
        Singleton<Gfx::GFX_Base>::pSingleton->SetFog(Gfx::FOG_NONE, 255.0f, 3000.0f, Color(0xFFFFFF));
        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
        world->Heartbeat(m_processManager);
        im->SetStateInterfaceEnd_Callback(0, 0);
        m_processManager->RestoreState(&m_savedState);
    }
    return true;
}

// FUNCTION: PMR 0x0041C280 // PSP: State_GameManager::Heartbeat(StateManager*, char*)
bool State_GameManager::Heartbeat(StateManager* ctx, char* done)
{
    Game* sp = ctx->m_10;
    bool reset = false;
    S41C280_Comp* c = ((ProcessManager_3*)m_processManager)->GetComp();
    FileStreaming_Process* list = static_cast<S41C280_B14*>(c)->m_0;
    InterfaceManager_Process* race = static_cast<S41C280_B20*>(static_cast<S41C280_Comp*>(static_cast<S41C280_E3*>(c)))->m_0;
    GameSettings_Process* rules = static_cast<S41C280_B74*>(static_cast<S41C280_Comp*>(static_cast<S41C280_E2*>(c)))->m_0;
    *done = 1;
    S41C280_Script* s = m_script;
    if (!s)
    {
        ctx->SetNextState(sp->GetState(0x1299AD18), sp->GetState(0x1299AD18));
        return true;
    }
    if (m_step < s->m_4)
    {
        S41C280_Step* e = &s->m_8[m_step];
        switch (s->m_8[m_step].m_0)
        {
        case 1:
            reset = true;
        case 4:
            if (!m_trackRunning)
            {
                m_dataPack = list->LoadDataPack(e->m_c->m_0, 1, e->m_c->m_4, 0, 1);
                S418B00_Set* h = (S418B00_Set*)list->InitializeDataPack(m_dataPack, 1, 1);
                if (h)
                {
                    race->CreateInterface(list->GetScript(h, e->m_c->m_4), 0, (void*)StateGameManager_InterfaceHandler, this);
                    m_trackRunning = 1;
                }
            }
            ((ProcessManager_3*)m_processManager)->Heartbeat(0);
            Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
            ((ProcessManager_3*)m_processManager)->Render(1);
            Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
            Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
            if (!m_trackRunning && !race->GetTotalActiveInterfaces())
            {
                list->ReleaseDataPack(m_dataPack, 1, 0);
                m_dataPack = -1;
                if (reset)
                    rules->LoadProfile(1, 0);
            }
            else
                m_trackRunning = 1;
            break;
        case 0:
            {
                __w64 int id = e->m_4;
                if (id)
                {
                    State_Base* o = sp->GetState(0x1DFD7B9F);
                    if (o)
                    {
                        u8* p = e->m_8;
                        float f = 0.75f;
                        if (p[0])
                            f = 0.5625f;
                        rules->SetMovieToPlay(id, f, p[1]);
                        ctx->SetNextState(o, sp->GetState(0x1299AD18));
                    }
                }
            }
            break;
        }
        if (m_trackRunning)
            return true;
        if (reset)
            rules->LoadProfile(1, 0);
        m_step++;
        return true;
    }
    __w64 int target = s->m_c;
    if (target)
    {
        int arg = s->m_10;
        S41C280_Obj* o = (S41C280_Obj*)sp->GetState(0x1882BFAC);
        o->m_2c = target;
        o->m_30 = arg;
        ctx->SetNextState(sp->GetState(0x1882BFAC), sp->GetState(0x1299AD18));
    }
    else
        ctx->SetNextState(sp->GetState(0x1299AD18), sp->GetState(0x1299AD18));
    return true;
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(State_GameManager) == 0x170, "native State_GameManager size: update Game.cpp");
static_assert(sizeof(void*) != 8 || sizeof(ProcessManagerState) == 0x120, "native saved process table (Game.cpp's ProcessLibState)");
#endif
