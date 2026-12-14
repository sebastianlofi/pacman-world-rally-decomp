#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/CritterLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/SignalConnection.h"
#include "pmr/State_Base.h"
#include "pmr/StateManager.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Color.h"
#include "pmr/GFX_Base.h"
#include "pmr/GameSettings_Process_Game.h"
#include "pmr/Log.h"
#include "pmr/math_util.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/ViewSize.h"
#include "pmr/NetworkProcessView.h"
#include "lib4ad/music.hh"
#include <string.h>
#include <stdio.h>
#include <math.h>

namespace IO
{
class InputManager { public: int GetButtonState(int a, u32 b); void FFPause(int a, u32 b); };
class InputManager_2 { public: void FFPause(int a, bool p); };
}

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

extern "C" void AudioLib_SetAllVoicesState(int a, int b);
extern "C" float TimeHandler_GetSlowMotion();
extern "C" void TimeHandler_SetSlowMotion(float s);

enum
{
    kGame_2DF6D0 = sizeof(void*) == 8 ? 0x370EE0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2DF6D0,
    kGame_2DF72C = sizeof(void*) == 8 ? 0x370F90 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2DF72C,   // ThingSource_Critter
    kGame_2DF7B4 = sizeof(void*) == 8 ? 0x3710A0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2DF7B4,   // ThingSource_Item
    kGame_2DF7E8 = sizeof(void*) == 8 ? 0x371108 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2DF7E8,
    kGame_2E90DC = sizeof(void*) == 8 ? 0x37C1D0 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2E90DC,   // NetStateManager
    kGame_2E9190 = sizeof(void*) == 8 ? 0x37C328 + PMR_GAME_KART_GROWTH + PMR_GAME_CRITTER_GROWTH : 0x2E9190
};
struct C41BB40_E0 {}; struct C41BB40_E1 {}; struct C41BB40_E2 {}; struct C41BB40_E3 {};
struct C41BB40_E4 {}; struct C41BB40_E5 {}; struct C41BB40_E6 {};
#if !defined(_MSC_VER)
struct C41BB40_P08 { void* pad[2]; };
#endif
struct C41BB40_B08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct C41BB40_B20 { __w64 int m_0; };
class C415990_Item;
struct S4158B0_Node { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; void* m_2c; C415990_Item* Create(u32 hash, u8* flag); void Remove(void* p); };
struct C41BB40_B24 { S4158B0_Node* m_0; void* pad[0x18 / 4]; };
struct C41BB40_B40 { __w64 int m_0; void* pad[0x30 / 4]; };
struct GameSettings_Process_Game_8;
struct C41BB40_B74 { GameSettings_Process_Game_8* m_0; void* pad[4 / 4]; };
struct C41BB40_B7C { __w64 int m_0; };
class C41BB40_Comp : public C41BB40_E0, public C41BB40_E1, public C41BB40_E2, public C41BB40_E3,
                     public C41BB40_E4, public C41BB40_E5, public C41BB40_E6,
#if !defined(_MSC_VER)
                     public C41BB40_P08,
#endif

                     public C41BB40_B08, public C41BB40_B20, public C41BB40_B24,
                     public C41BB40_B40, public C41BB40_B74, public C41BB40_B7C
{
};
class ProcessManager
{
public:
    void* pad0[0x1C / 4];
    C41BB40_Comp m_1c;
    C41BB40_Comp* GetComp() { return &m_1c; }
    __w64 int GetB40();
    bool SaveAllProcesses();
    void Heartbeat(int a);
    void* GetProcess(u32 hash);
};
struct S418C00_Info;
struct GameSettings_Process_Game_8
{
    u8 pad0[0x44];
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    u8 IsGamePaused();
    int IsFinished();
    S418C00_Info* GetGameData();
};
class InterfaceManager_Process { public: void PauseAllInterface(int p); int GetTotalActiveInterfaces(); void ReleaseInterface(int handle); int CreateInterface(__w64 int h, __w64 int a, __w64 int b, __w64 int c); };

class GameProcesses;
class Player_Human;
class Player_Manager
{
public:
    Player_Manager() throw();
    void Init(GameProcesses* processes);
    void RemoveAllPlayers();
    void NetInit();
    void NetDestroy();
    void Destroy();
    Player_Human* CreateHumanPlayer(int id, const char* name, u8 remote);
    Player_Human* CreateAIPlayer(int id, const char* name, u8 remote);
#if !defined(_MSC_VER)
    ~Player_Manager();
#endif
    void* data[sizeof(void*) == 8 ? 0x88 / 8 : 0x48 / 4];
};
struct S41C130_Sub { S41C130_Sub() throw(); u8 data[PMR_SIZEOF_WorldCtxBase]; };

class Game;
class InterfaceCallbackData { public: u8 pad0[4]; u16 m_type; u8 m_6; u8 pad7[0x20 - 7]; int m_result; };
class State_Game;
typedef void (*State_GameInputHandler)(InterfaceCallbackData* data, void* user);
struct S418B00_Entry { int m_key; int m_id; int m_handle; };
struct NetLinkP;
class GameSettings_Process_Game_NH;
struct C419A40_Players;
struct S417B90_Game;
class C418C00_Race;
class Thing_PMR_Kart;

class State_Game : public State_Base
{
public:
    State_Game();
#if !defined(_MSC_VER)
    ~State_Game();
#endif
    virtual bool Initialize(StateManager* sm, State_Base* prev);
    virtual bool Heartbeat(StateManager* sm, char* done);
    virtual bool Shutdown(StateManager* sm, State_Base* next);
    virtual bool SaveState();
    virtual bool RestoreState();
    void InterfaceHasEnded(u32 id);
    void HandleInput_PauseOptions(InterfaceCallbackData* e, StateManager* sm);
    void SetUpAI();
    void NetDisconnect();
    void StartupInterface(InterfaceCallbackData* data);
    void HandleInterface(InterfaceCallbackData* m);
    bool InitGame();
    bool GameSettingsPause(ProcessManager* pm, char paused, char hud);
    bool InitMCPGame();
    bool PlayInterfacePack(ProcessManager* pm, char* name, u32 id, void* user);
    void DisplayNetInterface();
    void DestroyNetInterface();
    void ShutdownGame();
    void NetHeartbeat();
    __w64 int GetSessionId();
    GameSettings_Process_Game_NH* GetRoster();
    C419A40_Players* Players();
    __w64 int GetB08();
    __w64 int GetB20();
    GameSettings_Process_Game_8* Rules_418C00();
    C418C00_Race* Race_418C00();
    S417B90_Game* Game_417B90();
    void Call_417C60(State_GameInputHandler h, InterfaceCallbackData* m);
    NetLinkP GetLink();

    StateManager* m_28;
    ProcessManager* m_2c;
    int m_30;
    u8 pad34[0x40 - 0x34];
    Vector m_40;
    u32 m_50;
    S418B00_Entry m_54[8];
    u8 padb4[0xCC - 0xB4];
    int m_cc;
    int m_d0;
    int m_d4[8];
    u16 m_f4;
    u8 m_f6;
    u8 m_f7;
    u8 m_f8;
    u8 m_f9;
    u8 m_fa;
    u8 m_fb;
    short m_fc;
    u8 padfe[2];
    State_GameInputHandler m_100;
    State_GameInputHandler m_104;
    Player_Manager m_108;
    sbi::SignalConnection m_150;
    int m_15c;
    u8 m_160;
    u8 m_161;
    u8 pad162[2];
    int m_164;
    int m_168;
    u8 m_16c;
    u8 m_16d;
    u8 pad16e[2];
    Thing_PMR_Kart* m_170;
    __w64 int m_174;
    __w64 int m_178;
    S41C130_Sub m_17c;
    int m_200;
    u8 m_204;
    u8 pad205[3];
    Game* m_208;
    u8 pad20c[2];
    u8 m_20e;
    u8 pad20f;
    u32 m_210;
    float m_214;
};

struct GameDesc { u32 m_data[8]; };
class NetLobby
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void Host(const char* name, int mode);
    virtual void JoinGame(GameDesc d);
    void Join(GameDesc d);
};

// FUNCTION: PMR 0x004176E0
void NetLobby::Join(GameDesc d)
{
    JoinGame(d);
}

// Views shared by the functions below.
struct S418B00_Set;
class FileStreaming_Process
{
public:
    void StallWhileLoadingThreadRunning();
    int LoadDataPack(int key, int a, int b, int c, int d);
    S418B00_Set* InitializeDataPack(int q, int a, int b);
    void RefreshTextures(S418B00_Set* s);
    __w64 int GetScript(S418B00_Set* s, int id);
    void ReleaseAllDataPacks(int a, int b);
    u32 GetDataPackIDs(char* name, int entry, u32* out, int max, int order);
    int LoadDataPack(const char* name, int a, int b, int c, int d);
};
class C417CC0_Kart;
class ViewManager_Process
{
public:
    int GetTotalCameras();
    void CreateCamera(int view, C417CC0_Kart* k, class Thing_Base* emitter, float f);
    void EnableView(int view, int on);
    void SetPlayerMode(int mode);
    void PauseCameras(char p);
};
class Game_3
{
public:
    void* GetProcess(u32 hash);
    u8 pad0[sizeof(void*) == 8 ? 0x1E0 : 0x1BC];
    State_Base* GetState(u32 hash);
};

// FUNCTION: PMR 0x00417700 // PSP: State_Game::InterfaceHasEnded(unsigned int)
void State_Game::InterfaceHasEnded(u32 id)
{
    for (u32 i = 0; i < m_50; i++)
    {
        if ((u32)m_54[i].m_handle == id)
        {
            for (; i < m_50 - 1; i++)
                m_54[i] = m_54[i + 1];
            m_50--;
        }
    }
}

// FUNCTION: PMR 0x00417770 // PSP: State_Game_InterfaceHasEnded(InterfaceManager_Process*, unsigned int, void*)
void State_Game_InterfaceHasEnded(InterfaceManager_Process* im, unsigned int id, void* user)
{
    ((State_Game*)user)->InterfaceHasEnded(id);
}

// FUNCTION: PMR 0x00417780 // PSP: State_Game::SaveState()
bool State_Game::SaveState()
{
    return m_2c->SaveAllProcesses();
}

struct C417790_E0 {}; struct C417790_E1 {}; struct C417790_E2 {};
struct C417790_Pad { void* pad[sizeof(void*) == 8 ? 0x74 / 4 : 0x70 / 4]; };
class C417790_Racer { public: PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V1(c0) PMR_V1(c1) PMR_V1(c2) PMR_GS_SERIALIZER_SLOTS PMR_V1(c3) PMR_V1(d0) PMR_V1(d1) PMR_V1(d2) virtual void Respawn(); virtual void Pick(u8 a, u8 b); };
struct C417790_B74 { C417790_Racer* m_0; };
class C417790_Comp : public C417790_E0, public C417790_E1, public C417790_E2, public C417790_Pad, public C417790_B74 {};
class C417790_Obj { public: void* pad0[0x1C / 4]; C417790_Comp m_1c; C417790_Comp* GetComp() { return &m_1c; } };
// FUNCTION: PMR 0x00417790 // PSP: State_Game::HandleInput_PauseOptions(InterfaceCallbackData*, StateManager*)
void State_Game::HandleInput_PauseOptions(InterfaceCallbackData* e, StateManager* m)
{
    C417790_E2* c = ((C417790_Obj*)m_2c)->GetComp();
    C417790_B74* b = static_cast<C417790_Comp*>(c);
    C417790_Racer* r = b->m_0;
    switch (e->m_type)
    {
    case 3:
        m_f4 = 0xFFFF;
        break;
    case 7:
        m_f6 = 1;
        m_f7 = e->m_6;
        e->m_result = 4;
        m_f4 = 7;
        break;
    case 8:
        m_f6 = 0;
        m_f7 = e->m_6;
        e->m_result = 4;
        m_f4 = 8;
        break;
    case 9:
        e->m_result = 4;
        m_f4 = 9;
        break;
    case 10:
        e->m_result = 4;
        m_f4 = 10;
        break;
    case 16:
        e->m_result = 4;
        m_f4 = 16;
        break;
    case 5:
        switch (m_f4)
        {
        case 7:
        case 8:
            r->Pick(m_f6, m_f7);
            break;
        case 9:
        {
            Game_3* s = (Game_3*)m->m_10;
            m->SetNextState(s->GetState(0x1882BFAC), s->GetState(0x1299AD18));
        }
            break;
        case 10:
            r->Respawn();
            break;
        case 16:
            m_f8 = 3;
            break;
        }
        break;
    }
}

struct S417930_Mode { u8 pad0[0x2C]; u32 m_2c; };
struct S417930_Fill { void* pad0[2]; u32 m_8; char* m_c; };
class GameSettings_Process_Game_9
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    S417930_Fill* GetGameData();
    u8 pad0[PMR_GS_PROFILEDATA];
    S417930_Mode* m_20e8;
};
struct S417930_E0 {}; struct S417930_E1 {}; struct S417930_E2 {}; struct S417930_E3 {};
struct S417930_E4 {}; struct S417930_E5 {}; struct S417930_E6 {};
#if !defined(_MSC_VER)
struct S417930_P08 { void* pad[2]; };
#endif
struct S417930_B08 { __w64 int m_0; void* pad[8 / 4]; };
struct S417930_B14 { FileStreaming_Process* m_0; void* pad[8 / 4]; };
struct S417930_B20 { void* pad[0x54 / 4]; };
struct S417930_B74 { GameSettings_Process_Game_9* m_0; void* pad[4 / 4]; };
class S417930_Comp : public S417930_E0, public S417930_E1, public S417930_E2, public S417930_E3,
                     public S417930_E4, public S417930_E5, public S417930_E6,
#if !defined(_MSC_VER)
                     public S417930_P08,
