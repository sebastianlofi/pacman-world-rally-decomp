#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/NetSource.h"
#include "pmr/Player.h"
#include "pmr/VSlots.h"

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)

class State_Base;
class GameSM;
class StateManager
{
public:
    void SetNextState(State_Base* next, State_Base* after);
    u8 pad0[4];
    struct StateInfo { u8 pad0[0x24]; u32 m_hash; }* m_current;
    State_Base* pad8[2];                                          // (m_next, m_restore)
    GameSM* m_game;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || offsetof(StateManager, m_game) == 0x20, "pmr/StateManager.h m_10");
#endif
class TextConsole_Listener { public: PMR_V1(AcquireKeyboardFocus) PMR_V1(ReleaseKeyboardFocus) PMR_V1(SendMessage) };
class GameBase { public: virtual StateManager* GetStateManager() = 0; };
class Game : public TextConsole_Listener, public GameBase
{
public:
    State_Base* GetState(u32 hash);
    StateManager* GetStateManager();
    class Process_Base* GetProcess(u32 hash);
};
extern Game gGame;
struct GameHolder { u8 pad0[4]; GameBase* m_game; };

extern "C" void* __cdecl memset(void*, int, size_t);
extern "C" void* __cdecl memcpy(void*, const void*, size_t);
#pragma intrinsic(memset, memcpy)

// FUNCTION: PMR 0x00414990 sym=?GetState@?$Control_Game@$0CG@@@
template <int N> IO::ButtonState Control_Game<N>::GetState(u32 button)
{
    if (Down(button, 0, 0))
        return IO::BUTTON_DOWN;
    if (Held(button, 0, 0))
        return IO::BUTTON_HELD;
    return Up(button) ? IO::BUTTON_UP : IO::BUTTON_NONE;
}

// FUNCTION: PMR 0x00414940 sym=?Held@?$Control_Game@$0CG@@@
template <int N> bool Control_Game<N>::Held(u32 button, u32 taps, char noTimer)
{
    return m_value[button] > 0.0f && (taps == 0 || m_taps[button] == taps) && (!noTimer || m_multiTapTimer[button] <= 0.0f);
}

// FUNCTION: PMR 0x00414B20 sym=?Down@?$Control_Game@$0CG@@@
template <int N> bool Control_Game<N>::Down(u32 button, u32 taps, char released)
{
    if (released)
        return m_released.Test(button) && (taps == 0 || m_taps[button] == taps);
    return m_down.Test(button) && (taps == 0 || m_taps[button] == taps);
}

// FUNCTION: PMR 0x00414B80 sym=?Up@?$Control_Game@$0CG@@@
template <int N> bool Control_Game<N>::Up(u32 button)
{
    return m_up.Test(button);
}

// FUNCTION: PMR 0x004149E0 sym=?Value@?$Control_Game@$0CG@@@
template <int N> float Control_Game<N>::Value(u32 button)
{
    return m_value[button];
}

// FUNCTION: PMR 0x00414B10 sym=?GetMultiTapTimer@?$Control_Game@$0CG@@@
template <int N> float Control_Game<N>::GetMultiTapTimer(u32 button)
{
    return m_multiTapTimer[button];
}

// FUNCTION: PMR 0x00414C20 sym=?SetUp@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::SetUp(u32 button)
{
    m_up.Set(button);
}

// FUNCTION: PMR 0x004149F0 sym=?SetValue@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::SetValue(u32 button, float value)
{
    if (m_cleared[button])
    {
        if (value == 0.0f)
            m_cleared[button] = 0;
        return;
    }
    if (m_lastValue[button] != 0.0f && value == 0.0f)
        SetUp(button);
    else if (m_lastValue[button] == 0.0f && value != 0.0f)
        SetDown(button);
    m_value[button] = value;
}

// FUNCTION: PMR 0x00414AA0 sym=?IsCleared@?$Control_Game@$0CG@@@
template <int N> char Control_Game<N>::IsCleared(u32 button)
{
    return m_cleared[button];
}

