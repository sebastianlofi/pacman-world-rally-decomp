#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/CritterLayout.h"
#include "pmr/VSlots.h"
#include "pmr/Singleton.h"
#include "pmr/State_Base.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/ViewSize.h"
#include "pmr/NetworkProcessView.h"
#include "lib4ad/music.hh"

int AudioLib_SetAllVoicesState(int kind, int cmd);
void AudioLib_DestroySong();
extern "C" int RandomArraySelection(u32 n);

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

class Player_Base;
class Thing_Base;
class State_TitleScreen;

namespace Gfx {
class GFX_Base
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1)
    virtual void BeginScene(); virtual void Flush(); virtual void EndScene();
    void SetProjectionAngle(float angle);
    void SetTextureFunction(int function);
    void SetEnvironmentMapMode(int mode);
    void SetEnvironmentMaps(short a, short b, short c, float x, float y, int on);
};
}

struct MCPTracks { u8 m_0; u8 pad1[7]; u32* m_8; };
struct MCPScript
{
    void* m_0;
    u32 m_4;
    void* m_8;
    const char* m_c;
    int m_10;
    const char* m_14;
    int m_18;
    u32 m_1c;
    void* m_20;
    const char* m_24;
    const char* m_28;
    u32 m_2c;
    MCPTracks* m_30;
    u16 m_34;
    u8 pad36[2];
    u16 m_38;
};

class FileStreaming_Process
{
public:
    u8 pad0[PMR_FILESTREAMING_THREADRUNNING];
    u8 m_10c4;
    void* InitializeDataPack(int pack, int a, char b);
    void* GetScript(void* pack, int id);
    void RefreshTextures(void* pack);
    void ReleaseAllDataPacks(int a, int b);
    int LoadDataPack(const char* name, int a, int b, char c, int d);
};

class InterfaceManager_Process;
typedef void (*InterfaceCallback)();
#if defined(_MSC_VER)
void State_TitleScreen_InterfaceCallback();
#else
struct InterfaceCallbackData;
void DefaultInterfaceCallback(InterfaceManager_Process* im, InterfaceCallbackData* data, void* user);
#define State_TitleScreen_InterfaceCallback ((InterfaceCallback)DefaultInterfaceCallback)
#endif
class InterfaceManager_Process
{
public:
    void GetInterfaceCallbackData(u8* ok, void** data);
    void ResetInterfaceCallbackData();
    void SetState(int a, int b);
    void ReleaseAllInterfaces();
    int CreateInterface(void* script, void* player, InterfaceCallback cb, void* user);
};

class ViewManager_Process
{
public:
    int GetTotalCameras();
    void CreateCamera(int view, Player_Base* player, Thing_Base* emitter, float distance);
    void PauseCameras(int pause);
};

struct Player_Human { u8 pad0[PMR_NETPROC_SHUTDOWN]; int m_e4c; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(Player_Human, m_e4c) == 0xF4C, "the network process's shutdown reason natively (pmr/NetworkProcessView.h)");
#endif

struct ProcessTable_00 { void* pad[0x14 / 4]; };
struct ProcessTable_14 { FileStreaming_Process* m_0; void* pad[8 / 4]; };
struct ProcessTable_20 { InterfaceManager_Process* m_0; void* pad[8 / 4]; };
struct ProcessTable_2C { __w64 int m_0; void* pad[8 / 4]; };
struct ProcessTable_38 { __w64 int m_0; void* pad[0x40 / 4]; };
struct ProcessTable_7C { Player_Human* m_0; void* pad[0xC / 4]; };
class ProcessTable : public ProcessTable_00, public ProcessTable_14, public ProcessTable_20, public ProcessTable_2C,
                     public ProcessTable_38, public ProcessTable_7C {};