#endif

                     public S417930_B08, public S417930_B14, public S417930_B20, public S417930_B74
{
};
class S417930_Obj
{
public:
    void* pad0[0x1C / 4];
    S417930_Comp m_1c;
    S417930_Comp* GetComp() { return &m_1c; }
};
// FUNCTION: PMR 0x00417930 // PSP: State_Game::SetUpAI()
void State_Game::SetUpAI()
{
    if (!((S417930_Obj*)m_2c))
        return;
    S417930_E2* e = ((S417930_Obj*)m_2c)->GetComp();
    GameSettings_Process_Game_9* rules = static_cast<S417930_B74*>(static_cast<S417930_Comp*>(e))->m_0;
    if (!rules->GetCodeVariable(0x7F9, 0, 0, 0, 0))
        return;
    u32 buf[32] = { 0 };
    short n0 = 0;
    short n1 = 8;
    short n2 = 0;
    short n3 = 0;
    FileStreaming_Process* list = static_cast<S417930_B14*>(((S417930_Obj*)m_2c)->GetComp())->m_0;
    u32 cnt = list->GetDataPackIDs(rules->GetGameData()->m_c, 0, buf, 0x20, 2);
    switch (rules->m_20e8->m_2c)
    {
    case 0:
        n0 = 0;
        n1 = 0;
        n2 = 0;
        n3 = 8;
        m_d4[0] = 0;
        break;
    case 1:
        n0 = 0;
        n1 = 0;
        n2 = 4;
        n3 = 4;
        m_d4[0] = 1;
        break;
    case 2:
        n0 = 0;
        n2 = 3;
        n3 = 3;
        m_d4[0] = 2;
        n1 = 2;
        break;
    case 3:
        n0 = 2;
        n2 = 2;
        n3 = 2;
        m_d4[0] = 3;
        n1 = 2;
        break;
    }
    int k = rules->GetCodeVariable(0xDA, 0, 0, 0, 0);
    u32 hi = 0;
    for (u32 i = 0; i < cnt; i++)
        if (buf[i] >= 100)
            hi++;
    u32 m = 8 - k;
    if (m > hi)
        m = hi;
    m_fc = 0;
    if (m > 0)
    {
        short pos = 0;
        for (u32 j = 0; j < 4; j++)
        {
            u32 n = 0;
            int v = 3;
            switch (j)
            {
            case 0: n = n0; v = 3; break;
            case 1: n = n1; v = 2; break;
            case 2: n = n2; v = 1; break;
            case 3: n = n3; v = 0; break;
            }
            for (u32 q = 0; q < n; q++)
            {
                if (m <= 0)
                    break;
                m--;
                m_d4[pos++] = v;
            }
        }
        m_fa = 1;
        m_fc = pos;
    }
    rules->SetCodeVariable(0x7F9, 0, 0, 0, 0, 0);
}

class C417B90_Effect { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Release(); };
class C417B90_Player { public: PMR_V1(a00) PMR_VDTOR_2ND PMR_V1(a01) PMR_V1(a02) PMR_V1(a03) PMR_V4(a1) PMR_V4(a2) PMR_V4(a3) PMR_V4(b) virtual C417B90_Effect* GetEffect(); };
struct S417B90_Race { u8 pad[kGame_2E9190]; C417B90_Player* m_2e9190; };
struct S417B90_Game { u8 pad[PMR_NETPROC_SHUTDOWN]; int m_state; };
inline S417B90_Game* State_Game::Game_417B90()
{
    C41BB40_E6* e = m_2c->GetComp();
    C41BB40_B7C* b = static_cast<C41BB40_Comp*>(e);
    return (S417B90_Game*)b->m_0;
}
// FUNCTION: PMR 0x00417B90 // PSP: State_Game::NetDisconnect()
void State_Game::NetDisconnect()
{
    C417B90_Player* p = ((S417B90_Race*)m_208)->m_2e9190;
    if (p->GetEffect())
        p->GetEffect()->Release();
    if (Game_417B90()->m_state == 0)
        Game_417B90()->m_state = 3;
    m_160 = 0;
    m_15c = 8;
}

// FUNCTION: PMR 0x00417C20 // PSP: State_Game_HandleInput_PauseOptions(InterfaceCallbackData*, void*)
void State_Game_HandleInput_PauseOptions(InterfaceCallbackData* data, void* user)
{
    ((State_Game*)user)->HandleInput_PauseOptions(data, ((State_Game*)user)->m_28);
}

// FUNCTION: PMR 0x00417C40 // PSP: State_Game::StartupInterface(InterfaceCallbackData*)
void State_Game::StartupInterface(InterfaceCallbackData* data)
{
    m_100 = State_Game_HandleInput_PauseOptions;
    m_104 = 0;
}

inline void State_Game::Call_417C60(State_GameInputHandler h, InterfaceCallbackData* m)
{
    if (h)
        h(m, this);
}
// FUNCTION: PMR 0x00417C60 // PSP: State_Game::HandleInterface(InterfaceCallbackData*)
void State_Game::HandleInterface(InterfaceCallbackData* m)
{
    switch (m->m_type)
    {
    case 1:
        Call_417C60(m_104, m);
        break;
    case 3:
        m_100 = State_Game_HandleInput_PauseOptions;
        m_104 = 0;
        Call_417C60(m_100, m);
        break;
    default:
        Call_417C60(m_100, m);
        break;
    }
}

struct C417CC0_E0 {}; struct C417CC0_E1 {}; struct C417CC0_E2 {}; struct C417CC0_E3 {};
struct C417CC0_E4 {}; struct C417CC0_E5 {}; struct C417CC0_E6 {};
struct S417CC0_Item { u8 pad0[8]; void* m_8; short m_c; u8 pade[PMR_VIEW_SIZE(0x48 - 0xE, 0x58 - 0x12)]; void* m_48; };
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S417CC0_Item, m_c) == PMR_VIEW_SIZE(0xC, 0x10)
              && __builtin_offsetof(S417CC0_Item, m_48) == PMR_VIEW_SIZE(0x48, 0x58), "S417CC0_Item: WGX_TileMovable");
#endif
class World_Process
{
public:
    S417CC0_Item* GetTileOfType(int type, int index, int size);
    void World_CreateTile(S417CC0_Item* it, int a);
    u8 pad0[PMR_WORLD_RUNNING];
    u8 m_4c;
};
class C417CC0_Kart
{
public:
    PMR_V1(v0) PMR_VDTOR_2ND PMR_V1(v1) PMR_V1(v2) PMR_V1(v3) PMR_V1(v4)
    virtual bool IsActive();
    u8 pad4[PMR_PLAYER_NEXT - sizeof(void*)];
    C417CC0_Kart* m_1c;
    u8 pad20[PMR_PLAYER_NUM - PMR_PLAYER_NEXT - sizeof(void*)];
    u32 m_4c;
    u8 pad50[4];
    int m_54;
    u8 pad58[PMR_PLAYER_REMOTE - PMR_PLAYER_NUM - 0xC];
    u8 m_60;
};
struct S417CC0_List { u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; C417CC0_Kart* m_2c; };
class Triggers_Process { public: void PauseTACSystem(int a); };
class GameSettings_Process_Game_5
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    void SetPlayerControls();
    u8 pad0[PMR_GS_3BE4];
    int m_3be4;
};
#if !defined(_MSC_VER)
struct C417CC0_P08 { void* pad[2]; };
#endif
struct C417CC0_B08 { void* pad[0x18 / 4]; };
struct C417CC0_B20 { __w64 int m_0; };
struct C417CC0_B24 { S417CC0_List* m_0; void* pad[4 / 4]; };
struct C417CC0_B2C { ViewManager_Process* m_0; void* pad[0x10 / 4]; };
struct C417CC0_B40 { Triggers_Process* m_0; void* pad[0x10 / 4]; };
struct C417CC0_B54 { World_Process* m_0; void* pad[0x1C / 4]; };
struct C417CC0_B74 { GameSettings_Process_Game_5* m_0; void* pad[4 / 4]; };
class C417CC0_Comp : public C417CC0_E0, public C417CC0_E1, public C417CC0_E2, public C417CC0_E3,
                     public C417CC0_E4, public C417CC0_E5, public C417CC0_E6,
#if !defined(_MSC_VER)
                     public C417CC0_P08,
#endif

                     public C417CC0_B08, public C417CC0_B20, public C417CC0_B24, public C417CC0_B2C,
                     public C417CC0_B40, public C417CC0_B54, public C417CC0_B74 {};
class C417CC0_Obj
{
public:
    void* pad0[0x1C / 4];
    C417CC0_Comp m_1c;
    C417CC0_Comp* GetComp() { return &m_1c; }
};
// FUNCTION: PMR 0x00417CC0 // PSP: State_Game::InitGame()
bool State_Game::InitGame()
{
    C417CC0_Comp* c = ((C417CC0_Obj*)m_2c)->GetComp();
    C417CC0_E2* e2 = c;
    GameSettings_Process_Game_5* rules = static_cast<C417CC0_B74*>(static_cast<C417CC0_Comp*>(e2))->m_0;
    World_Process* pool = static_cast<C417CC0_B54*>(c)->m_0;
    C417CC0_E4* e4 = c;
    S417CC0_List* list = static_cast<C417CC0_B24*>(static_cast<C417CC0_Comp*>(e4))->m_0;
    ViewManager_Process* hud = static_cast<C417CC0_B2C*>(c)->m_0;
    m_214 = 1.0f;
    TimeHandler_SetSlowMotion(1.0f);
    short i = 0;
    S417CC0_Item* it;
    for (it = pool->GetTileOfType(1, i, 0x60); it; it = pool->GetTileOfType(1, ++i, 0x60))
        if (it->m_c && it->m_48 && !it->m_8)
            pool->World_CreateTile(it, 1);
    i = 0;
    for (it = pool->GetTileOfType(3, i, 0x40); it; it = pool->GetTileOfType(3, ++i, 0x40))
        if (it->m_c)
            pool->World_CreateTile(it, 1);
    C417CC0_Kart* order[4];
    int n = 0;
    if (!rules->GetCodeVariable(0x198, 0, 0, 0, 0))
    {
        for (C417CC0_Kart* k = list->m_2c; k && n < 4; k = k->m_1c)
        {
            if (k->IsActive() && !k->m_60)
            {
                int j = 0;
                if (n > 0)
                {
                    u32 key = k->m_4c;
                    for (; j < n; j++)
                        if (order[j]->m_4c >= key)
                            break;
                }
                n++;
                for (int m = n - 1; m > j; m--)
                    order[m] = order[m - 1];
                order[j] = k;
            }
        }
    }
    else
    {
        for (C417CC0_Kart* k = list->m_2c; k && n < 1; k = k->m_1c)
        {
            if (!k->m_60)
            {
                order[0] = k;
                n++;
            }
        }
    }
    switch (n)
    {
    case 1: hud->SetPlayerMode(1); break;
    case 2: hud->SetPlayerMode(2); break;
    case 3: hud->SetPlayerMode(4); break;
    case 4: hud->SetPlayerMode(5); break;
    }
    for (int p = 0; p < n; p++)
    {
        C417CC0_Kart* kk = order[p];
        kk->m_54 = p + 1;
        if (p + 1 == 1)
        {
            hud->CreateCamera(1, kk, 0, 1.0f);
            if (n > 1)
                hud->EnableView(1, 1);
        }
        else if (p + 1 == 2)
        {
            hud->CreateCamera(2, kk, 0, 1.0f);
            hud->EnableView(2, 1);
        }
        else if (p + 1 == 3)
        {
            hud->CreateCamera(3, kk, 0, 1.0f);
            hud->EnableView(3, 1);
        }
        else if (p + 1 == 4)
        {
            hud->CreateCamera(4, kk, 0, 1.0f);
            hud->EnableView(4, 1);
        }
    }
    rules->SetPlayerControls();
    m_f8 = 0;
    m_cc = -1;
    m_f9 = 1;
    switch (rules->m_3be4)
    {
    case 2: case 6: case 8:
        if (!rules->GetCodeVariable(0x7EA, 0, 0, 0, 0))
            rules->SetCodeVariable(0x7EA, 0, 60000, 0, 0, 0);
        break;
    case 0: case 1: case 3: case 4: case 5: case 7: case 9: case 10: case 11:
        rules->SetCodeVariable(0x7EA, 0, 0, 0, 0, 0);
        break;
    }
    rules->SetCodeVariable(0x7EB, 0, rules->GetCodeVariable(0x7EA, 0, 0, 0, 0), 0, 0, 0);
    pool->m_4c = 1;
    C417CC0_E1* e1 = ((C417CC0_Obj*)m_2c)->GetComp();
    static_cast<C417CC0_B40*>(static_cast<C417CC0_Comp*>(e1))->m_0->PauseTACSystem(0);
    return true;
}

struct C418020_E0 {}; struct C418020_E1 {}; struct C418020_E2 {}; struct C418020_E3 {};
struct C418020_E4 {}; struct C418020_E5 {}; struct C418020_E6 {};
struct S418020_Game { u8 pad[PMR_THINGMANAGER_PAUSED]; u8 m_5b6; };   // ThingManager_Process::m_paused
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(ThingManager_Process, m_paused) == PMR_THINGMANAGER_PAUSED, "ThingManager_Process::m_paused differs from pmr/ViewSize.h");
#pragma clang diagnostic pop
#endif
class C417CC0_Kart;
class SoundManager { public: void Pause(char p); };
#if !defined(_MSC_VER)
struct C418020_P08 { void* pad[2]; };
#endif
struct C418020_B08 { void* pad[0x18 / 4]; };
struct C418020_B20 { InterfaceManager_Process* m_0; void* pad[8 / 4]; };
struct C418020_B2C { ViewManager_Process* m_0; void* pad[0x2C / 4]; };
struct C418020_B5C { SoundManager* m_0; void* pad[0x20 / 4]; };
struct C418020_B80 { S418020_Game* m_0; };
class C418020_Comp : public C418020_E0, public C418020_E1, public C418020_E2, public C418020_E3,
                     public C418020_E4, public C418020_E5, public C418020_E6,
#if !defined(_MSC_VER)
                     public C418020_P08,
#endif

                     public C418020_B08, public C418020_B20, public C418020_B2C, public C418020_B5C, public C418020_B80 {};
class C418020_Obj
{
public:
    void* pad0[0x1C / 4];
    C418020_Comp m_1c;
    C418020_Comp* GetComp() { return &m_1c; }
};

// FUNCTION: PMR 0x00418020 // PSP: State_Game::GameSettingsPause(ProcessManager*, char, char)
bool State_Game::GameSettingsPause(ProcessManager* pm, char paused, char hud)
{
    C418020_Comp* c = ((C418020_Obj*)m_2c)->GetComp();
    S418020_Game* game = static_cast<C418020_B80*>(c)->m_0;
    SoundManager* snd = static_cast<C418020_B5C*>(c)->m_0;
    ViewManager_Process* fx = static_cast<C418020_B2C*>(c)->m_0;
    C418020_E3* e = c;
    InterfaceManager_Process* h = static_cast<C418020_B20*>(static_cast<C418020_Comp*>(e))->m_0;
    if (paused) {
        m_214 = TimeHandler_GetSlowMotion();
        TimeHandler_SetSlowMotion(1.0f);
    } else
        TimeHandler_SetSlowMotion(m_214);
    fx->PauseCameras(paused);
    snd->Pause(paused);
    ((IO::InputManager_2*&)Singleton<IO::InputManager>::pSingleton)->FFPause(-1, paused != 0);
    if (!paused || hud)
        h->PauseAllInterface(paused);
    Singleton<StreamingAudio>::pSingleton->GetStream(0)->Pause(paused == 1);
    bool r;
    if (paused && !m_204)
        r = true;
    else
        r = false;
    game->m_5b6 = r;
    return r;
}