// FUNCTION: PMR 0x00414AB0 sym=?ClearButton@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::ClearButton(u32 button)
{
    if (m_value[button] != 0.0f)
        SetUp(button);
    m_cleared[button] = 1;
    m_value[button] = 0.0f;
}

// FUNCTION: PMR 0x004147B0 sym=?Clear@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::Clear()
{
    memcpy(m_lastValue, m_value, sizeof(m_lastValue));
    memset(m_value, 0, sizeof(m_value));
    m_down.Clear();
    m_up.Clear();
}

// FUNCTION: PMR 0x00414AF0 sym=?ClearMultiTapTimer@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::ClearMultiTapTimer(u32 button)
{
    m_multiTapTimer[button] = 0.0f;
}

// FUNCTION: PMR 0x00414BB0 sym=?SetDown@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::SetDown(u32 button)
{
    m_down.Set(button);
    float timer = m_multiTapTimer[button];
    m_multiTapTimer[button] = 0.35f;
    m_taps[button] = timer > 0.0f ? m_taps[button] + 1 : 1;
}

// FUNCTION: PMR 0x00414C40 sym=?Tick@?$Control_Game@$0CG@@@
template <int N> void Control_Game<N>::Tick(float dt)
{
    m_released.Clear();
    for (u32 i = 0; i < N; i++)
    {
        if (m_value[i] == 0.0f && m_lastValue[i] != 0.0f)
            SetUp(i);
        if (m_multiTapTimer[i] > 0.0f)
        {
            m_multiTapTimer[i] -= dt;
            if (m_multiTapTimer[i] <= 0.0f)
                m_released.Set(i);
        }
    }
}

// FUNCTION: PMR 0x00414D00
void ControlGame::Clear()
{
    Control_Game<38>::Clear();
    m_2a4 = 0.0f;
    m_2a0 = 0.0f;
    m_2ac = 0.0f;
    m_2a8 = 0.0f;
    m_2b0 = 0.0f;
    m_2b4 = 1.0f;
    m_2b8 = 0.0f;
}

template class Control_Game<38>;

class InterfaceManager_Process_PI { public: void SetInput(u32 handle, u32 inputSet); };
class ForceFeedback_Process { public: bool RemoveFFDevice(u32 inputSet, u32 time); };
struct PlayerEngineProcesses { u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)]; InterfaceManager_Process_PI* m_interface; };
class GameSettings_Process_PI { public: bool IsPlayerComplete(u32 player); };
struct PlayerGameProcesses
{
    u8 pad0[PMR_THINGMANAGER_GAMESETTINGS];
    GameSettings_Process_PI* m_gameSettings;
    GameSettings_Process_PI* GetGameSettings() { return m_gameSettings; }
};
struct PlayerGame
{
    u8 pad0[PMR_THING_MANAGER];                  // (Thing_Base: m_pThingManager)
    PlayerGameProcesses* m_processes;
    PlayerGameProcesses* GetProcesses() { return m_processes; }
};
struct PlayerInterfaceInfo { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; void* m_interface; };

// FUNCTION: PMR 0x00414570
void Player_AI::EvaluateCombo()
{
}

// FUNCTION: PMR 0x00414850
ControlGame* Player_AI::GetControl()
{
    return &m_control;
}

// FUNCTION: PMR 0x00414860
void Player_AI::SetExecuteCombo(u32 combo)
{
    m_executeCombo = combo;
}

// FUNCTION: PMR 0x00414870
u32 Player_AI::GetExecuteCombo()
{
    return m_executeCombo;
}

// FUNCTION: PMR 0x004145B0
bool Player_AI::IsPlayerGameComplete()
{
    if (m_thing && ((PlayerGame*)m_thing)->GetProcesses()->GetGameSettings()->IsPlayerComplete(GetPlayerNum()))
        return true;
    return false;
}