class ProcessTableObject { public: ProcessTableObject() throw(); u8 data[PMR_SIZEOF_WorldCtxBase]; };
struct ProcessTableData { __w64 unsigned int w[0x23]; };
struct ProcessTableCopy
{
    ProcessTableCopy() { m_8c = 0; }
    void Set(class ProcessManager* o);
    __w64 unsigned int m_0, m_4;
    ProcessTableObject m_8;
    int m_8c;
};

class ProcessManager
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x1C : 0x10];
    int m_10;
    u8 pad14[sizeof(void*) == 8 ? 0x18 : 8];
    ProcessTable m_table;
    ProcessTable* GetTable() { return &m_table; }
    bool AddProcess(__w64 int process, int slot);
    bool AddProcess_41BF80(__w64 int process, int slot);
    void Heartbeat(int a);
    void Render(int a);
    void PopProcess(void* saved);
    template <class B> bool AddProcessTo(__w64 int process, int slot)
    {
        bool r = false;
        ProcessTable* s = &m_table;
        if (static_cast<B*>(s)->m_0 == 0)
        {
            static_cast<B*>(s)->m_0 = process;
            r = AddProcess(process, slot);
            if (!r)
                static_cast<B*>(s)->m_0 = 0;
        }
        return r;
    }
};

#if !defined(_MSC_VER)
static_assert(sizeof(ProcessTable) == 2 * 0x8C && __builtin_offsetof(ProcessManager, m_10) == 0x1C && __builtin_offsetof(ProcessManager, m_table) == 0x38 && sizeof(ProcessTableCopy) == 0x120 && __builtin_offsetof(ProcessTableCopy, m_8c) == 0x118, "ProcessLib<GameProcesses> and its saved state (Game.cpp)");
#endif

inline void ProcessTableCopy::Set(ProcessManager* o)
{
    *(ProcessTableData*)this = *(ProcessTableData*)&o->m_table;
    m_8c = o->m_10;
}

#if defined(_MSC_VER)
class ControllerState { public: PMR_V1(v0) PMR_V1(v1) virtual void Reset(); PMR_V4(a) PMR_V1(b0) PMR_V1(b1) virtual void Stop(); };
class InputDevices { public: PMR_V16(a) PMR_V4(b) virtual ControllerState* Get(); PMR_V4(c) PMR_V1(d0) PMR_V1(d1) virtual ControllerState* Get2(); };
#else
class ControllerState { public: virtual ~ControllerState(); PMR_V1(v1) virtual void Reset(); PMR_V4(a) PMR_V1(b0) PMR_V1(b1) virtual void Stop(); };
class InputDevices { public: virtual ~InputDevices(); PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V4(a1) PMR_V4(a2) PMR_V4(a3) PMR_V4(b) virtual ControllerState* Get();
    PMR_V4(c) PMR_V1(d0) PMR_V1(d1) virtual ControllerState* Get2(); };
#endif

enum
{
    kGame_1BC = sizeof(void*) == 8 ? 0x1E0 : 0x1BC,
    kGame_2E9190 = sizeof(void*) == 8 ? 0x37C328 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2E9190,
    kGame_2E95F1 = sizeof(void*) == 8 ? 0x37C79D + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2E95F1
};
class Game
{
public:
    u8 pad0[kGame_1BC];
    ProcessManager m_processManager;
    u8 pad[kGame_2E9190 - kGame_1BC - sizeof(ProcessManager)];
    InputDevices* m_2e9190;
    u8 pad2e9194[kGame_2E95F1 - kGame_2E9190 - sizeof(void*)];
    u8 m_2e95f1;
    void* GetProcess(u32 hash);
    State_Base* GetState(u32 hash);
};

class StateManager
{
public:
    void* pad0[4];
    Game* m_game;
    State_Base* SetNextState(State_Base* next, State_Base* restore);
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || offsetof(StateManager, m_game) == 0x20, "pmr/StateManager.h m_10");
static_assert(offsetof(Game, m_processManager) == kGame_1BC && offsetof(Game, m_2e9190) == kGame_2E9190 && offsetof(Game, m_2e95f1) == kGame_2E95F1,
              "Game.cpp's m_1bc / m_2e90dc (NetStateManager m_state, +0x515)");