// FUNCTION: PMR 0x00418130 // PSP: State_Game_GameSettingsPause(ProcessManager*, void*, char, char)
void State_Game_GameSettingsPause(ProcessManager* pm, void* user, char a, char b)
{
    ((State_Game*)user)->GameSettingsPause(pm, a, b);
}

// FUNCTION: PMR 0x00418150 // PSP: State_Game_HandleInterface(InterfaceManager_Process*, InterfaceCallbackData*, void*)
void State_Game_HandleInterface(InterfaceManager_Process* im, InterfaceCallbackData* data, void* user)
{
    ((State_Game*)user)->HandleInterface(data);
}

class CVec4
{
public:
    float x, y, z, w;
    CVec4& operator=(const CVec4& o);
};
class __declspec(align(16)) CVec4A : public CVec4 {};

// Character definition (GetElement result).
struct SuChar
{
    u8 pad0[PMR_TILE(0x20)];
    CVec4 m_20;
    CVec4 m_30;
    void* m_40;
    u8 pad44[PMR_BWCAR(0x78) - PMR_BWCAR(0x40) - sizeof(void*)];
    u8 m_78;
    u8 m_79;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(SuChar, m_20) == PMR_TILE(0x20) && __builtin_offsetof(SuChar, m_40) == PMR_BWCAR(0x40)
              && __builtin_offsetof(SuChar, m_79) == PMR_BWCAR(0x79), "SuChar: WGX_Tile_BW_Car (pmr/ViewSize.h)");
#endif
struct SuOptions { u8 pad0[PMR_WORLDHEADER_PACING]; __w64 int* m_c4; };
class World_Process_MCP
{
public:
    SuOptions* World_GetWorldData();
    u32 GetTotalTilesOfType(u32 key, u32 unused);
    SuChar* GetTileOfType(u32 key, u32 index, u32 unused);
};
class FileStreaming_Process_MCP { public: void GetDataPackIDs(char* a, int b, u32* buf, int n, int c); };
struct SuNetInfo { u8 pad0[PMR_NETPROC_NAME]; char m_name[1]; };

class SuKartIf { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual u32 Get0C(); };
struct SuKartHolder { void* pad0; SuKartIf m_if; };   // GhostKartData: its source base
class SuPad { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void Bind(int k); };
class SuLink
{
public:
    u8 m_busy;
    u8 pad1[3];
    SuKartHolder* m_4;
    SuKartIf* Peer() { return m_4 ? &m_4->m_if : 0; }
};
class GameSettings_Process_Game_MCP
{
public:
    u8 pad0[PMR_GS_STATE(0x34BA)];
    u8 m_34ba;
    u8 pad34bb[PMR_GS_3BE4 - PMR_GS_STATE(0x34BA) - 1];
    int m_3be4;
    u8 pad3be8[PMR_GS_65B8 - PMR_GS_3BE4 - 4];
    int m_humanKarts[0x11];
    int m_aiKarts[8];
    SuLink m_661c;
    u8 pad6624[PMR_GS_GHOST - PMR_GS_GHOSTSTATE - sizeof(SuLink)];
    SuPad m_8bcc;
    SuKartIf* Kart() { return m_661c.Peer(); }
    struct SuSession* GetGameData();
    void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e);
    u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e);
};
struct SuSession { void* pad0[2]; u32 m_8; char* m_c; };

#if defined(_MSC_VER)
typedef u32 SuThingArg;
#else
typedef void* SuThingArg;
#endif
class Player_Human
{
public:
    #if defined(_MSC_VER)
    virtual void V00();
#else
    virtual ~Player_Human();
#endif
    virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual bool IsHuman();
    void SetLocalPlayer(int a);
    void AttachThing(SuThingArg a);
    u8 pad4[PMR_PLAYER_NUM - sizeof(void*)];
    int m_4c;
    u8 pad50[PMR_PLAYERAI_BRAIN - PMR_PLAYER_NUM - 4];
    struct AI_Brain { void SetAIDifficultyScript(__w64 int a, int b, u8 c, u8 d); } m_c0;
};
class Thing_PMR_Kart
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x33)];
    u8 m_33;
    void SetGhostSource(SuKartIf* p);
    void SetGhostSink(SuPad* p);
    void SetGhostKart(bool on);
};
class Thing_PMR_Kart_Manager
{
public:
    void NetDestroy();
    void GameDestroy();
    Thing_PMR_Kart* CreateKart(Player_Human* p, SuChar* c, bool shared);
    Thing_PMR_Kart* CreateLocalKart(Player_Human* p, SuChar* c, int kart, bool shared);
};
class SuNetObj { public: virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10();
    virtual int LocalCount(); };
class SuNet { public: virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10();
    virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16();
    virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22();
    virtual void V23(); virtual void V24();
    virtual SuNetObj* Players(); };
class SuWorld
{
public:
    u8 pad0[kGame_2DF6D0];
    Thing_PMR_Kart_Manager m_2df6d0;
    u8 pad2df6d1[kGame_2E9190 - kGame_2DF6D0 - 1];
    SuNet* m_net;
};

struct SuCompE0 {}; struct SuCompE1 {}; struct SuCompE2 {}; struct SuCompE3 {};
struct SuCompE4 {}; struct SuCompE5 {}; struct SuCompE6 {};
#if !defined(_MSC_VER)
struct SuCompP08 { void* pad[2]; };
#endif
struct SuCompB08 { __w64 int m_0; void* pad[8 / 4]; };
struct SuCompB14 { FileStreaming_Process_MCP* m_0; void* pad[8 / 4]; };
struct SuCompB20 { __w64 int m_0; };
struct SuCompB24 { Players_Process* m_0; void* pad[0x18 / 4]; };
struct SuCompB40 { __w64 int m_0; void* pad[0x10 / 4]; };
struct SuCompB54 { World_Process_MCP* m_0; void* pad[0x1C / 4]; };
struct SuCompB74 { GameSettings_Process_Game_MCP* m_0; void* pad[4 / 4]; };
struct SuCompB7C { SuNetInfo* m_0; };
struct SuCompB80 { ThingManager_Process* m_0; };
class SuComp : public SuCompE0, public SuCompE1, public SuCompE2, public SuCompE3,
               public SuCompE4, public SuCompE5, public SuCompE6,
#if !defined(_MSC_VER)
                     public SuCompP08,
#endif
                     public SuCompB08,
               public SuCompB14, public SuCompB20, public SuCompB24, public SuCompB40,
               public SuCompB54, public SuCompB74, public SuCompB7C, public SuCompB80
{
};
class SuCompOwner
{
public:
    void* pad0[0x1C / 4];
    SuComp m_1c;
    SuComp* GetComp() { return &m_1c; }
};

// FUNCTION: PMR 0x00418160 // PSP: State_Game::InitMCPGame()
bool State_Game::InitMCPGame()
{
    AudioLib_SetAllVoicesState(1, 4);
    AudioLib_SetAllVoicesState(0, 4);
    SuCompE2* e2 = ((SuCompOwner*)m_2c)->GetComp();
    SuCompB74* b74 = static_cast<SuComp*>(e2);
    GameSettings_Process_Game_MCP* settings = b74->m_0;
    SuCompB54* b54 = ((SuCompOwner*)m_2c)->GetComp();
    World_Process_MCP* opts = b54->m_0;
    SuCompE4* e4 = ((SuCompOwner*)m_2c)->GetComp();
    SuCompB24* b24 = static_cast<SuComp*>(e4);
    Players_Process* active = b24->m_0;
    u32 total = opts->GetTotalTilesOfType(0, 0x80);
    u32 max = settings->GetCodeVariable(0xCD, 0, 0, 0, 0);
    u32 humans = settings->GetCodeVariable(0xDA, 0, 0, 0, 0);
    SuCompB14* b14 = ((SuCompOwner*)m_2c)->GetComp();
    FileStreaming_Process_MCP* roster = b14->m_0;
    SuCompE6* e6 = ((SuCompOwner*)m_2c)->GetComp();
    SuCompB7C* b7c = static_cast<SuComp*>(e6);
    SuNetInfo* net = b7c->m_0;
    if (max > total)
        max = total;
    Player_Human* players[20];
    int i;
    for (i = 0; i < 20; i++)
        players[i] = 0;
    if (humans > 0)
    {
        if (net && m_204)
        {
            int k = ((SuWorld*)m_208)->m_net->Players()->LocalCount();
            Player_Human* p = m_108.CreateHumanPlayer(k + 1, net->m_name, 0);
            p->SetLocalPlayer(1);
            players[0] = p;
        }
        else
        {
            for (u32 h = 0; h < humans; h++)
            {
                char name[100];
                sprintf(name, "Player %d", h + 1);
                Player_Human* p = m_108.CreateHumanPlayer(h + 1, name, 0);
                p->SetLocalPlayer(h + 1);
                players[h] = p;
            }
        }
    }
    SetUpAI();
    int ai[16] = { 0 };
    if (m_204)
    {
        if (settings->m_34ba)
        {
            int n = 0;
            for (u32 a = ((SuWorld*)m_208)->m_net->Players()->LocalCount() + humans; a < max; a += humans)
            {
                char name[32];
                _snprintf(name, 0x20, "AI %d", a + 1);
                players[a] = m_108.CreateAIPlayer(a + 1, name, 0);
                ai[n++] = a - humans;
            }
        }
    }
    else
    {
        int n = 0;
        for (u32 a = humans; a < max; a++)
        {
            char name[32];
            _snprintf(name, 0x20, "AI %d", a + 1);
            players[a] = m_108.CreateAIPlayer(a + 1, name, 0);
            ai[n++] = a - humans;
        }
    }
    u32 order[20];
    switch (settings->GetCodeVariable(0x7E9, 0, 0, 0, 0))
    {
    case 4:
        for (i = 0; i < (int)max; i++)
        {
            u32 v = settings->GetCodeVariable(0x7FF, i + 1, 0, 0, 0);
            int j;
            for (j = 0; j < i; j++)
                if (v >= settings->GetCodeVariable(0x7FF, order[j], 0, 0, 0))
                    break;
            for (int k = i - 1; k >= j; k--)
                order[k + 1] = order[k];
            order[j] = i + 1;
        }
        break;
    case 0: case 1: case 2: case 3: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
        for (u32 o = 0; o < max; o++)
            order[o] = max - o;
        break;
    }
    u32 idx = 0;
    u32 buf[32] = { 0 };
    roster->GetDataPackIDs(settings->GetGameData()->m_c, 0, buf, 0x20, 0);
    s16 nextAi = 0;
    u32 round = 1;
    u32 n = max;
    if (settings->m_3be4 == 5)
        n++;
    SuChar* chars[20];
    for (u32 c = 0; c < n; c++)
    {
        chars[c] = 0;
        while (!chars[c])
        {
            if (idx >= total)
            {
                idx = 0;
                round++;
            }
            chars[c] = opts->GetTileOfType(0, idx++, 0x80);
            if (chars[c] && round <= 8 && chars[c]->m_79 != round)
                chars[c] = 0;
        }
    }
    SuChar* last = 0;
    for (u32 s = 0; s < max; s++)
    {
        Player_Human* p = players[s];
        if (!p)
            continue;
        int slot = 0;
        bool human = p->IsHuman();
        int pos = -1;
        for (int q = 0; q < (int)max; q++)
        {
            if (order[q] == p->m_4c)
            {
                pos = q;
                break;
            }
        }
        SuChar* ch = chars[pos];
        Thing_PMR_Kart* kart;
        if (!ch->m_40)
        {
            int k;
            if (human)
            {
                k = settings->m_humanKarts[p->m_4c];
                if (m_16c && &settings->m_8bcc)
#if defined(_MSC_VER)
                    settings->m_8bcc.Bind(k);
#else
                {
                    SuPad* volatile pad = &settings->m_8bcc;
                    pad->Bind(k);
                }
#endif
            }
            else
            {
                slot = ai[nextAi++];
                k = settings->m_aiKarts[slot];
            }
            kart = ((SuWorld*)m_208)->m_2df6d0.CreateLocalKart(p, ch, k, 0);
        }
        else
        {
            kart = ((SuWorld*)m_208)->m_2df6d0.CreateKart(p, ch, 0);
        }
        if (human)
        {
            if (m_16c)
            {
                if (settings->Kart() && m_16d)
                {
                    kart->m_33 |= 8;
                    kart->SetGhostSource(settings->Kart());
                }
                else
                {
                    kart->SetGhostSink(&settings->m_8bcc);
                }
                last = ch;
            }
            settings->SetCodeVariable(0x3E9, 0, p->m_4c, 0, 0, 0);
        }
        else if (ch->m_78)
        {
            int skill = 0;
            __w64 int value = 0;
            u8 hard = 0;
            switch (m_d4[slot])
            {
            case 0:
                value = opts->World_GetWorldData()->m_c4[1];
                break;
            case 1:
                value = opts->World_GetWorldData()->m_c4[2];
                skill = 10;
                break;
            case 2:
                hard = 1;
                value = opts->World_GetWorldData()->m_c4[3];
                skill = 50;
                break;
            case 3:
                hard = 1;
                skill = 100;
                value = opts->World_GetWorldData()->m_c4[4];
                break;
            }
            p->m_c0.SetAIDifficultyScript(value, skill, hard, humans == 1 && (s == 3 || s == 4 || s == 5 || s == 6));
        }
    }
    m_170 = 0;
    if (m_16c && settings->m_661c.m_4 && &settings->m_661c.m_4->m_if && !m_16d)
    {
        u32 k = settings->Kart()->Get0C();
        SuChar* ch = chars[1];
        CVec4A pos;
        pos.CVec4::operator=(ch->m_20);
        CVec4A dir;
        dir.CVec4::operator=(ch->m_30);
        ch->m_20 = last->m_20;
        ch->m_30 = last->m_30;
        if (k <= 0 && ch->m_40)
            m_170 = ((SuWorld*)m_208)->m_2df6d0.CreateKart(0, ch, 1);
        else
            m_170 = ((SuWorld*)m_208)->m_2df6d0.CreateLocalKart(0, ch, k, 1);
        ch->m_20 = pos;
        ch->m_30 = dir;
        if (m_170)
        {
            m_170->SetGhostSource(settings->Kart());
            m_170->SetGhostKart(1);
        }
    }
    if ((u32)active->GetHumanCount() <= 1)
    {
        SuCompB80* b80 = ((SuCompOwner*)m_2c)->GetComp();
        SuThingArg d = (SuThingArg)b80->m_0->CreateThing(0, 0x1299AC6C, 0);
        if (!(u32)active->GetHumanCount() && !settings->GetCodeVariable(0x198, 0, 0, 0, 0))
        {
            Player_Human* p = m_108.CreateHumanPlayer(1, "Player 1", 0);
            p->SetLocalPlayer(1);
            p->AttachThing(d);
        }
    }
    return InitGame();
}