// FUNCTION: PMR 0x00414580
void Player_AI::RefreshInterface_Internal(ThingInterfaceInfo* info)
{
    if (((PlayerInterfaceInfo*)info)->m_interface && ((PlayerEngineProcesses*)m_processes)->m_interface)
        ((PlayerEngineProcesses*)m_processes)->m_interface->SetInput(m_interfaceHandle, m_inputSet);
}

// FUNCTION: PMR 0x004153B0
ControlGame* Player_Human::GetControl()
{
    return &m_control;
}

// FUNCTION: PMR 0x004153C0
Player_Human* Player_Human::GetPlayerHuman()
{
    return this;
}

// FUNCTION: PMR 0x004153D0
void Player_Human::SetExecuteCombo(u32 combo)
{
    m_executeCombo = combo;
}

// FUNCTION: PMR 0x004153E0
u32 Player_Human::GetExecuteCombo()
{
    return m_executeCombo;
}

// FUNCTION: PMR 0x00414E70
bool Player_Human::IsPlayerGameComplete()
{
    if (m_thing && ((PlayerGame*)m_thing)->GetProcesses()->GetGameSettings()->IsPlayerComplete(GetPlayerNum()))
        return true;
    return false;
}

// FUNCTION: PMR 0x00414E10
void Player_Human::SetName_Internal()
{
}

// FUNCTION: PMR 0x00414E20
void Player_Human::RefreshInterface_Internal(ThingInterfaceInfo* info)
{
    if (((PlayerInterfaceInfo*)info)->m_interface && ((PlayerEngineProcesses*)m_processes)->m_interface)
        ((PlayerEngineProcesses*)m_processes)->m_interface->SetInput(m_interfaceHandle, m_inputSet);
}

// FUNCTION: PMR 0x00414EA0
void Player_Human::SetRaceComplete_Internal()
{
    m_forceFeedback->RemoveFFDevice(m_inputSet, 500);
}

class InterfaceCallbackData { public: u8 pad0[4]; u16 m_type; };
class State_Base
{
public:
    virtual bool Initialize(StateManager* sm, State_Base* prev) = 0;
    virtual bool Heartbeat(StateManager* sm, char* done) = 0;
    virtual bool Shutdown(StateManager* sm, State_Base* next) = 0;
    virtual bool SaveState();
    virtual bool RestoreState();
    virtual int GetRestorePriority();
};

class Process_Heartbeat { public: virtual ~Process_Heartbeat(); virtual void ProcessAdded(); virtual void Heartbeat(class ProcessManager_GP* pm); };
class InterfaceManager_Process_SM { public: void SetStateInterfaceEnd_Callback(void (*cb)(InterfaceManager_Process*, unsigned int, void*), void* user); };
struct GameSettings_Movie { u8 pad0[0x35]; u8 m_35; };
struct GameSettings_Process_SM { u8 pad0[0x20E8]; GameSettings_Movie* m_20e8; };
struct GP_Tag0 {}; struct GP_Tag1 {}; struct GP_Tag2 {}; struct GP_Tag3 {}; struct GP_Tag4 {}; struct GP_Tag5 {}; struct GP_Tag6 {};
template <class T, int OFFSET> struct ProcessSlot { T* m_process; };
class Network_Process;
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
                      public ProcessSlot<InterfaceManager_Process_SM, 0x20>,
                      PMR_SLOT(0x24), PMR_SLOT(0x28), PMR_SLOT(0x2C), PMR_SLOT(0x30), PMR_SLOT(0x34), PMR_SLOT(0x38),
                      PMR_SLOT(0x3C), PMR_SLOT(0x40), PMR_SLOT(0x44), PMR_SLOT(0x48), PMR_SLOT(0x4C), PMR_SLOT(0x50),
                      PMR_SLOT(0x54), PMR_SLOT(0x58), PMR_SLOT(0x5C), PMR_SLOT(0x60), PMR_SLOT(0x64), PMR_SLOT(0x68),
                      PMR_SLOT(0x6C), PMR_SLOT(0x70), public ProcessSlot<GameSettings_Process_SM, 0x74>, PMR_SLOT(0x78),
                      public ProcessSlot<Network_Process, 0x7C>, PMR_SLOT(0x80)
{
public:
    Network_Process* GetNetwork()
    {
        return static_cast<ProcessSlot<Network_Process, 0x7C>*>(static_cast<GameProcesses*>(static_cast<GP_Tag6*>(this)))->m_process;
    }
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || sizeof(GameProcesses) == 2 * 0x84, "native process table (State_GameManager.cpp's GP_Pad08)");
#endif
struct ProcessManagerState { u8 m_data[PMR_VIEW_SIZE(0x8C, 0x118)]; u32 m_limit; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || __builtin_offsetof(ProcessManagerState, m_limit) == 0x118, "b2_00414000.cpp: ProcessManagerState view (State_GameManager.cpp)");
#endif
class ProcessManager_GP
{
public:
    u8 pad0[0x1C];
    GameProcesses m_processes;
    GameProcesses* GetProcesses() { return &m_processes; }
    template <class Tag> Tag* GetTag() { return static_cast<Tag*>(GetProcesses()); }
    void RestoreState(ProcessManagerState* state);
};
class GameSM { public: u8 pad0[0x1BC]; ProcessManager_GP m_processManager; };