#endif

class State_TitleScreen : public State_Base
{
public:
    State_TitleScreen();
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* sm, char* done);
    virtual bool Shutdown(StateManager* sm, State_Base* next);
    virtual ~State_TitleScreen() {}
    void GUIEventManager_Heartbeat();
    u8 m_28;
    u8 pad29[3];
    const char* m_2c;
    int m_30;
    void* m_34;
    u8 pad38[0x48 - 0x38];
    int m_48;
    int m_4c;
    int m_50;
    ProcessTableCopy m_54;
    GameSettings_Process_Game* m_e4;
    int m_e8;
    int m_ec;
    u8 m_f0;
};

PMR_VIEW_SIZE_CHECK(State_TitleScreen, PMR_SIZEOF_State_TitleScreen)
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (offsetof(State_TitleScreen, m_2c) == 0x30 && offsetof(State_TitleScreen, m_30) == 0x38),
              "State_GameManager.cpp's S41C280_Obj writes m_2c / m_30");
#endif

// FUNCTION: PMR 0x0041E520 // PSP: State_TitleScreen::State_TitleScreen()
State_TitleScreen::State_TitleScreen() : State_Base(0x1882BFAC, "StateTitle")
{
    m_2c = 0;
    m_34 = 0;
    m_48 = -1;
}

// FUNCTION: PMR 0x0041DFE0 // PSP: State_TitleScreen::GUIEventManager_Heartbeat()
void State_TitleScreen::GUIEventManager_Heartbeat()
{
}

// FUNCTION: PMR 0x0041E560 // PSP: State_TitleScreen::Initialize(StateManager*, State_Base*)
bool State_TitleScreen::Initialize(StateManager* sm, State_Base* prev)
{
    Game* w = sm->m_game;
    ProcessManager* obj = &w->m_processManager;
    ProcessTable* comp = obj->GetTable();
    FileStreaming_Process* loader = static_cast<ProcessTable_14*>(comp)->m_0;
    __w64 int hud = (__w64 int)w->GetProcess(0x128AB965);
    m_e4 = (GameSettings_Process_Game*)w->GetProcess(0x17E8EF0B);
    if (m_e4->GetCodeVariable(0x19C, 0, 0, 0, 0) == 0)
        m_e4->SetCodeVariable(0x7F9, 0, 1, 0, 0, 0);
    Singleton<Gfx::GFX_Base>::pSingleton->SetProjectionAngle(90.0f);
    Singleton<Gfx::GFX_Base>::pSingleton->SetTextureFunction(0);
    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
    Singleton<Gfx::GFX_Base>::pSingleton->Flush();
    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
    Singleton<Gfx::GFX_Base>::pSingleton->Flush();
    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    m_e4->ResetGame();
    InputDevices* r = w->m_2e9190;
    w->m_2e95f1 = 1;
    if (m_e4->m_34b4)
    {
        if (r->Get2()) r->Get2()->Stop();
    }
    else
    {
        if (r->Get()) r->Get()->Reset();
        if (static_cast<ProcessTable_7C*>(comp)->m_0) static_cast<ProcessTable_7C*>(comp)->m_0->m_e4c = 0;
    }
    m_54.Set(obj);
    obj->AddProcessTo<ProcessTable_2C>(hud, 1);
    obj->AddProcess_41BF80((__w64 int)w->GetProcess(0x17E8C612), 3);
    obj->AddProcessTo<ProcessTable_38>((__w64 int)w->GetProcess(0x128AB90A), 0);
    InterfaceManager_Process* menu = static_cast<ProcessTable_20*>(comp)->m_0;
    if (m_e4->GetCodeVariable(0x19C, 0, 0, 0, 0) == 6 || m_e4->GetCodeVariable(0x19C, 0, 0, 0, 0) == 7)
    {
        m_50 = 0;
        m_4c = 8;
        return true;
    }
    m_50 = 0;
    m_f0 = 0;
    if (prev->m_id == 0x1DFD7B9F)
    {
        u8 ok;
        void* h;
        menu->GetInterfaceCallbackData(&ok, &h);
        loader->RefreshTextures(m_34);
        menu->CreateInterface(h, 0, State_TitleScreen_InterfaceCallback, this);
        menu->ResetInterfaceCallbackData();
        m_4c = 9;
        return true;
    }
    if (m_2c == 0) return false;
    MCPScript* lv = (MCPScript*)m_e4->GetMCP();
    if (lv && lv->m_14)
    {
        int f = loader->LoadDataPack(lv->m_14, 1, lv->m_18, 0, 0);
        void* h = loader->GetScript(loader->InitializeDataPack(f, 1, 1), lv->m_18);
        if (h)
        {
            m_ec = menu->CreateInterface(h, 0, 0, 0);
            m_f0 = 1;
        }
    }
    m_4c = 6;
    return true;
}