struct S418B00_Set { u8 pad[PMR_DATAPACK_TEXCOUNT]; u32 m_count; u16* m_ids; };
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(S418B00_Set, m_ids) == PMR_DATAPACK_TEXCOUNT + 4, "S418B00_Set: DataPack::m_tex");
#endif
struct C418B00_E0 {}; struct C418B00_E1 {}; struct C418B00_E2 {}; struct C418B00_E3 {};
struct C418B00_Pad8 { void* pad[sizeof(void*) == 8 ? 5 : 4]; };
struct C418B00_B14 { FileStreaming_Process* m_0; void* pad[8 / 4]; };
struct C418B00_B20 { InterfaceManager_Process* m_0; };
class C418B00_Comp : public C418B00_E0, public C418B00_E1, public C418B00_E2, public C418B00_E3,
                     public C418B00_Pad8, public C418B00_B14, public C418B00_B20 {};
class C418B00_Obj
{
public:
    void* pad0[0x1C / 4];
    C418B00_Comp m_1c;
    C418B00_Comp* GetComp() { return &m_1c; }
};
// FUNCTION: PMR 0x00418B00 // PSP: State_Game::PlayInterfacePack(ProcessManager*, char*, unsigned int, void*)
bool State_Game::PlayInterfacePack(ProcessManager* pm, char* name, u32 id, void* user)
{
    FileStreaming_Process* proc = static_cast<C418B00_B14*>(((C418B00_Obj*)m_2c)->GetComp())->m_0;
    C418B00_E3* e = ((C418B00_Obj*)m_2c)->GetComp();
    C418B00_B20* b = static_cast<C418B00_Comp*>(e);
    InterfaceManager_Process* sp = b->m_0;
    proc->StallWhileLoadingThreadRunning();
    int q = proc->LoadDataPack(name, 1, id, 0, 1);
    S418B00_Set* s = proc->InitializeDataPack(q, 1, 1);
    if (!s)
        return false;
    for (u32 i = 0; i < s->m_count; i++)
        Singleton<Gfx::GFX_Base>::pSingleton->UnloadTexture(s->m_ids[i]);
    proc->RefreshTextures(s);
    __w64 int h = proc->GetScript(s, id);
    if (!h)
        return false;
    m_54[m_50].m_key = (int)name;
    m_54[m_50].m_id = id;
    m_54[m_50].m_handle = sp->CreateInterface(h, 0, 0, 0);
    m_50++;
    return true;
}

struct S418C00_Info { void* m_0; __w64 int m_kart; };
class C418C00_Race { public: int AddRacer(__w64 int kart, void* a, void* b, State_Game* who); void SetPosition(int id, int pos); };
inline GameSettings_Process_Game_8* State_Game::Rules_418C00()
{
    C41BB40_E2* e = m_2c->GetComp();
    C41BB40_B74* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}
inline C418C00_Race* State_Game::Race_418C00()
{
    C41BB40_E3* e = m_2c->GetComp();
    C41BB40_B20* b = static_cast<C41BB40_Comp*>(e);
    return (C418C00_Race*)b->m_0;
}
// FUNCTION: PMR 0x00418C00 // PSP: State_Game::DisplayNetInterface()
void State_Game::DisplayNetInterface()
{
    if (m_d0 != -1 || Rules_418C00()->IsGamePaused() || Rules_418C00()->IsFinished())
        return;
    C418C00_Race* race = Race_418C00();
    GameSettings_Process_Game_8* rules = Rules_418C00();
    if (race && rules)
    {
        S418C00_Info* info = rules->GetGameData();
        if (info)
        {
            m_d0 = race->AddRacer(info->m_kart, 0, 0, this);
            race->SetPosition(m_d0, -1);
        }
    }
}

// FUNCTION: PMR 0x00418CD0 // PSP: State_Game::DestroyNetInterface()
void State_Game::DestroyNetInterface()
{
    if (m_d0 != -1)
    {
        C41BB40_E3* e = m_2c->GetComp();
        C41BB40_B20* b = static_cast<C41BB40_Comp*>(e);
        ((InterfaceManager_Process*)b->m_0)->ReleaseInterface(m_d0);
        m_d0 = -1;
    }
}

// FUNCTION: PMR 0x00418D20 // PSP: State_Game::State_Game()
State_Game::State_Game() : State_Base(0x1299AD16, "StateGame")
{
    m_200 = 0;
    m_30 = 0;
    m_fa = 0;
    m_fc = 0;
}

// FUNCTION: PMR 0x00418D90 // PSP: State_Game_PlayInterfacePack(ProcessManager*, char*, unsigned int, void*)
void State_Game_PlayInterfacePack(ProcessManager* pm, char* name, unsigned int id, void* user)
{
    ((State_Game*)user)->PlayInterfacePack(pm, name, id, user);
}

extern "C" void AudioLib_SetAllVoicesState(int a, int b);
struct S418E00_Info { u8 pad[PMR_WORLDHEADER_MUSIC]; __w64 int m_4c; };
struct S418DB0_State { u8 pad[PMR_WORLD_RUNNING]; u8 m_4c; S418E00_Info* F44A970(); };
struct S418DB0_Pad54 { void* pad[0x54 / 4]; };
struct S418DB0_B54 { S418DB0_State* m_0; };
class S418DB0_Comp : public S418DB0_Pad54, public S418DB0_B54 {};
class S418DB0_Obj
{
public:
    void* pad0[0x1C / 4];
    S418DB0_Comp m_1c;
    S418DB0_Comp* GetComp() { return &m_1c; }
    void F49DC90();
};
class S418E00_Entry { public: void F4446D0(int a, int b); };
class Game_6 { public: S418E00_Entry* GetProcess(u32 hash); };
class S418E00_Stream { public: void Play(); void Stop(); };
class StreamingAudio_3 { public: S418E00_Stream* GetStream(int i); };
class C418DB0_Iface { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Reset(); };
// FUNCTION: PMR 0x00418DB0 // PSP: State_Game::ShutdownGame()
void State_Game::ShutdownGame()
{
    S418DB0_B54* b = ((S418DB0_Obj*)m_2c)->GetComp();
    b->m_0->m_4c = 0;
    ((C418DB0_Iface&)m_150).Reset();
    m_108.RemoveAllPlayers();
    DestroyNetInterface();
    AudioLib_SetAllVoicesState(1, 4);
    AudioLib_SetAllVoicesState(0, 4);
}

// FUNCTION: PMR 0x00418E00 // PSP: State_Game::RestoreState()
bool State_Game::RestoreState()
{
    S418E00_Entry* e = ((Game_6*)m_208)->GetProcess(0x17E8EF0B);
    e->F4446D0(0, 0);
    ShutdownGame();
    ((S418DB0_Obj*)m_2c)->F49DC90();
    bool r = InitMCPGame();
    S418DB0_B54* b = ((S418DB0_Obj*)m_2c)->GetComp();
    if (b->m_0->F44A970()->m_4c != 0)
    {
        ((StreamingAudio_3*)Singleton<StreamingAudio>::pSingleton)->GetStream(0)->Stop();
        ((StreamingAudio_3*)Singleton<StreamingAudio>::pSingleton)->GetStream(0)->Play();
    }
    m_f9 = 1;
    m_fb = 0;
    return r;
}

struct CompE0 {}; struct CompE1 {}; struct CompE2 {}; struct CompE3 {};
struct CompE4 {}; struct CompE5 {}; struct CompE6 {};
#if !defined(_MSC_VER)
struct CompP08 { void* pad[2]; };
#endif
struct CompB08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct CompB20 { __w64 int m_0; };
struct CompB24 { __w64 int m_0; void* pad[0x18 / 4]; };
struct CompB40 { __w64 int m_0; void* pad[0x30 / 4]; };
struct CompB74 { __w64 int m_0; void* pad[4 / 4]; };
struct CompB7C { __w64 int m_0; };
class Comp : public CompE0, public CompE1, public CompE2, public CompE3, public CompE4, public CompE5,
             public CompE6,
#if !defined(_MSC_VER)
             public CompP08,
#endif
             public CompB08, public CompB20, public CompB24, public CompB40, public CompB74,
             public CompB7C
{
};
class CompOwner
{
public:
    void* pad0[0x1C / 4];
    Comp m_1c;
    Comp* GetComp() { return &m_1c; }
};

class SessionEntry
{
public:
#if defined(_MSC_VER)
    virtual void V0();
    virtual GameDesc* GetDesc(GameDesc* out);
#else
    virtual ~SessionEntry();
    virtual GameDesc GetEndPoint() const;
    GameDesc* GetDesc(GameDesc* out) { *out = GetEndPoint(); return out; }
#endif
    virtual const char* GetName();
    u8 m_4[0xB0 - 4];
};
struct MatchMaker
{
    void Refresh();
    u8 pad0[PMR_MATCHMAKER_ACTIVE];
    __w64 int m_active;
    u8 pad14[PMR_MATCHMAKER_SESSIONS - PMR_MATCHMAKER_ACTIVE - sizeof(__w64 int)];
    SessionEntry m_entries[20];
    u32 m_count;
};
struct Session
{
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    MatchMaker m_list;
    MatchMaker* GetList() { return m_list.m_active ? &m_list : 0; }
    u8 pad[PMR_NETPROC_SHUTDOWN - PMR_NETPROC_MATCHMAKER - sizeof(MatchMaker)];
    int m_e4c;
};

class NetCall { public: virtual void V0(); PMR_VDTOR_2ND virtual void Run(); };
class NetStep
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void Begin();
    virtual void Commit();
    virtual void V09(); virtual void V10(); virtual void V11();
    virtual int GetState();
    virtual void V13();
    virtual void Accept();
    virtual void Start();
    virtual void V16();
    virtual void Finish();
};
class NetIface
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual NetCall* Connect();
    virtual void V20();
    virtual NetLobby* Lobby();
    virtual void V22();
    virtual NetStep* StepA();
    virtual NetStep* StepB();
    virtual NetStep* StepC();
    virtual NetStep* StepD();
    virtual void V27();
    virtual NetStep* StepE();
    virtual NetStep* StepF();
};
class NetPeer { public: virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual bool IsReady(); };
struct NetHostPad { u8 pad[0x10]; };
class NetHost : public NetHostPad, public NetPeer {};
struct NetLink
{
    NetHost* GetHost();
    u8 pad0[PMR_NSM_DISABLEDSTATE];
    NetPeer m_peer;
    u8 pad8[PMR_NSM_STATEID - PMR_NSM_DISABLEDSTATE - sizeof(void*)];
    int m_state;
    NetIface* m_iface;
};
struct LinkA { void Reset(); };
struct LinkB { void Reset(); };
struct LinkC { void Reset(); };
struct LinkD { void Reset(); };
struct NetWorld
{
    u8 pad0[kGame_2DF6D0];
    LinkA m_2df6d0; u8 pad1[kGame_2DF72C - kGame_2DF6D0 - 1];
    LinkB m_2df72c; u8 pad2[kGame_2DF7B4 - kGame_2DF72C - 1];
    LinkD m_2df7b4; u8 pad3[kGame_2DF7E8 - kGame_2DF7B4 - 1];
    LinkC m_2df7e8; u8 pad4[kGame_2E90DC - kGame_2DF7E8 - 1];
    NetLink m_link;
};
struct GameSettings_Process_Game_NH { int HasPlayers(); void Start(); };
struct NetLinkP { NetLink* p; };    // link handle, returned by value
extern "C" int TimeGetTime();

inline NetLinkP State_Game::GetLink()
{
    NetLinkP r;
    r.p = &((NetWorld*)m_208)->m_link;
    return r;
}
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(CompOwner, m_1c) == 0x38
              && sizeof(CompP08) + sizeof(CompB08) + sizeof(CompB20) + sizeof(CompB24) + sizeof(CompB40) + sizeof(CompB74) == 0xF8), "CompOwner: GetSessionId's +0x7C slot natively (unit_00410000.cpp's C41BB40_Comp)");