namespace sbi { namespace net {
class Message;
class MessageReader;
class NetObject
{
public:
    virtual ~NetObject();
    virtual void V1();
    virtual int GetType();
    virtual void V3();
    virtual const int* GetID();
};
} }
class Thing_Base;
class Network_Process
{
public:
    NetInstance* GetInstance(int id);
    NetInstance* CreateInstance(NetSourceBase* source, int id, int type);
};
struct NetPlayerData;

// FUNCTION: PMR 0x00415C10 sym=?OnCreate@?$NetObjectBinder@UNetPlayerData@@@@
template <class T> void NetObjectBinder<T>::OnCreate(sbi::net::NetObject* object)
{
    const int* id = object->GetID();
    NetInstance* instance = m_network->GetInstance(*id);
    if (!instance)
        instance = m_network->CreateInstance(m_source, *id, object->GetType());
    if (instance)
        instance->SetRemote(object);
}
// FUNCTION: PMR 0x00415C60 sym=?OnDestroy@?$NetObjectBinder@UNetPlayerData@@@@
template <class T> void NetObjectBinder<T>::OnDestroy(sbi::net::NetObject* object)
{
    NetInstance* instance = m_network->GetInstance(*object->GetID());
    if (instance)
        instance->SetRemote(0);
}
template class NetObjectBinder<NetPlayerData>;
struct NetKartData;
struct NetCritterData;
template class NetObjectBinder<NetKartData>;
template class NetObjectBinder<NetCritterData>;

namespace NetPlayerEvent {
class Event
{
public:
    void Receive(sbi::net::MessageReader* reader);
    u8 m_remote;
    u8 pad1[3];
    int m_instanceKey;
    u8 m_playerType;
    char m_name[0x43];
    u32 m_playerNum;
};
}

class Player_ManagerSlot;
class Player_Manager : public NetSource_Game<NetMessageSource_Game<1>, NetObjectSource_Game<NetPlayerData, 0> >
{
public:
    Player_Manager();
#if !defined(_MSC_VER)
    ~Player_Manager();
#endif
    virtual Player_Base* GetPlayer(NetInstance* instance);
    virtual void OnMessage(int message, int from, sbi::net::MessageReader* reader);
    Player_Base* CreateHumanPlayer(u32 playerNum, const char* name, bool remote);
    Player_Base* CreateAIPlayer(u32 playerNum, const char* name, bool remote);
    void AddPlayer(Player_Base* player);
    GameProcesses* m_processes;
    int m_count;
    int m_finished;
    sbi::SingleSlotSignal<Player_ManagerSlot> m_signal;
};

