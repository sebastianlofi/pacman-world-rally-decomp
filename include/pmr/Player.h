#ifndef PMR_PLAYER_H
#define PMR_PLAYER_H

#include <string.h>
#include "pmr/types.h"
#include "pmr/NetInstance.h"
#include "pmr/SignalConnection.h"
#include "pmr/ForceFeedbackModel.h"
#include "pmr/ViewSize.h"   // AI_Brain

class ProcessManager;
class NewPlayerData;
class ThingInterfaceInfo;
class Thing_Base;
class ForceFeedback_Process;
class Script_FFEffect;
struct EngineProcesses;

namespace IO { enum ButtonState { BUTTON_NONE, BUTTON_UP, BUTTON_HELD, BUTTON_DOWN }; }

template <int N> struct BitArray
{
    BitArray() { Clear(); }
    u8 m_bits[(N + 7) / 8];
    void Clear() { memset(m_bits, 0, sizeof(m_bits)); }
    void Set(u32 i) { m_bits[i >> 3] |= 1 << (i & 7); }
    bool Test(u32 i) { return (m_bits[i >> 3] & (1 << (i & 7))) != 0; }
};

class Control_Base
{
public:
    virtual IO::ButtonState GetState(u32 button) = 0;
    virtual bool Held(u32 button, u32 taps, char noTimer) = 0;
    virtual bool Down(u32 button, u32 taps, char released) = 0;
    virtual bool Up(u32 button) = 0;
    virtual float Value(u32 button) = 0;
    virtual float GetMultiTapTimer(u32 button) = 0;
    virtual void SetDown(u32 button) = 0;
    virtual void SetUp(u32 button) = 0;
    virtual void SetValue(u32 button, float value) = 0;
    virtual char IsCleared(u32 button) = 0;
    virtual void ClearButton(u32 button) = 0;
    virtual void Clear() = 0;
    virtual void ClearMultiTapTimer(u32 button) = 0;
    virtual void Tick(float dt) = 0;
};

template <int N> class Control_Game : public Control_Base
{
public:
    Control_Game();
    virtual IO::ButtonState GetState(u32 button);
    virtual bool Held(u32 button, u32 taps, char noTimer);
    virtual bool Down(u32 button, u32 taps, char released);
    virtual bool Up(u32 button);
    virtual float Value(u32 button);
    virtual float GetMultiTapTimer(u32 button);
    virtual void SetDown(u32 button);
    virtual void SetUp(u32 button);
    virtual void SetValue(u32 button, float value);
    virtual char IsCleared(u32 button);
    virtual void ClearButton(u32 button);
    virtual void Clear();
    virtual void ClearMultiTapTimer(u32 button);
    virtual void Tick(float dt);

    char m_cleared[N];
    float m_value[N];
    float m_lastValue[N];
    BitArray<N> m_down;
    BitArray<N> m_up;
    float m_multiTapTimer[N];
    u32 m_taps[N];
    BitArray<N> m_released;
};

class ControlGame : public Control_Game<38>
{
public:
    virtual void Clear();
    float m_2a0, m_2a4, m_2a8, m_2ac, m_2b0, m_2b4, m_2b8;
};

struct PlayerKeyHistory
{
    PlayerKeyHistory() { for (int i = 0; i < 0x50; i++) m_data[i] = 0; }
    u8 m_data[0x50];
};

class Player_Human;
class Player_Base : public NetInstantiable
{
public:
    virtual Player_Human* GetPlayerHuman() { return 0; }
    virtual bool IsHumanPlayer() = 0;
    virtual ControlGame* GetControl() = 0;
    virtual void SetExecuteCombo(u32 combo) = 0;
    virtual u32 GetExecuteCombo() = 0;
    virtual bool HasUnlimitedAmmo() { return false; }
    virtual bool IsPlayerGameComplete() = 0;
    virtual bool Init_Internal(ProcessManager* manager, NewPlayerData* data) = 0;
    virtual void Release_Internal() = 0;
    virtual void Heartbeat_Internal() = 0;
    virtual void InputHeartbeat_Internal() = 0;
    virtual void SetThing_Internal() {}
    virtual void SetName_Internal() {}
    virtual void RefreshInterface_Internal(ThingInterfaceInfo* info) = 0;

    u32 GetPlayerNum() const { return m_playerNum; }
    u32 GetInputSet() const { return m_inputSet; }
    bool TestFlag(int bit) const { return (m_flags >> bit) & 1; }

    void* m_group;
    void* m_tile;
    EngineProcesses* m_processes;
    void* m_14;
    EngineProcesses* m_engine;
    Player_Base* m_next;
    Player_Base* m_prev;
    char m_name[0x20];
    Thing_Base* m_thing;
    u32 m_flags;
    u32 m_playerNum;
    u8 m_50[8];
    u32 m_interfaceHandle;
    u32 m_inputSet;
    u8 m_remote;
    u8 m_61[3];
    u32 m_intervalPhase;
    u8 m_68[0x78 - 0x68];
};

namespace sbi { namespace net {
#ifndef PMR_SBI_NETOBJECTUPDATESLOT
#define PMR_SBI_NETOBJECTUPDATESLOT
class NetObjectUpdateSlot
{
public:
    virtual ~NetObjectUpdateSlot() {}
    virtual void OnUpdate(int a, int b) = 0;
};
#endif
} }