#endif
inline __w64 int State_Game::GetSessionId()
{
    CompE6* e = ((CompOwner*)m_2c)->GetComp();
    CompB7C* b = static_cast<Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x00418ED0 // PSP: State_Game::NetHeartbeat()
void State_Game::NetHeartbeat()
{
    Session* session = (Session*)GetSessionId();
    NetLink* link = GetLink().p;
    NetIface* iface = GetLink().p->m_iface;
    int state = GetLink().p->m_state;
    if (m_15c && session && session->m_e4c)
        NetDisconnect();
    switch (m_15c) {
    case 1:
        DisplayNetInterface();
        if (!m_160) {
            iface->Connect()->Run();
            m_160 = 1;
        }
        if (state == 1) {
            m_168 = 5;
            m_164 = 0;
            m_160 = 0;
            m_15c = 2;
        }
        break;
    case 2:
        DisplayNetInterface();
        switch (state) {
        case 0:
            m_15c = 8;
            break;
        case 1:
            if (!m_160 && TimeGetTime() >= m_164) {
                NetLobby* lobby = iface->Lobby();
                MatchMaker* list = session->GetList();
                bool found = false;
                if (list->m_count > 0) {
                    for (int i = 0; !found; i++) {
                        if (i >= (int)list->m_count)
                            break;
                        SessionEntry* e = &list->m_entries[i];
                        if (_stricmp(e->GetName(), "__nettest") == 0) {
                            GameDesc d;
                            lobby->Join(*e->GetDesc(&d));
                            found = true;
                            m_160 = 1;
                        }
                    }
                    if (found)
                        break;
                }
                if (m_168 > 0) {
                    list->Refresh();
                    m_164 = TimeGetTime() + 1000;
                    m_168--;
                } else {
                    lobby->Host("__nettest", 2);
                    m_160 = 1;
                }
            }
            break;
        case 2:
            m_15c = 3;
            m_160 = 0;
            break;
        }
        break;
    case 3:
        DisplayNetInterface();
        switch (state) {
        case 0:
        case 1:
            NetDisconnect();
            break;
        case 2:
            if (!m_160) {
                if (link->m_peer.IsReady())
                    iface->StepA()->Begin();
                else if (!link->GetHost()->IsReady())
                    break;
                iface->StepB()->Commit();
                m_160 = 1;
            }
            break;
        case 3:
            m_15c = 4;
            m_160 = 0;
            break;
        }
        break;
    case 4:
        DisplayNetInterface();
        switch (state) {
        case 0:
        case 1:
        case 2:
            NetDisconnect();
            break;
        case 3:
            if (m_161 && link->m_peer.IsReady() && iface->StepC()->GetState() == 2) {
                iface->StepD()->Accept();
                m_160 = 1;
            }
            break;
        case 4:
            m_15c = 5;
            m_160 = 0;
            break;
        }
        break;
    case 5:
        DisplayNetInterface();
        if (state == 4) {
            if (!m_160) {
                m_108.NetInit();
                ((NetWorld*)m_208)->m_2df6d0.Reset();
                ((NetWorld*)m_208)->m_2df72c.Reset();
                ((NetWorld*)m_208)->m_2df7e8.Reset();
                ((NetWorld*)m_208)->m_2df7b4.Reset();
                GetRoster()->Start();
                m_160 = 1;
                iface->StepE()->Start();
            }
        } else if (state == 5) {
            InitMCPGame();
            DestroyNetInterface();
            m_15c = 6;
            m_160 = 0;
        } else {
            NetDisconnect();
        }
        break;
    case 6:
        if (state == 5) {
            if (GetRoster()->HasPlayers()) {
                link->m_iface->StepF()->Finish();
                m_15c = 7;
            }
        } else {
            NetDisconnect();
        }
        break;
    case 7:
        if (state == 0)
            NetDisconnect();
        else if (state == 1)
            NetDisconnect();
        break;
    case 8:
        if (session->m_e4c)
            DisplayNetInterface();
        break;
    }
}

struct SettingsEntryInfo { u8 pad0[4]; int m_4; };
struct SettingsEntry { void* m_0; u32 m_4; void* m_8; const char* m_c; int m_10; const char* m_14; int m_18; u32 m_1c; void* m_20;
    const char* m_24; const char* m_28; u32 m_2c; SettingsEntryInfo* m_30; };
class SettingsPeer { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual int IsLocal(); };
struct SettingsPeerHolder { void* pad0; SettingsPeer m_peer; };   // GhostKartData: its source base
class SettingsLink
{
public:
    u8 m_busy;
    u8 pad1[3];
    SettingsPeerHolder* m_4;
    SettingsPeer* Peer() { return m_4 ? &m_4->m_peer : 0; }
    void Reset();
};
typedef void (*RaceCallback)(void* user);
class GameSettings_Process_Game_IN
{
public:
    #if defined(_MSC_VER)
    virtual void V00();
#else
    virtual ~GameSettings_Process_Game_IN();
#endif
    virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); PMR_GS_SERIALIZER_SLOTS virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16();
    virtual void Apply();
    SettingsEntry* GetMCP();
    void GetLoadedProgression(u32* a, u32* b);
    void PauseGame(int a, int b);
    void ResetCurrentLevel();
    void SetCallback(RaceCallback f, void* user);
    void SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e);
    u32 GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e);
    u8 pad4[PMR_GS_STATE(0x34B4) - sizeof(void*)];
    u8 m_34b4;
    u8 pad34b5[PMR_GS_GHOSTSTATE - PMR_GS_STATE(0x34B4) - 1];
    SettingsLink m_661c;
    u8 pad6624[PMR_GS_GHOSTSLOT - PMR_GS_GHOSTSTATE - sizeof(SettingsLink)];
    u32 m_b174;
};

struct GameOptions
{
    u8 pad0[PMR_WORLDHEADER_MUSIC]; __w64 int m_track; u8 m_50; u8 pad51[PMR_WORLDHEADER_SKY - PMR_WORLDHEADER_50 - 1];
    u16 m_64; u8 pad66[PMR_WORLDHEADER_PACING - PMR_WORLDHEADER_SKY - 2]; int* m_c4;
};
class World_Process_IN { public: GameOptions* World_GetWorldData(); };

struct RaceCompE0 {}; struct RaceCompE1 {}; struct RaceCompE2 {}; struct RaceCompE3 {};
struct RaceCompE4 {}; struct RaceCompE5 {}; struct RaceCompE6 {};
#if !defined(_MSC_VER)
struct RaceCompP08 { void* pad[2]; };
#endif
struct RaceCompB08 { __w64 int m_0; void* pad[0x14 / 4]; };
struct RaceCompB20 { __w64 int m_0; };
struct RaceCompB24 { __w64 int m_0; void* pad[0x18 / 4]; };
struct RaceCompB40 { __w64 int m_0; void* pad[0x10 / 4]; };
struct RaceCompB54 { World_Process_IN* m_0; void* pad[0x1C / 4]; };
struct RaceCompB74 { GameSettings_Process_Game_IN* m_0; void* pad[4 / 4]; };
struct RaceCompB7C { __w64 int m_0; };
class RaceComp : public RaceCompE0, public RaceCompE1, public RaceCompE2, public RaceCompE3,
                 public RaceCompE4, public RaceCompE5, public RaceCompE6,
#if !defined(_MSC_VER)
                     public RaceCompP08,
#endif
                     public RaceCompB08,
                 public RaceCompB20, public RaceCompB24, public RaceCompB40, public RaceCompB54,
                 public RaceCompB74, public RaceCompB7C
{
};
struct RaceData { __w64 unsigned int w[0x23]; };
class RaceCompOwner
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x1C : 0x10];
    int m_10;
    u8 pad14[sizeof(void*) == 8 ? 0x18 : 8];
    RaceComp m_1c;
    RaceComp* GetComp() { return &m_1c; }
    const RaceData& Data() const { return *(const RaceData*)&m_1c; }
    __w64 int GetB40();
    bool Start68(__w64 int a, int b);
    bool Start38(__w64 int a, int b);
    bool Start78(__w64 int a, int b);
    bool Start70(__w64 int a, int b);
    bool Start0C(__w64 int a, int b);
    bool Start4C(__w64 int a, int b);
    bool Start44(__w64 int a, int b);
    bool Start50(__w64 int a, int b);
    bool Start2C(__w64 int a, int b);
    bool Start34(__w64 int a, int b);
    bool Start60(__w64 int a, int b);
    bool StartSlot(__w64 int a, int b);
    bool StartC000(__w64 int a, int b);
    bool StartC080(__w64 int a, int b);
};
struct RaceDataCopy
{
    RaceData m_data;
    int m_8c;
    void Set(const RaceCompOwner* c) { m_data = c->Data(); m_8c = c->m_10; }
};

class NavPoints_Process { public: void SetRaceTrackSupport(bool on); };
class RaceHud { public: void SetCallback(RaceCallback f, void* user); };
class RaceCam { public: void SetCallback(RaceCallback f, void* user); };
class Lights_Process { public: void SetTexture(u16 track); };
class RaceLinkA { public: void Reset(); };

class NetCallR { public: virtual void V0(); virtual void Run(); };
class NetStepR
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13();
    virtual void Accept();
};
class NetIfaceR
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18();
    virtual NetCallR* Connect();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25();
    virtual NetStepR* StepD();
    virtual void V27();
    virtual NetStepR* StepE();
};
class NetPeerR
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17();
    virtual bool IsReady();
};
struct NetLinkR
{
    u8 pad0[PMR_NSM_DISABLEDSTATE];
    NetPeerR m_peer;
    u8 pad8[PMR_NSM_STATE - PMR_NSM_DISABLEDSTATE - sizeof(void*)];
    NetIfaceR* m_iface;
};
struct NetSessionR { u8 pad0[PMR_NETPROC_SHUTDOWN]; int m_e4c; };

class Game_IN
{
public:
    void* GetProcess(u32 hash);
    u8 pad0[sizeof(void*) == 8 ? 0x1E0 : 0x1BC];
    RaceCompOwner m_1bc;
    u8 pad[kGame_2DF6D0 - (sizeof(void*) == 8 ? 0x1E0 : 0x1BC) - sizeof(RaceCompOwner)];
    RaceLinkA m_2df6d0;
    u8 pad2[kGame_2E90DC - kGame_2DF6D0 - 1];
    NetLinkR m_link;
};

struct Fade32 { union { u32 m_all; struct { u8 r, g, b, a; }; }; };
namespace Gfx_IN { class GFX_Base
{
public:
    void SetOverlay(Fade32 c, int frames, int dir);
    void SetTextureFunction(int a);
    void SetProjectionAngle(float deg);
    void SetCameraMatrix(const void* c);
    void SetEnvironmentMapMode(int on);
}; }
inline StreamingAudio* Music() { return Singleton<StreamingAudio>::pSingleton; }
class RaceStrings { public: virtual void V0(); virtual void V1(); virtual bool Has(const char* key); };
namespace sbi { class CmdLine { public: static CmdLine* s_pInstance; }; }
#if defined(_MSC_VER)
extern "C" void GeometryHandler_Init(int on);
#else
void GeometryHandler_Init(u8 mode);
#endif