// FUNCTION: PMR 0x00415BC0 // PSP: Player_Manager::Player_Manager()
Player_Manager::Player_Manager() : m_count(0), m_finished(0)
{
}
// FUNCTION: PMR 0x004095B0 sym=??1?$SingleSlotSignal@VPlayer_ManagerSlot@@@sbi@@UAE@XZ
// FUNCTION: PMR 0x0045AF10 sym=??1?$Signal@VPlayer_ManagerSlot@@@sbi@@UAE@XZ
// FUNCTION: PMR 0x004096F0 sym=??_G?$SingleSlotSignal@VPlayer_ManagerSlot@@@sbi@@UAEPAXI@Z

// FUNCTION: PMR 0x00415CF0 sym=?GetNetMessage@?$NetSource_Game@

// FUNCTION: PMR 0x00415D00
Player_Base* Player_Manager::GetPlayer(NetInstance* instance)
{
    return (Player_Base*)instance->m_local;
}

// FUNCTION: PMR 0x0040D820 sym=??1Player_Manager@@UAE@XZ
// FUNCTION: PMR 0x00415D30 sym=??_GPlayer_Manager@@UAEPAXI@Z
// FUNCTION: PMR 0x00415D10 sym=??_EPlayer_Manager@@W3AEPAXI@Z
// FUNCTION: PMR 0x00415D20 sym=??_EPlayer_Manager@@WBI@AEPAXI@Z
#if !defined(_MSC_VER)
Player_Manager::~Player_Manager()
{
}
#endif

// FUNCTION: PMR 0x0040A2E0 sym=??_G?$NetMessageSource_Game@$00@@UAEPAXI@Z

// FUNCTION: PMR 0x00415AB0
void Player_Manager::OnMessage(int message, int from, sbi::net::MessageReader* reader)
{
    NetPlayerEvent::Event event;
    event.Receive(reader);
    NetInstance* instance = m_processes->GetNetwork()->GetInstance(event.m_instanceKey);
    if (event.m_remote)
    {
        if (instance)
        {
            NetInstantiable* object = instance->m_local;
            if (object)
                object->OnNetEvent(from, &event);
        }
        return;
    }
    if (!instance)
    {
        instance = m_processes->GetNetwork()->CreateInstance(this, event.m_instanceKey, from);
        if (!instance)
            return;
    }
    Player_Base* player = 0;
    switch (event.m_playerType)
    {
    case 0: player = CreateHumanPlayer(event.m_playerNum, event.m_name, true); break;
    case 1: player = CreateAIPlayer(event.m_playerNum, event.m_name, true); break;
    }
    if (player)
    {
        player->m_netInstance = instance;
        instance->SetLocal(player);
        AddPlayer(player);
    }
}

#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Player_Manager, m_processes) == PMR_PLAYERMGR_PROCESSES && __builtin_offsetof(Player_Manager, m_class) == PMR_PLAYERMGR_FACTORY,
              "Player_Manager (pmr/ViewSize.h)");
static_assert(sizeof(NetSource_Game<NetMessageSource_Game<1>, NetObjectSource_Game<NetPlayerData, 0> >) == PMR_SIZEOF_NetSourceGame
              && __builtin_offsetof(NetMessageSource_Game<1>, m_message) + sizeof(void*) == PMR_NETSRCGAME_MESSAGE
              && __builtin_offsetof(NetMessageSource_Game<1>, m_connection) + sizeof(void*) == PMR_NETSRCGAME_MSGCONN
              && sizeof(void*) + sizeof(NetMessageSource_Game<1>) + __builtin_offsetof(NetObjectSource_Game<NetPlayerData, 0>, m_class) == PMR_NETSRCGAME_CLASS
              && sizeof(void*) + sizeof(NetMessageSource_Game<1>) + __builtin_offsetof(NetObjectSource_Game<NetPlayerData, 0>, m_connection) == PMR_NETSRCGAME_OBJCONN,
              "NetSource_Game (pmr/ViewSize.h PMR_NETSRCGAME_*)");
#pragma clang diagnostic pop
#endif