class GameSettings_Process;
class Player_PMR_TrackLogic : public Player_Base, public sbi::net::NetObjectUpdateSlot
{
public:
    struct Frags
    {
        Frags() {}
        Frags(u32 kills, u32 deaths) : m_kills(kills), m_deaths(deaths) {}
        u32 m_kills;
        u32 m_deaths;
    };
    struct Inventory
    {
        Inventory() {}
        Inventory(int a, int b, int c, int d) { m_count[0] = a; m_count[1] = b; m_count[2] = c; m_count[3] = d; }
        int m_count[4];
    };

    virtual void OnNetDataChange();
    virtual void OnNetEvent(int event, const void* data);
    virtual void OnNetInstanceDestroy(NetInstance* instance);
    virtual void OnUpdate(int a, int b);
    virtual void Release_Internal();
    virtual void SetRaceComplete_Internal() {}
    void Init_TrackLogic();
    void SetLapCount(int count);
    void SetRaceRank(u16 rank, Player_PMR_TrackLogic** players, int count);
    void ResetPlayerNavPointPositionInfo();
    u32 GetDeaths() const;
    void SetDeaths(u32 deaths);
    u32 GetKills() const;
    void SetKills(u32 kills);
    Frags GetFrags() const;
    void SetFrags(const Frags& frags);
    Inventory GetInventory() const;
    void SetInventory(const Inventory& inventory);
    void Heartbeat_TrackLogic();
    void SetRaceComplete(u32 time);
    void SetRaceComplete();
    GameSettings_Process* GetRules() const;
    void GetFragBytes(u8& kills, u8& deaths) const;
    void GetInventoryWords(u16& a, u16& b, u16& c, u16& d) const;
    void PostCodeVariable(int code, int a, u32 b, u16 c);

    u8 m_instanceDestroyed;
    u8 m_updated;
    u8 m_7e[2];
    NetSignalConnection m_connection;
    int m_navPoint;
    float m_trackPos;
    float m_prevTrackPos;
    float m_98;
    int m_lapCount;
    u8 m_raceComplete;
    u8 m_a1[3];
    float m_sectorStartPos;
    u16 m_maxSector;
    u16 m_sector;
    u16 m_overtake;
    u16 m_raceRank;
    u8 m_movingForward;
    u8 m_sectorSkipped;
    u8 m_wrongWay;
    u8 m_b3;
};

class Player_AI;
class AI_Brain
{
public:
    AI_Brain();
    ~AI_Brain();
    bool Init(Player_AI* player);
    void Release();
    void Heartbeat();
    void InputHeartbeat();
#if defined(_MSC_VER) && !defined(__clang__)
    u8 m_data[PMR_SIZEOF_AI_Brain];
#else
    alignas(16) u8 m_data[PMR_SIZEOF_AI_Brain];
#endif
};

class Player_AI : public Player_PMR_TrackLogic
{
public:
    Player_AI();
    virtual ~Player_AI();
    virtual bool IsHumanPlayer() { return false; }
    virtual ControlGame* GetControl();
    virtual void SetExecuteCombo(u32 combo);
    virtual u32 GetExecuteCombo();
    virtual bool IsPlayerGameComplete();
    virtual bool Init_Internal(ProcessManager* manager, NewPlayerData* data);
    virtual void Release_Internal();
    virtual void Heartbeat_Internal();
    virtual void InputHeartbeat_Internal();
    virtual void RefreshInterface_Internal(ThingInterfaceInfo* info);
    void ProcessComboSystem();
    void EvaluateCombo();
    u8 m_b4[0xC0 - 0xB4];
    AI_Brain m_brain;
    ControlGame m_control;
    u8 m_7bc[2];
    PlayerKeyHistory m_keyHistory;
    u8 m_80e[2];
    u32 m_keyHistoryPos;
    u32 m_executeCombo;
    u8 m_818[8];
};

class Player_Human : public Player_PMR_TrackLogic
{
public:
    Player_Human();
    virtual ~Player_Human();
    virtual Player_Human* GetPlayerHuman();
    virtual bool IsHumanPlayer() { return true; }
    virtual ControlGame* GetControl();
    virtual void SetExecuteCombo(u32 combo);
    virtual u32 GetExecuteCombo();
    virtual bool IsPlayerGameComplete();
    virtual bool Init_Internal(ProcessManager* manager, NewPlayerData* data);
    virtual void Release_Internal();
    virtual void Heartbeat_Internal();
    virtual void InputHeartbeat_Internal();
    virtual void SetName_Internal();
    virtual void RefreshInterface_Internal(ThingInterfaceInfo* info);
    virtual void SetRaceComplete_Internal();
    void PlayFFEffect(const Script_FFEffect* effect) const;
    void SetLocalPlayer(u32 player);
    void ProcessComboSystem();
    void EvaluateCombo();
    ControlGame m_control;
    PlayerKeyHistory m_keyHistory;
    u32 m_keyHistoryPos;
    u32 m_executeCombo;
    DrivingFFModel m_ffModel;
    ForceFeedback_Process* m_forceFeedback;
};

#endif