// FUNCTION: PMR 0x0041E1D0 // PSP: State_TitleScreen::Heartbeat(StateManager*, char*)
bool State_TitleScreen::Heartbeat(StateManager* sm, char* done)
{
    Game* w = sm->m_game;
    ProcessManager* obj = &w->m_processManager;
    ProcessTable* comp = obj->GetTable();
    FileStreaming_Process* loader = static_cast<ProcessTable_14*>(comp)->m_0;
    ViewManager_Process* hud = (ViewManager_Process*)w->GetProcess(0x128AB965);
    m_e4 = (GameSettings_Process_Game*)w->GetProcess(0x17E8EF0B);
    if (m_4c != 9)
    {
        switch (m_4c)
        {
        case 6:
            if (m_50 != 6)
            {
                m_50 = 6;
                m_e8 = loader->LoadDataPack(m_2c, 1, m_30, 1, 1);
            }
            if (loader->m_10c4 == 0)
            {
                m_4c = 8;
                m_34 = loader->InitializeDataPack(m_e8, 1, 1);
                if (m_34 == 0) return false;
            }
            break;
        case 8:
        {
            m_50 = 8;
            void* h = loader->GetScript(m_34, m_30);
            if (h == 0) return false;
            static_cast<ProcessTable_20*>(comp)->m_0->CreateInterface(h, 0, State_TitleScreen_InterfaceCallback, this);
            m_28 = 0;
            if (m_f0)
            {
                static_cast<ProcessTable_20*>(comp)->m_0->SetState(m_ec, 1);
                m_f0 = 0;
            }
            m_4c = 9;
            break;
        }
        }
    }
    else
    {
        if (m_50 != 9)
        {
            m_50 = 9;
            hud->PauseCameras(1);
            if (hud->GetTotalCameras() == 0) hud->CreateCamera(0, 0, 0, 1.0f);
            MCPScript* lv = (MCPScript*)m_e4->GetMCP();
            if (lv)
            {
                Singleton<Gfx::GFX_Base>::pSingleton->SetEnvironmentMaps(lv->m_34, lv->m_38, lv->m_38, 100.0f, 100.0f, 1);
                Singleton<Gfx::GFX_Base>::pSingleton->SetEnvironmentMapMode(1);
            }
            Singleton<StreamingAudio>::pSingleton->GetStream(0)->Load("oldMidi", 1.0f, AudioStream::FLAG_LOOP);
            Singleton<StreamingAudio>::pSingleton->GetStream(0)->Play();
        }
        if (m_e4->GetCodeVariable(0x198, 0, 0, 0, 0))
        {
            m_e4->SetCodeVariable(0x198, 1, 0, 0, 0, 0);
            m_e4->SetCodeVariable(0xCD, 0, 8, 0, 0, 0);
            m_e4->SetCodeVariable(0xDA, 0, 0, 0, 0, 0);
            m_e4->SetCodeVariable(0x7E9, 0, 0, 0, 0, 0);
            sm->SetNextState(w->GetState(0x1299AD18), w->GetState(0x1299AD18));
        }
    }
    *done = 1;
    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
    obj->Heartbeat(0);
    obj->Render(1);
    GUIEventManager_Heartbeat();
    Singleton<Gfx::GFX_Base>::pSingleton->Flush();
    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    InputDevices* r = w->m_2e9190;
    if (!m_e4->m_34b4)
    {
        if (r->Get()) r->Get()->Reset();
        if (static_cast<ProcessTable_7C*>(comp)->m_0) static_cast<ProcessTable_7C*>(comp)->m_0->m_e4c = 0;
    }
    if (!m_28) m_28 = 1;
    return true;
}