// FUNCTION: PMR 0x004193C0 // PSP: State_Game::Initialize(StateManager*, State_Base*)
bool State_Game::Initialize(StateManager* ctx, State_Base* unused)
{
    Game_IN* w = (Game_IN*)ctx->m_10;
    bool ok = false;
    m_208 = (Game*)w;
    m_fb = 0;
    m_214 = 1.0f;
    m_d0 = -1;
    m_16c = 0;
    m_16d = 0;
    m_170 = 0;
    if (!w)
        goto done;
    {
        m_2c = (ProcessManager*)&w->m_1bc;
        m_28 = ctx;
        GeometryHandler_Init(1);
        ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetEnvironmentMapMode(1);
        RaceDataCopy* d = (RaceDataCopy*)&m_174;
        d->Set((RaceCompOwner*)m_2c);
        NavPoints_Process* proc = (NavPoints_Process*)((Game_IN*)m_208)->GetProcess(0x128BA3DA);
        RaceCompE2* e2 = ((RaceCompOwner*)m_2c)->GetComp();
        RaceCompB74* b74 = static_cast<RaceComp*>(e2);
        GameSettings_Process_Game_IN* settings = b74->m_0;
        RaceCompB54* b54 = ((RaceCompOwner*)m_2c)->GetComp();
        World_Process_IN* options = b54->m_0;
        m_108.Init((GameProcesses*)((RaceCompOwner*)m_2c)->GetComp());
        ((Game_IN*)m_208)->m_2df6d0.Reset();
        if (settings->GetCodeVariable(0x198, 0, 0, 0, 0)) {
            SettingsEntry* entry = settings->GetMCP();
            if (entry)
                m_210 = entry->m_30->m_4 - 1;
            else
                m_210 = 119999;
        } else {
            m_210 = 0;
        }
        settings->ResetCurrentLevel();
        GameOptions* o = options->World_GetWorldData();
        if (*o->m_c4 != -1)
            settings->SetCodeVariable(0x7E9, 0, *o->m_c4, 0, 0, 0);
        switch (settings->GetCodeVariable(0x7E9, 0, 0, 0, 0)) {
        case 1: case 2: case 3: case 6: case 7: case 8:
            proc->SetRaceTrackSupport(false);
            break;
        case 0: case 4: case 5: case 9: case 10: case 11:
            proc->SetRaceTrackSupport(true);
            break;
        }
        if (!((RaceCompOwner*)m_2c)->Start68((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB8F3), 1))
            goto done;
        if (!((RaceCompOwner*)m_2c)->StartSlot((__w64 int)((Game_IN*)m_208)->GetProcess(0x17E8C612), 3))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start38((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB90A), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start78((__w64 int)((Game_IN*)m_208)->GetProcess(0x128B5550), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start70((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB8F7), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start0C((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB8F2), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start4C((__w64 int)((Game_IN*)m_208)->GetProcess(0x128B2D7F), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start44((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB8F4), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start50((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB8F1), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start2C((__w64 int)((Game_IN*)m_208)->GetProcess(0x128AB965), 1))
            goto done;
        if (!((RaceCompOwner*)m_2c)->Start34((__w64 int)((Game_IN*)m_208)->GetProcess(0x128BA3DA), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->StartC000((__w64 int)((Game_IN*)m_208)->GetProcess(0x128C3ECC), 0))
            goto done;
        if (!((RaceCompOwner*)m_2c)->StartC080((__w64 int)((Game_IN*)m_208)->GetProcess(0x17E9FFC2), 0))
            goto done;
        RaceHud* hud = (RaceHud*)GetB20();
        RaceCam* cam = (RaceCam*)GetB08();
        ((Triggers_Process*)((RaceCompOwner*)m_2c)->GetB40())->PauseTACSystem(1);
        settings->Apply();
        hud->SetCallback((RaceCallback)State_Game_InterfaceHasEnded, this);
        settings->SetCallback((RaceCallback)State_Game_GameSettingsPause, this);
        cam->SetCallback((RaceCallback)State_Game_PlayInterfacePack, this);
        if (options->World_GetWorldData()->m_50) {
            if (!((RaceCompOwner*)m_2c)->Start60((__w64 int)((Game_IN*)m_208)->GetProcess(0x128B54A1), 0))
                goto done;
        }
        Lights_Process* sky = (Lights_Process*)((Game_IN*)m_208)->GetProcess(0x128AB8F9);
        ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetTextureFunction(0);
        ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetProjectionAngle(90.0f);
        ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetCameraMatrix(((u8*)&Matrix_Base::m_identity));
        settings->PauseGame(0, 1);
        sky->SetTexture(options->World_GetWorldData()->m_64);
        options->World_GetWorldData();
        m_204 = settings->m_34b4 || ((RaceStrings*&)sbi::CmdLine::s_pInstance)->Has("netgame");
        if (settings->GetCodeVariable(0x7E9, 0, 0, 0, 0) == 5)
            m_16c = 1;
        SettingsLink* link = &settings->m_661c;
        link->m_busy = 0;
        if (m_16c) {
            SettingsPeer* peer = link->Peer();
            u32 a, b;
            settings->GetLoadedProgression(&a, &b);
            if (b != settings->m_b174 || (peer && !peer->IsLocal()))
                link->Reset();
        }
        ok = ctx->SaveState();
        if (ok) {
            m_161 = 0;
            m_160 = 0;
            if (m_204) {
                NetLinkR* net = &((Game_IN*)m_208)->m_link;
                NetIfaceR* iface = net->m_iface;
                if (((NetSessionR*)GetSessionId())->m_e4c) {
                    m_15c = 8;
                } else if (iface->Connect()) {
                    m_15c = 1;
                    m_161 = 1;
                } else if (iface->StepE()) {
                    m_15c = 5;
                } else if (iface->StepD()) {
                    if (net->m_peer.IsReady())
                        iface->StepD()->Accept();
                    m_15c = 4;
                } else {
                    NetDisconnect();
                }
                Fade32 c;
                c.m_all = 0;
                c.a = 0xFF;
                m_f9 = 1;
                m_20e = 0xFF;
                ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetOverlay(c, 5, 1);
            } else {
                m_15c = 0;
                ok = InitMCPGame();
            }
        }
        if (options->World_GetWorldData()->m_track)
            Music()->GetStream(0)->Load((const char*)options->World_GetWorldData()->m_track, 1.0f, AudioStream::FLAG_LOOP);
        Fade32 c;
        c.m_all = 0;
        c.a = 0xFF;
        m_f9 = 1;
        m_20e = 0xFF;
        ((Gfx_IN::GFX_Base*)Singleton<Gfx::GFX_Base>::pSingleton)->SetOverlay(c, 5, 1);
    }
done:
    return ok;
}

struct C419A40_Pair { __w64 unsigned int m_a; u32 m_b; };
struct C419A40_Table { void* m_0; void* pad4[0x20 / 4]; u32 m_count; C419A40_Pair* m_items; };
struct C419A40_Slot { u32 m_time; u8 pad4[0xA4]; };
class C419A40_Iface { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual u32 Count(); virtual void V5(); virtual u32 Level(); virtual bool Ready(); };
struct C419A40_Hist { virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual u32 Count(); };
class C419A40_Hist0 { public: void* m_0; C419A40_Hist m_4; };   // GhostKartData: its source base
class C419A40_Stats { public: void Apply(u32 v); };
class GameSettings_Process_HB
{
public:
    char IsGamePaused();
    void PauseGame(char a, char b);
    void GetLoadedProgression(int* a, int* b);
    u32 GetCodeVariable(u32 code, u32 a, u32 b, u32 c, u32 d);
    void SetCodeVariable(u32 code, u32 a, u32 b, u32 c, u32 d, u32 e);
};
class GameSettings_Process_Game_HB : public GameSettings_Process_HB
{
public:
    C419A40_Table* GetGameData();
    u32 GetPlayerBestLapTime(int id);
    bool IsId(int id, int place) { return id == (int)GetCodeVariable(0x801, place, 0, 0, 0); }
    bool IsId2(u32 id, int place) { return id == GetCodeVariable(0x801, place, 0, 0, 0); }
    u8 pad0[PMR_GS_STATE(0x2F08)];
    C419A40_Slot m_slots[8];
    u32 SlotTime(int i) { return m_slots[i].m_time; }
    u8 pad3448[PMR_GS_3BE4 - PMR_GS_STATE(0x3448)];
    u32 m_3be4;
    u8 pad3be8[PMR_GS_GHOSTSTATE - PMR_GS_3BE4 - 4];
    C419A40_Stats m_661c;
    u8 pad661d[3];
    C419A40_Hist0* m_6620;
    u8 pad6624[PMR_GS_GHOST - PMR_GS_GHOSTSTATE - 2 * sizeof(void*)];
    C419A40_Iface m_8bcc;
};
class C419A40_Kart;
class C419A40_Fx { public: virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual void Reset(); virtual void V5(); virtual void Attach(C419A40_Kart* k); };
class C419A40_Kart
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int IsActive();
    virtual bool IsLocal();
    u8 pad4[PMR_PLAYER_NEXT - sizeof(void*)];
    C419A40_Kart* m_1c;
    u8 pad20[PMR_PLAYER_THING - PMR_PLAYER_NEXT - sizeof(void*)];
    class C419A40_KCtl* m_44;
    u32 m_48;
    int m_4c;
    u8 pad50[0xC];
    int m_5c;
    int GetId() { return m_4c; }
    int GetSlot() { return m_5c; }
};
class C419A40_KCtl { public: PMR_V4(a0) PMR_V4(a1) PMR_V1(a20) PMR_THING_DTOR_SLOTS PMR_V1(a21) PMR_V1(a22) PMR_V1(a23) PMR_V4(a3) PMR_V16(b) PMR_V16(c) PMR_V4(d0) PMR_V4(d1) PMR_V4(d2) PMR_V1(e0) PMR_V1(e1)
    virtual C419A40_Fx* Fx(); };
struct C419A40_Players { u8 pad0[PMR_PLAYERS_THINGMANAGER]; struct C419A40_PAux* m_20; u8 pad24[PMR_PLAYERS_LIST + sizeof(void*) - PMR_PLAYERS_THINGMANAGER - sizeof(void*)]; C419A40_Kart* m_2c; };
class C419A40_View { public: virtual void V0(); virtual void V1(); virtual C419A40_Kart* Target(); };
class CameraStack
{
public:
    C419A40_View* m_views[8];
    u32 GetNumCameras();
    void PushAndReplace(C419A40_Fx* fx, int a);
};
class ViewManager_Process_HB { public: CameraStack* GetCameraByIndex(u32 a); };
struct C419A40_PAux { u8 pad0[PMR_VIEW_SIZE(0xC4, 0xF0)]; ViewManager_Process_HB* m_c4; };
class InterfaceManager_Process_HB
{
public:
    void SetInput(u32 racer, u32 slot);
    void ReleaseInterface(u32 racer);
    int CreateInterface(void* kart, void* a, void* cb, void* who);
};
struct C419A40_KList { u32 m_0; C419A40_Kart* m_first; };
struct C419A40_KIter
{
    C419A40_KList* m_list;
    C419A40_Kart* m_cur;
    C419A40_KIter(C419A40_KList* l) : m_list(l), m_cur(l->m_first) {}
    void Next() { m_cur = m_cur->m_1c; }
};
struct Players_Process_HB { u8 pad0[PMR_PLAYERS_LIST]; C419A40_KList m_28; C419A40_Kart* GetPlayerByNum(u32 slot); };
class Game_HB { public: State_Base* GetState(u32 hash); Process_Base* GetProcess(u32 hash); };
class World_Process_HB { public: u32 GetTotalTilesOfType(u32 a, u32 b); };
struct C419A40_World { u8 pad0[PMR_THINGMANAGER_GAMESETTINGS]; GameSettings_Process_Game_HB* m_100; };
struct C419A40_Game { u8 pad0[PMR_FILESTREAMING_THREADRUNNING]; u8 m_10c4; };
struct C419A40_E0 {}; struct C419A40_E1 {}; struct C419A40_E2 {}; struct C419A40_E3 {};
struct C419A40_Pad04 { void* pad[sizeof(void*) == 8 ? 5 : 4]; };
struct C419A40_B14 { C419A40_Game* m_0; void* pad[8 / 4]; };
struct C419A40_B20 { InterfaceManager_Process_HB* m_0; void* pad[0x30 / 4]; };
struct C419A40_B54 { World_Process_HB* m_0; void* pad[0x1C / 4]; };
struct C419A40_B74 { GameSettings_Process_Game_HB* m_0; void* pad[8 / 4]; };
struct C419A40_B80 { C419A40_World* m_0; };
class C419A40_Comp : public C419A40_E0, public C419A40_E1, public C419A40_E2, public C419A40_E3,
                     public C419A40_Pad04, public C419A40_B14, public C419A40_B20, public C419A40_B54,
                     public C419A40_B74, public C419A40_B80 {};
class ProcessManager_HB
{
public:
    void* pad0[0x1C / 4];
    C419A40_Comp m_1c;
    C419A40_Comp* GetComp() { return &m_1c; }
    void Heartbeat(bool p);
    void Render(bool a);
};

static inline World_Process_HB* GateOf(ProcessManager_HB* o)
{
    return static_cast<C419A40_B54*>(o->GetComp())->m_0;
}

static inline GameSettings_Process_Game_HB* RulesOf(ProcessManager_HB* o)
{
    C419A40_E2* e = o->GetComp();
    C419A40_B74* b = static_cast<C419A40_Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x00419A40 // PSP: State_Game::Heartbeat(StateManager*, char*)
bool State_Game::Heartbeat(StateManager* snd, char* idle)
{
    bool result = false;
    if (((Game_HB*)m_208))
    {
    C419A40_Game* game = static_cast<C419A40_B14*>(((ProcessManager_HB*)m_2c)->GetComp())->m_0;
    GameSettings_Process_Game_HB* r = RulesOf(((ProcessManager_HB*)m_2c));
    C419A40_E3* e3 = ((ProcessManager_HB*)m_2c)->GetComp();
    InterfaceManager_Process_HB* sess = static_cast<C419A40_B20*>(static_cast<C419A40_Comp*>(e3))->m_0;
    State_Game* self = this;
    char net = r->IsGamePaused();
    if (m_f9)
        Singleton<StreamingAudio>::pSingleton->GetStream(0)->Play();
    Singleton<Gfx::GFX_Base>::pSingleton->SetCameraMatrix(m_40, Vector_Base::m_zero, Vector_Base::m_zero, Vector_Base::m_zero);
    NetHeartbeat();
    if (m_16c)
    {
        C419A40_Hist* h = r->m_6620 ? &r->m_6620->m_4 : 0;
        C419A40_Iface* f = &r->m_8bcc;
        if (f && f->Ready())
        {
            if (!h || !h->Count() || f->Level() < h->Count())
            {
                int a, b;
                r->GetLoadedProgression(&a, &b);
                r->m_661c.Apply(b);
            }
        }
    }
    if (Singleton<StreamingAudio>::pSingleton->GetStream(0)->m_state == 3)
    {
        if (!net && r->GetCodeVariable(0x7E8, 0, 0, 0, 0) == 0)
            Singleton<StreamingAudio>::pSingleton->GetStream(0)->Pause(0);
    }
    else if (Singleton<StreamingAudio>::pSingleton->GetStream(0)->m_state == 1 && (net || r->GetCodeVariable(0x7E8, 0, 0, 0, 0) > 0))
        Singleton<StreamingAudio>::pSingleton->GetStream(0)->Pause(1);
    if (m_210 > 0)
    {
        C419A40_World* w = static_cast<C419A40_B80*>(((ProcessManager_HB*)m_2c)->GetComp())->m_0;
        u32 period = 10000;
        bool go = true;
        switch (r->GetCodeVariable(0x7E9, 0, 0, 0, 0))
        {
        case 0: case 4: case 5: case 9: case 10: case 11:
            go = w->m_100->GetCodeVariable(0x7DD, 1, 0, 0, 0) > 0;
            period = 10000;
            break;
        case 1: case 2: case 3: case 6: case 7: case 8:
            period = 6000;
            break;
        }
        if (go)
        {
            if (m_210 > g_iDeltaTimeMS )
            {
                u32 before = m_210 / period;
                m_210 -= g_iDeltaTimeMS ;
                if (m_210 / period != before)
                {
                    C419A40_Players* pl = Players();
                    CameraStack* hud = pl->m_20->m_c4->GetCameraByIndex(0);
                    if (hud->m_views[hud->GetNumCameras() - 1] && hud->m_views[hud->GetNumCameras() - 1]->Target())
                    {
                        C419A40_Kart* k = hud->m_views[hud->GetNumCameras() - 1]->Target()->m_1c;
                        if (k || (k = pl->m_2c) != 0)
                        {
                            if (k != hud->m_views[hud->GetNumCameras() - 1]->Target() && k->m_44)
                            {
                                C419A40_Fx* fx = k->m_44->Fx();
                                fx->Reset();
                                fx->Attach(k);
                                hud->PushAndReplace(fx, 1);
                                for (C419A40_Kart* q = pl->m_2c; q; q = q->m_1c)
                                    q->m_48 &= ~1;
                                k->m_48 |= 1;
                            }
                        }
                    }
                }
            }
            else
            {
                m_210 = 0;
                snd->SetNextState(((Game_HB*)m_208)->GetState(0x1299AD18), ((Game_HB*)m_208)->GetState(0x1299AD18));
            }
        }
    }
    ((ProcessManager_HB*)m_2c)->Heartbeat(net && !m_204);
    if (Singleton<IO::InputManager>::pSingleton->GetButtonState(-1, 9) == 3)
    {
        if (r->GetCodeVariable(0x19B, 0, 0, 0, 0) && !RulesOf(((ProcessManager_HB*)m_2c))->GetCodeVariable(0x198, 0, 0, 0, 0))
        {
            C419A40_Table* t = r->GetGameData();
            if (!r->IsGamePaused() && t && t->m_0)
            {
                r->PauseGame(1, 1);
                Players_Process_HB* set = (Players_Process_HB*)((Game_HB*)m_208)->GetProcess(0x128ABB0E);
                C419A40_KIter it(&set->m_28);
                int team = 1;
                for (; it.m_cur; it.Next())
                {
                    if (it.m_cur->IsActive() && Singleton<IO::InputManager>::pSingleton->GetButtonState(it.m_cur->GetSlot(), 9) == 3)
                    {
                        team = it.m_cur->GetId();
                        break;
                    }
                }
                m_cc = sess->CreateInterface(t->m_0, 0, (void*)State_Game_HandleInterface, this);
                if (m_cc != -1 && m_d0 != -1)
                    sess->SetInput(m_d0, -2);
                sess->SetInput(m_cc, it.m_cur ? it.m_cur->GetSlot() : 0);
                r->SetCodeVariable(0xD5, 0, team, 0, 0, 0);
            }
            Singleton<IO::InputManager>::pSingleton->FFPause(-1, 1);
        }
        if (r->IsGamePaused())
        {
            u32 slot = r->GetCodeVariable(0xD5, 0, 0, 0, 0);
            Players_Process_HB* set = (Players_Process_HB*)((Game_HB*)m_208)->GetProcess(0x128ABB0E);
            C419A40_Kart* k = set->GetPlayerByNum(slot);
            sess->SetInput(m_cc, k ? k->GetSlot() : -1);
        }
    }
    if (!m_f9)
    {
        m_40 = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
        ((ProcessManager_HB*)m_2c)->Render(1);
        if (r->IsGamePaused())
        {
            Color c;
            *(u32*)&c = 0;
            Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(c, (Gfx::BlendMode)0, 1);
        }
        else if (m_20e > 0)
        {
            Color c;
            *(u32*)&c = 0;
            c.a = m_20e;
            Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(c, (Gfx::BlendMode)5, 1);
            u32 step = (g_iDeltaTimeMS  << 9) / 1000;
            if (m_20e > step)
                m_20e -= (u8)step;
            else
                m_20e = 0;
        }
        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
    }
    else
    {
        m_f9 = 0;
        m_20e = 0xFF;
    }
    if (m_f8 == 3)
    {
        m_f8 = 0;
        r->PauseGame(0, 1);
        if ((u32)m_cc < 0xFFFFFFFF)
        {
            sess->ReleaseInterface(m_cc);
            if (m_d0 != -1)
                sess->SetInput(m_d0, -1);
        }
        r->SetCodeVariable(0xD5, 0, 0, 0, 0, 0);
    }
    if (!m_fb && r->GetCodeVariable(0x7D5, 0, 0, 0, 0) && !r->IsGamePaused()
        && GateOf(((ProcessManager_HB*)m_2c))->GetTotalTilesOfType(0, 0x80) && m_d0 == -1)
    {
        u32 mode = r->m_3be4;
        if (r->GetCodeVariable(0xDA, 0, 0, 0, 0) == 1)
        {
            C419A40_Kart* p;
            C419A40_Kart* q;
            for (q = self->Players()->m_2c; q; q = q->m_1c)
                if (q->IsLocal())
                    break;
            p = q;
            if (p)
            {
            u32 course = r->GetCodeVariable(0xC8, 0, 0, 0, 0);
            u32 rank = 0;
            bool better = false;
                        if (p->GetId() == (int)r->GetCodeVariable(0x801, 1, 0, 0, 0))
                rank = 3;
            else if (p->GetId() == (int)r->GetCodeVariable(0x801, 2, 0, 0, 0))
                rank = 2;
            else if (p->GetId() == (int)r->GetCodeVariable(0x801, 3, 0, 0, 0))
                rank = 1;
            switch (mode)
            {
            case 4:
            {
                if (r->GetCodeVariable(0x6A, 0, 0, 0, 0) != r->GetCodeVariable(0x7FC, 0, 0, 0, 0) - 1)
                    break;
                u32 cup = r->GetCodeVariable(0x69, 0, 0, 0, 0);
                if (rank > r->GetCodeVariable(0x80F, cup, 0, course, 0))
                {
                    r->SetCodeVariable(0x80F, cup, rank, 0, course, 0);
                    better = true;
                }
                switch (cup - 1)
                {
                case 0:
                    if (r->GetCodeVariable(0x837, 11, 0, 0, 0) == 1 && r->GetCodeVariable(0x80C, 0, 0, 0, 0) >= 6)
                        r->SetCodeVariable(0x837, 11, 2, 0, 0, 0);
                    break;
                case 1:
                    if (r->GetCodeVariable(0x837, 10, 0, 0, 0) == 1 && r->GetCodeVariable(0x80C, 0, 0, 0, 0) >= 8)
                        r->SetCodeVariable(0x837, 10, 2, 0, 0, 0);
                    break;
                case 2:
                    if (r->GetCodeVariable(0x837, 7, 0, 0, 0) == 1 && r->GetCodeVariable(0x80C, 0, 0, 0, 0) >= 10)
                        r->SetCodeVariable(0x837, 7, 2, 0, 0, 0);
                    break;
                case 3:
                    if (r->GetCodeVariable(0x837, 12, 0, 0, 0) == 1 && r->GetCodeVariable(0x80C, 0, 0, 0, 0) >= 12)
                        r->SetCodeVariable(0x837, 12, 2, 0, 0, 0);
                    break;
                }
                if (rank == 3)
                {
                    switch (cup - 1)
                    {
                    case 0:
                    case 1:
                        if (r->GetCodeVariable(0x80F, 1, 0, course, 0) == 3 && r->GetCodeVariable(0x80F, 2, 0, course, 0) == 3
                            && r->GetCodeVariable(0x80D, 3, 0, course, 0) == 1)
                        {
                            r->SetCodeVariable(0x80D, 3, 2, 0, course, 0);
                            r->SetCodeVariable(0x830, 8, 2, 0, 0, 0);
                            r->SetCodeVariable(0x830, 9, 2, 0, 0, 0);
                            r->SetCodeVariable(0x830, 10, 2, 0, 0, 0);
                            r->SetCodeVariable(0x830, 11, 2, 0, 0, 0);
                        }
                        break;
                    case 2:
                        if (r->GetCodeVariable(0x80D, 4, 0, course, 0) == 1)
                        {
                            r->SetCodeVariable(0x80D, 4, 2, 0, course, 0);
                            r->SetCodeVariable(0x830, 12, 2, 0, 0, 0);
                            r->SetCodeVariable(0x830, 13, 2, 0, 0, 0);
                            r->SetCodeVariable(0x830, 14, 2, 0, 0, 0);
                        }
                        break;
                    case 3:
                        if (r->GetCodeVariable(0x80D, 5, 0, course, 0) == 1)
                            r->SetCodeVariable(0x80D, 5, 2, 0, course, 0);
                        break;
                    }
                    if (r->GetCodeVariable(0x803, 1, 0, 0, 0) && r->GetCodeVariable(0x803, 2, 0, 0, 0))
                    {
                        if (r->GetCodeVariable(0x813, 8, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 8, 2, 0, 0, 0);
                        if (r->GetCodeVariable(0x813, 9, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 9, 2, 0, 0, 0);
                        if (r->GetCodeVariable(0x813, 10, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 10, 2, 0, 0, 0);
                        if (r->GetCodeVariable(0x813, 11, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 11, 2, 0, 0, 0);
                    }
                    if (r->GetCodeVariable(0x803, 3, 0, 0, 0))
                    {
                        if (r->GetCodeVariable(0x813, 12, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 12, 2, 0, 0, 0);
                        if (r->GetCodeVariable(0x813, 14, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 14, 2, 0, 0, 0);
                        if (r->GetCodeVariable(0x813, 13, 0, 0, 0) == 1)
                            r->SetCodeVariable(0x813, 13, 2, 0, 0, 0);
                    }
                    if (r->GetCodeVariable(0x82E, 15, 0, 0, 0) == 1 && r->GetCodeVariable(0x80F, 1, 0, 0, 0) == 3
                        && r->GetCodeVariable(0x80F, 2, 0, 0, 0) == 3 && r->GetCodeVariable(0x80F, 3, 0, 0, 0) == 3
                        && r->GetCodeVariable(0x80F, 4, 0, 0, 0) == 3 && r->GetCodeVariable(0x80F, 5, 0, 0, 0) == 3)
                        r->SetCodeVariable(0x82E, 15, 2, 0, 0, 0);
                    if (r->GetCodeVariable(0x82E, 3, 0, 0, 0) == 1 && r->GetCodeVariable(0x80F, 1, 0, 1, 0) == 3
                        && r->GetCodeVariable(0x80F, 2, 0, 1, 0) == 3 && r->GetCodeVariable(0x80F, 3, 0, 1, 0) == 3
                        && r->GetCodeVariable(0x80F, 4, 0, 1, 0) == 3 && r->GetCodeVariable(0x80F, 5, 0, 1, 0) == 3)
                        r->SetCodeVariable(0x82E, 3, 2, 0, 0, 0);
                    if (r->GetCodeVariable(0x82E, 13, 0, 0, 0) == 1 && r->GetCodeVariable(0x80F, 1, 0, 2, 0) == 3
                        && r->GetCodeVariable(0x80F, 2, 0, 2, 0) == 3 && r->GetCodeVariable(0x80F, 3, 0, 2, 0) == 3
                        && r->GetCodeVariable(0x80F, 4, 0, 2, 0) == 3 && r->GetCodeVariable(0x80F, 5, 0, 2, 0) == 3)
                        r->SetCodeVariable(0x82E, 13, 2, 0, 0, 0);
                }
                u32 pts = r->GetCodeVariable(0x7FF, p->GetId(), 0, 0, 0);
                if (r->GetCodeVariable(0x810, cup, 0, course, 0) < pts)
                {
                    r->SetCodeVariable(0x810, cup, pts, 0, course, 0);
                    better = true;
                }
                if (!r->GetCodeVariable(0x811, cup, 0, course, 0)
                    || r->GetCodeVariable(0x811, cup, 0, course, 0) > r->SlotTime(p->GetId()))
                {
                    r->SetCodeVariable(0x811, cup, r->m_slots[p->GetId()].m_time, 0, course, 0);
                    better = true;
                }
                if (better)
                {
                r->SetCodeVariable(0x812, cup, r->GetCodeVariable(0x7D8, r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0), 0, 0, 0), 0, course, 0);
                r->SetCodeVariable(0x80E, cup, 1, 0, course, 0);

                }
                break;
            }
            case 5:
            {
                u32 track = r->GetCodeVariable(0x6A, 0, 0, 0, 0);
                u32 time = r->GetCodeVariable(0x7DD, p->GetId(), 0, 0, 0);
                r->SetCodeVariable(0x839, track, 0, 0, 0, 0);
                r->SetCodeVariable(0x83A, track, 0, 0, 0, 0);
                if (r->GetCodeVariable(0x814, track, 0, 0, 0) == 1)
                {
                    bool beat;
                    switch (track)
                    {
                    case 0: beat = time < 0x28488; break;
                    case 1: beat = time < 0x1F7E8; break;
                    case 2: beat = time < 0x20B70; break;
                    case 3: beat = time < 0x347D8; break;
                    case 4: beat = time < 0x37AA0; break;
                    case 5: beat = time < 0x24DD8; break;
                    case 6: beat = time < 0x23E38; break;
                    case 7: beat = time < 0x22E98; break;
                    case 8: beat = time < 0x320C8; break;
                    case 9: beat = time < 0x31510; break;
                    case 10: beat = time < 0x36EE8; break;
                    case 11: beat = time < 0x31CE0; break;
                    case 12: beat = time < 0x2C308; break;
                    case 15: beat = time < 0x49BB0; break;
                    case 14: beat = time < 0x2FDA0; break;
                    case 13: beat = time < 0x19A28; break;
                    default: goto no_target;
                    }
                    if (beat)
                        r->SetCodeVariable(0x814, track, 2, 0, 0, 0);
                }
            no_target:
                u32 lap = r->GetPlayerBestLapTime(p->GetId());
                if (!r->GetCodeVariable(0x81A, track, 0, 0, 0) || lap < r->GetCodeVariable(0x81A, track, 0, 0, 0))
                {
                    r->SetCodeVariable(0x81A, track, lap, 0, 0, 0);
                    r->SetCodeVariable(0x819, track, r->GetCodeVariable(0x7D8, r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0), 0, 0, 0), 0, 0, 0);
                    r->SetCodeVariable(0x816, track, r->GetCodeVariable(0x832, 0, 0, 0, 0), 0, 0, 0);
                    r->SetCodeVariable(0x817, track, r->GetCodeVariable(0x833, 0, 0, 0, 0), 0, 0, 0);
                    r->SetCodeVariable(0x818, track, r->GetCodeVariable(0x834, 0, 0, 0, 0), 0, 0, 0);
                    r->SetCodeVariable(0x839, track, 1, 0, 0, 0);
                }
                for (u32 i = 0; i < 5; i++)
                {
                    if (r->GetCodeVariable(0x81F, track, 0, i, 0) && time >= r->GetCodeVariable(0x81F, track, 0, i, 0))
                        continue;
                    for (u32 j = 4; j > i; j--)
                    {
                        r->SetCodeVariable(0x81F, track, r->GetCodeVariable(0x81F, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x81E, track, r->GetCodeVariable(0x81E, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x81B, track, r->GetCodeVariable(0x81B, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x81C, track, r->GetCodeVariable(0x81C, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x81D, track, r->GetCodeVariable(0x81D, track, 0, j - 1, 0), 0, j, 0);
                    }
                    r->SetCodeVariable(0x81F, track, time, 0, i, 0);
                    r->SetCodeVariable(0x81E, track, r->GetCodeVariable(0x7D8, r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0), 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x81B, track, r->GetCodeVariable(0x832, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x81C, track, r->GetCodeVariable(0x833, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x81D, track, r->GetCodeVariable(0x834, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x83A, track, i + 1, 0, 0, 0);
                    break;
                }
                break;
            }
            case 9:
            {
                if (!r->GetCodeVariable(0x7E6, p->GetId(), 0, 5, 0) || !r->GetCodeVariable(0x7E6, p->GetId(), 0, 6, 0)
                    || !r->GetCodeVariable(0x7E6, p->GetId(), 0, 7, 0) || !r->GetCodeVariable(0x7E6, p->GetId(), 0, 8, 0)
                    || !r->GetCodeVariable(0x7E6, p->GetId(), 0, 9, 0) || !r->GetCodeVariable(0x7E6, p->GetId(), 0, 10, 0))
                    break;
                u32 track = r->GetCodeVariable(0x6A, 0, 0, 0, 0);
                u32 place = r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0);
                r->SetCodeVariable(0x83B, track, 0, 0, 0, 0);
                if (place > 3)
                    break;
                if (place == 1)
                    place = 3;
                else if (place == 2)
                    place = 2;
                else if (place == 3)
                    place = 1;
                for (u32 i = 0; i < 5; i++)
                {
                    if (place < r->GetCodeVariable(0x821, track, 0, i, 0))
                        continue;
                    for (u32 j = 4; j > i; j--)
                    {
                        r->SetCodeVariable(0x821, track, r->GetCodeVariable(0x821, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x822, track, r->GetCodeVariable(0x822, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x823, track, r->GetCodeVariable(0x823, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x824, track, r->GetCodeVariable(0x824, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x825, track, r->GetCodeVariable(0x825, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x848, track, r->GetCodeVariable(0x848, track, 0, j - 1, 0), 0, j, 0);
                    }
                    r->SetCodeVariable(0x821, track, place, 0, i, 0);
                    r->SetCodeVariable(0x822, track, r->GetCodeVariable(0x7D8, r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0), 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x823, track, r->GetCodeVariable(0x832, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x824, track, r->GetCodeVariable(0x833, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x825, track, r->GetCodeVariable(0x834, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x848, track, r->GetCodeVariable(0x7DD, p->GetId(), 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x83B, track, i + 1, 0, 0, 0);
                    break;
                }
                break;
            }
            case 10:
            {
                if (r->GetCodeVariable(0x7D9, p->GetId(), 0, 0, 0) > 0)
                {
                u32 track = r->GetCodeVariable(0x6A, 0, 0, 0, 0);
                u32 score = r->GetCodeVariable(0x7E6, p->GetId(), 0, 11, 0);
                u32 gold = r->GetCodeVariable(0x866, track, 0, 0, 0);
                u32 silver = r->GetCodeVariable(0x865, track, 0, 0, 0);
                u32 bronze = r->GetCodeVariable(0x864, track, 0, 0, 0);
                u32 medal = 0;
                r->SetCodeVariable(0x83C, track, 0, 0, 0, 0);
                if (score >= gold)
                    medal = 3;
                else if (score >= silver)
                    medal = 2;
                else if (score >= bronze)
                    medal = 1;
                r->SetCodeVariable(0x7FF, p->GetId(), medal, 0, 0, 0);
                if (!medal)
                    break;
                for (u32 i = 0; i < 5; i++)
                {
                    if (medal <= r->GetCodeVariable(0x827, track, 0, i, 0)
                        && (medal != r->GetCodeVariable(0x827, track, 0, i, 0) || score <= r->GetCodeVariable(0x82C, track, 0, i, 0)))
                        continue;
                    for (u32 j = 4; j > i; j--)
                    {
                        r->SetCodeVariable(0x827, track, r->GetCodeVariable(0x827, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x828, track, r->GetCodeVariable(0x828, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x829, track, r->GetCodeVariable(0x829, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x82A, track, r->GetCodeVariable(0x82A, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x82B, track, r->GetCodeVariable(0x82B, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x82C, track, r->GetCodeVariable(0x82C, track, 0, j - 1, 0), 0, j, 0);
                        r->SetCodeVariable(0x849, track, r->GetCodeVariable(0x849, track, 0, j - 1, 0), 0, j, 0);
                    }
                    r->SetCodeVariable(0x827, track, medal, 0, i, 0);
                    r->SetCodeVariable(0x828, track, r->GetCodeVariable(0x7D8, r->GetCodeVariable(0x7DA, p->GetId(), 0, 0, 0), 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x829, track, r->GetCodeVariable(0x832, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x82A, track, r->GetCodeVariable(0x833, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x82B, track, r->GetCodeVariable(0x834, 0, 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x82C, track, score, 0, i, 0);
                    r->SetCodeVariable(0x849, track, r->GetCodeVariable(0x7DD, p->GetId(), 0, 0, 0), 0, i, 0);
                    r->SetCodeVariable(0x83C, track, i + 1, 0, 0, 0);
                    break;
                }
                }
                else
                    r->SetCodeVariable(0x7FF, p->GetId(), 0, 0, 0, 0);
                break;
            }
            }
            u32 tracks = r->GetCodeVariable(0x258, 0, 0, 0, 0);
            if (r->GetCodeVariable(0x831, 3, 0, 0, 0) == 1 && r->GetCodeVariable(0x80F, 5, 0, 2, 0) == 3)
            {
                bool all = true;
                if (tracks == 4)
                {
                    for (u32 i = 0; i < 16 && all; i++)
                        if (r->GetCodeVariable(0x827, i, 0, 0, 0) != 3 || r->GetCodeVariable(0x821, i, 0, 0, 0) != 3)
                            all = false;
                }
                if (all)
                    r->SetCodeVariable(0x831, 3, 2, 0, 0, 0);
            }
            }
        }
        if (mode < r->GetGameData()->m_count)
            self->PlayInterfacePack(self->m_2c, (char*)r->GetGameData()->m_items[mode].m_a, r->GetGameData()->m_items[mode].m_b, self);
        self->m_fb = 1;
    }
    *idle = game->m_10c4 == 0;
    result = true;
    }
    return result;
}

class ProcessManager_SD;
class FileStreaming_Process_SD
{
public:
    void ReleaseQuadPacks();
    bool ReleaseAllDataPacks(u32 type, bool b);
    u8 pad0[PMR_VIEW_SIZE(0x1034, 0x1044)];
    u8 m_1034;
};
class InterfaceManager_Process_SD { public: void SetStateInterfaceEnd_Callback(void* cb, void* data); };
class ThingList_SD { public: void ReleaseAndRemoveAll(); };
struct GameWorld { u8 pad0[sizeof(void*) == 8 ? 0x188 : 0x110]; ThingList_SD m_110; };
namespace CollisionLib { class CollisionGrid; }
class World_Process_SD
{
public:
    void World_SetCollisionGrid(CollisionLib::CollisionGrid* grid);
    void World_Unload();
    u8 pad0[sizeof(void*) == 8 ? 0x58 : 0x38];
    void* m_38;
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(ThingManager_Process, m_activeList) == offsetof(GameWorld, m_110), "GameWorld::m_110 (ThingManager_Process::m_activeList)");
#pragma clang diagnostic pop
#endif
struct ProcE0 {}; struct ProcE1 {}; struct ProcE2 {}; struct ProcE3 {};
struct ProcPad04 { void* pad[sizeof(void*) == 8 ? 5 : 4]; };
struct ProcB14 { FileStreaming_Process_SD* m_0; void* pad[8 / 4]; };
struct ProcB20 { InterfaceManager_Process_SD* m_0; void* pad[0x30 / 4]; };
struct ProcB54 { World_Process_SD* m_0; void* pad[0x1C / 4]; };
struct ProcB74 { GameSettings_Process_Game* m_0; void* pad[8 / 4]; };
struct ProcB80 { GameWorld* m_0; };
class ProcComp : public ProcE0, public ProcE1, public ProcE2, public ProcE3, public ProcPad04, public ProcB14,
                 public ProcB20, public ProcB54, public ProcB74, public ProcB80 {};
class ProcessManager_SD
{
public:
    void PopProcess(void* p);
    void* pad0[0x1C / 4];
    ProcComp m_1c;
    ProcComp* GetComp() { return &m_1c; }
};
static inline GameSettings_Process_Game* GameSettingsOf(ProcessManager_SD* pm)
{
    ProcE2* e = pm->GetComp();
    return static_cast<ProcB74*>(static_cast<ProcComp*>(e))->m_0;
}
static inline InterfaceManager_Process_SD* InterfaceOf(ProcessManager_SD* pm)
{
    ProcE3* e = pm->GetComp();
    return static_cast<ProcB20*>(static_cast<ProcComp*>(e))->m_0;
}

class NetInterface { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void Destroy(); };
class NetPlayerView { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void Destroy(); };
class NetManager
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual void V5();
    virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19();
    virtual NetPlayerView* GetPlayerView();
    virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26();
    virtual NetInterface* GetInterface();
};
class NetStateManager
{
public:
    u8 pad0[PMR_NSM_STATEID];
    int m_stateID;
    NetManager* m_b4;
};
class ThingSource_Item { public: void NetDestroy(); };
class ThingSource_Projectile { public: void NetDestroy(); };
class ThingSource_Critter { public: void NetDestroy(); };
class Game_SD
{
public:
    u8 pad0[kGame_2DF6D0];
    Thing_PMR_Kart_Manager m_karts;
    u8 pad2df6d1[kGame_2DF72C - kGame_2DF6D0 - 1];
    ThingSource_Critter m_critters;
    u8 pad2df72d[kGame_2DF7B4 - kGame_2DF72C - 1];
    ThingSource_Item m_items;
    u8 pad2df7b5[kGame_2DF7E8 - kGame_2DF7B4 - 1];
    ThingSource_Projectile m_projectiles;
    u8 pad2df7e9[kGame_2E90DC - kGame_2DF7E8 - 1];
    NetStateManager m_net;
};

// FUNCTION: PMR 0x0041B750 // PSP: State_Game::Shutdown(StateManager*, State_Base*)
bool State_Game::Shutdown(StateManager* sm, State_Base* next)
{
    Singleton<StreamingAudio>::pSingleton->GetStream(0)->Stop();
    if (((Game_SD*)m_208)) {
        ProcComp* comp = ((ProcessManager_SD*)m_2c)->GetComp();
        FileStreaming_Process_SD* fs = static_cast<ProcB14*>(comp)->m_0;
        InterfaceManager_Process_SD* im = static_cast<ProcB20*>(static_cast<ProcComp*>(static_cast<ProcE3*>(comp)))->m_0;
        GameSettings_Process_Game* gs = static_cast<ProcB74*>(static_cast<ProcComp*>(static_cast<ProcE2*>(comp)))->m_0;
        World_Process_SD* world = static_cast<ProcB54*>(comp)->m_0;
        fs->m_1034 = 1;
        Color overlay;
        *(u32*)&overlay = 0;
        Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(overlay, (Gfx::BlendMode)0, true);
        Color fog;
        *(u32*)&fog = 0;
        Singleton<Gfx::GFX_Base>::pSingleton->SetFog((Gfx::FogType)0, 255.0f, 3000.0f, fog);
        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();
        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();
        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();
        im->SetStateInterfaceEnd_Callback(0, 0);
        gs->SetPause_Callback(0, 0);
        gs->SetCodeVariable(0x3E9, 0, 0, 0, 0, 0);
        ShutdownGame();
        NetStateManager* nsm = &((Game_SD*)m_208)->m_net;
        NetManager* net = nsm->m_b4;
        if (nsm->m_stateID != 3 && net->GetInterface())
            net->GetInterface()->Destroy();
        if (m_161 && net->GetPlayerView())
            net->GetPlayerView()->Destroy();
        gs->NetDestroy();
        ((Game_SD*)m_208)->m_items.NetDestroy();
        ((Game_SD*)m_208)->m_projectiles.NetDestroy();
        ((Game_SD*)m_208)->m_critters.NetDestroy();
        ((Game_SD*)m_208)->m_karts.NetDestroy();
        m_108.NetDestroy();
        ((Game_SD*)m_208)->m_karts.GameDestroy();
        m_108.Destroy();
        ((ProcessManager_SD*)m_2c)->PopProcess(&m_174);
        world->m_38 = 0;
        world->World_SetCollisionGrid(0);
        fs->ReleaseQuadPacks();
        static_cast<ProcB80*>(((ProcessManager_SD*)m_2c)->GetComp())->m_0->m_110.ReleaseAndRemoveAll();
        static_cast<ProcB80*>(((ProcessManager_SD*)m_2c)->GetComp())->m_0->m_110.ReleaseAndRemoveAll();
        world->World_Unload();
        fs->ReleaseAllDataPacks(4, true);
        fs->ReleaseAllDataPacks(5, true);
        fs->ReleaseAllDataPacks(6, true);
        fs->ReleaseAllDataPacks(0, true);
        fs->ReleaseAllDataPacks(2, true);
        fs->ReleaseAllDataPacks(1, true);
        fs->ReleaseAllDataPacks(9, true);
        fs->ReleaseAllDataPacks(10, true);
        AudioLib_SetAllVoicesState(1, 4);
        AudioLib_SetAllVoicesState(0, 4);
    }
    Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)0);
    Singleton<Gfx::GFX_Base>::pSingleton->SetViewportState((Gfx::ViewIndex)0, true);
    Singleton<Gfx::GFX_Base>::pSingleton->SetViewportState((Gfx::ViewIndex)1, false);
    Singleton<Gfx::GFX_Base>::pSingleton->SetViewportState((Gfx::ViewIndex)2, false);
    Singleton<Gfx::GFX_Base>::pSingleton->SetViewportState((Gfx::ViewIndex)3, false);
    Singleton<Gfx::GFX_Base>::pSingleton->SetViewportState((Gfx::ViewIndex)4, false);
    if (GameSettingsOf(((ProcessManager_SD*)m_2c))->GetCodeVariable(0x198, 0, 0, 0, 0)) {
        GameSettingsOf(((ProcessManager_SD*)m_2c))->SetCodeVariable(0x198, 0, 0, 0, 0, 0);
        GameSettingsOf(((ProcessManager_SD*)m_2c))->SetCodeVariable(0x198, 1, m_210 == 0, 0, 0, 0);
    }
    return true;
}

#if !defined(_MSC_VER)
State_Game::~State_Game()
{
}
static_assert(sizeof(State_Game) == 0x320 && sizeof(Player_Manager) == 0x88, "Game.cpp's State_Game view (native size)");
static_assert(offsetof(State_Game, m_200) == offsetof(State_Game, m_174) + offsetof(RaceDataCopy, m_8c), "the saved process table (Game.cpp's ProcessLibState<GameProcesses>)");
static_assert(sizeof(RaceDataCopy) == 0x120 && offsetof(RaceCompOwner, m_10) == 0x1C && offsetof(RaceCompOwner, m_1c) == 0x38, "ProcessLib<GameProcesses>");
static_assert(offsetof(Session, m_list) == PMR_NETPROC_MATCHMAKER && offsetof(Session, m_e4c) == PMR_NETPROC_SHUTDOWN && offsetof(NetSessionR, m_e4c) == PMR_NETPROC_SHUTDOWN
              && sizeof(MatchMaker) == PMR_SIZEOF_MatchMaker && offsetof(MatchMaker, m_entries) == PMR_MATCHMAKER_SESSIONS && offsetof(MatchMaker, m_count) == PMR_MATCHMAKER_COUNT
              && sizeof(SessionEntry) == PMR_SIZEOF_GameSession, "the network session views (pmr/NetworkProcessView.h)");
static_assert(offsetof(Game_IN, m_1bc) == 0x1E0 && offsetof(Game_IN, m_2df6d0) == kGame_2DF6D0 && offsetof(Game_IN, m_link) == kGame_2E90DC, "Game_IN");
static_assert(offsetof(NetLink, m_peer) == PMR_NSM_DISABLEDSTATE && offsetof(NetLink, m_state) == PMR_NSM_STATEID && offsetof(NetLink, m_iface) == PMR_NSM_STATE
              && offsetof(NetLinkR, m_peer) == PMR_NSM_DISABLEDSTATE && offsetof(NetLinkR, m_iface) == PMR_NSM_STATE
              && offsetof(NetStateManager, m_stateID) == PMR_NSM_STATEID && offsetof(NetStateManager, m_b4) == PMR_NSM_STATE, "the NetStateManager views (pmr/ViewSize.h PMR_NSM_*)");
static_assert(offsetof(SuWorld, m_net) == kGame_2E9190 && offsetof(NetWorld, m_link) == kGame_2E90DC && offsetof(Game_SD, m_net) == kGame_2E90DC, "the world views");
static_assert(sizeof(RaceComp) == 2 * 0x80, "RaceComp: the process table");
#endif

PMR_KOFFSET(Thing_PMR_Kart, m_33, 0x33);

#if !defined(_MSC_VER)
#include "pmr/PackRecords_Script.h"
static_assert(offsetof(SettingsEntry, m_30) == offsetof(Script_MCP, m_progScript) &&
              offsetof(SettingsEntryInfo, m_4) == offsetof(Script_MCP_ProgScriptHeader, m_4),
              "SettingsEntry / SettingsEntryInfo = pmr/PackRecords_Script.h's Script_MCP / Script_MCP_ProgScriptHeader");
#endif