// FUNCTION: PMR 0x0041DFF0 // PSP: State_TitleScreen::Shutdown(StateManager*, State_Base*)
bool State_TitleScreen::Shutdown(StateManager* sm, State_Base* next)
{
    u8 ok;
    void* tmp;
    Game* w = sm->m_game;
    ProcessManager* obj = &w->m_processManager;
    InterfaceManager_Process* menu = static_cast<ProcessTable_20*>(obj->GetTable())->m_0;
    FileStreaming_Process* loader = static_cast<ProcessTable_14*>(obj->GetTable())->m_0;
    Singleton<StreamingAudio>::pSingleton->GetStream(0)->Stop();
    AudioLib_SetAllVoicesState(1, 4);
    AudioLib_SetAllVoicesState(0, 4);
    w->m_2e95f1 = 0;
    if (m_e4->GetCodeVariable(0x198, 0, 0, 0, 0))
    {
        MCPScript* lv = (MCPScript*)m_e4->GetMCP();
        m_e4->SetCodeVariable(0x7E9, 0, 0, 0, 0, 0);
        if (lv && lv->m_30->m_0 && *lv->m_30->m_8 > 1)
        {
            int t;
            do
                t = RandomArraySelection(*lv->m_30->m_8);
            while (t == m_48);
            m_e4->SetProgressionScriptID(m_e4->m_progressionScript, t);
            m_48 = t;
        }
    }
    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
    Singleton<Gfx::GFX_Base>::pSingleton->Flush();
    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
    Singleton<Gfx::GFX_Base>::pSingleton->Flush();
    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    AudioLib_DestroySong();
    AudioLib_SetAllVoicesState(1, 4);
    AudioLib_SetAllVoicesState(0, 4);
    if (m_e4->GetCodeVariable(0x19C, 0, 0, 0, 0) == 6 || m_e4->GetCodeVariable(0x19C, 0, 0, 0, 0) == 7)
        menu->ReleaseAllInterfaces();
    else
    {
        menu->GetInterfaceCallbackData(&ok, &tmp);
        if (!ok)
        {
            menu->ReleaseAllInterfaces();
            loader->ReleaseAllDataPacks(1, 1);
            m_34 = 0;
        }
    }
    obj->PopProcess(&m_54);
    return true;
}

#if !defined(_MSC_VER)
#include "pmr/PackRecords_Script.h"
static_assert(offsetof(MCPScript, m_14) == offsetof(Script_MCP, m_loadingPack) && offsetof(MCPScript, m_18) == offsetof(Script_MCP, m_18) &&
              offsetof(MCPScript, m_30) == offsetof(Script_MCP, m_progScript) && offsetof(MCPScript, m_34) == offsetof(Script_MCP, m_envMap0) &&
              offsetof(MCPScript, m_38) == offsetof(Script_MCP, m_envMap1) && offsetof(MCPTracks, m_8) == offsetof(Script_MCP_ProgScriptHeader, m_script),
              "MCPScript / MCPTracks = pmr/PackRecords_Script.h's Script_MCP / Script_MCP_ProgScriptHeader");
#endif
