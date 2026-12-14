#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/Player.h"
#include "pmr/ViewSize.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/SignalConnection.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#define PMR_V1(n) virtual void n();
#define PMR_V4(n) PMR_V1(n##0) PMR_V1(n##1) PMR_V1(n##2) PMR_V1(n##3)
#define PMR_V16(n) PMR_V4(n##0) PMR_V4(n##1) PMR_V4(n##2) PMR_V4(n##3)

// FUNCTION: PMR 0x004146D0 // PSP: Player_AI::InputHeartbeat_Internal()
void Player_AI::InputHeartbeat_Internal()
{
    GetControl()->Clear();
    if (!m_remote && !TestFlag(1)) {
        ProcessComboSystem();
        m_brain.InputHeartbeat();
    }
}

// FUNCTION: PMR 0x00414530 // PSP: Player_AI::Release_Internal()
void Player_AI::Release_Internal()
{
    m_brain.Release();
    Player_PMR_TrackLogic::Release_Internal();
}

// FUNCTION: PMR 0x00414550 // PSP: Player_AI::Heartbeat_Internal()
void Player_AI::Heartbeat_Internal()
{
    Heartbeat_TrackLogic();
    if (!m_remote)
        m_brain.Heartbeat();
}

class Matrix;
class ForceFeedback_Process
{
public:
    bool AddFFDevice(int set);
    bool RemoveFFDevice(u32 set, u32 time);
    void SetFFDeviceMatrix(u32 set, const Matrix* m);
    void Play(const Script_FFEffect* in, int set, __w64 unsigned int pos);
};
class PlayerKart   // the kart (Thing_Base) as Heartbeat_Internal reads it
{
public:
    virtual void V0();
    virtual void V1();
    virtual const Matrix* GetMatrix();
    u8 pad0[PMR_KPAD(0x4, 0x30)];
    u32 m_flags;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
};

class C414F80_Source
{
public:
    PMR_V1(v00) PMR_VDTOR_2ND PMR_V1(v01) PMR_V1(v02) PMR_V1(v03) PMR_V4(v1) PMR_V1(v20) PMR_V1(v21) PMR_V1(v22) PMR_GS_SERIALIZER_SLOTS PMR_V1(v23) PMR_V4(v3)
    PMR_V1(v16)
    PMR_V1(v17)
    virtual int Lookup(int a);
};

// FUNCTION: PMR 0x00414F80 // PSP: Player_Human::SetLocalPlayer(unsigned int)
void Player_Human::SetLocalPlayer(u32 player)
{
    int v = ((C414F80_Source*&)Singleton<GameSettings_Process>::pSingleton)->Lookup(player);
    m_inputSet = v;
    m_ffModel.m_inputSetID = v;
    m_forceFeedback->AddFFDevice(v);
}

// FUNCTION: PMR 0x00414DD0 // PSP: Player_Human::Heartbeat_Internal()
void Player_Human::Heartbeat_Internal()
{
    Heartbeat_TrackLogic();
    PlayerKart* kart = (PlayerKart*)m_thing;
    if (kart && !kart->TestFlag(12) && m_forceFeedback) {
        u32 set = m_inputSet;
        m_forceFeedback->SetFFDeviceMatrix(set, kart->GetMatrix());
    }
}

// FUNCTION: PMR 0x00414DA0 // PSP: Player_Human::Release_Internal()
void Player_Human::Release_Internal()
{
    m_forceFeedback->RemoveFFDevice(m_inputSet, 0);
    m_forceFeedback = 0;
    Player_PMR_TrackLogic::Release_Internal();
}

// FUNCTION: PMR 0x00414E50 // PSP: Player_Human::PlayFFEffect(const Script_FFEffect*) const
void Player_Human::PlayFFEffect(const Script_FFEffect* effect) const
{
    m_forceFeedback->Play(effect, m_inputSet, 0);
}

// FUNCTION: PMR 0x00414FB0 // PSP: Player_Human::~Player_Human()
Player_Human::~Player_Human()
{
}

class C4156A0
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x68 : 0x34];
    __w64 int m_34;
    int m_38;
    int m_3c;
    void Set(__w64 int a);
};

// FUNCTION: PMR 0x004156A0
void C4156A0::Set(__w64 int a)
{
    m_34 = a;
    m_38 = 0;
    m_3c = 0;
}

struct C41BB20_A { u8 pad[0x10]; };
class C41BB20_B { public: __w64 int m_0; };
class C41BB20_D : public C41BB20_A, public C41BB20_B { };
class C41BB20
{
public:
    u8 pad0[0xB4];
    C41BB20_B* m_b4;
    C41BB20_D* GetDerived();
};

// FUNCTION: PMR 0x0041BB20
C41BB20_D* C41BB20::GetDerived()
{
    return static_cast<C41BB20_D*>(m_b4);
}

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
    void Heartbeat(int a);
    void* GetProcess(u32 hash);
};
class C41BB40
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x38 : 0x2C];
    ProcessManager* m_2c;
    __w64 int GetB7C();
    GameSettings_Process_Game_8* GetB74();
    S4158B0_Node* GetB24();
    __w64 int GetB08();
    __w64 int GetB20();
};

// FUNCTION: PMR 0x0041BB40
__w64 int C41BB40::GetB7C()
{
    C41BB40_E6* e = m_2c->GetComp();
    C41BB40_B7C* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x0041BB60
GameSettings_Process_Game_8* C41BB40::GetB74()
{
    C41BB40_E2* e = m_2c->GetComp();
    C41BB40_B74* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x0041BEA0
__w64 int ProcessManager::GetB40()
{
    C41BB40_E1* e = GetComp();
    C41BB40_B40* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x0041BF60
S4158B0_Node* C41BB40::GetB24()
{
    C41BB40_E4* e = m_2c->GetComp();
    C41BB40_B24* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}

// FUNCTION: PMR 0x0041C0D0
__w64 int C41BB40::GetB08()
{
    C41BB40_B08* b = m_2c->GetComp();
    return b->m_0;
}

// FUNCTION: PMR 0x0041C0F0
__w64 int C41BB40::GetB20()
{
    C41BB40_E3* e = m_2c->GetComp();
    C41BB40_B20* b = static_cast<C41BB40_Comp*>(e);
    return b->m_0;
}

#include "pmr/State_Base.h"
#define PMR_STATE_SLOTS \
    virtual bool Initialize(StateManager* sm, State_Base* prev); \
    virtual bool Heartbeat(StateManager* sm, char* done); \
    virtual bool Shutdown(StateManager* sm, State_Base* next);

class C41E940
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)];
    int m_14;
    __w64 int m_18;
    bool IsSet();
};
#if !defined(_MSC_VER) && __SIZEOF_POINTER__ == 8
static_assert(__builtin_offsetof(C41E940, m_14) == 0x20 && __builtin_offsetof(C41E940, m_18) == 0x28,
              "C41E940: CollisionLib::CollisionInfo::m_b natively");
#endif

// FUNCTION: PMR 0x0041E940
bool C41E940::IsSet()
{
    if (m_14 == 0)
        return m_18 != 0;
    return m_18 != -1;
}

// FUNCTION: PMR 0x00414D70 // PSP: Player_Human::Init_Internal(ProcessManager*, NewPlayerData*)
bool Player_Human::Init_Internal(ProcessManager* manager, NewPlayerData* data)
{
    Init_TrackLogic();
    m_forceFeedback = (ForceFeedback_Process*)manager->GetProcess(0x128AB8F3);
    return true;
}

class C41C990
{
public:
    u8 pad0[PMR_GS_NAME];
    char m_name[0x40];
    void SetName(const char* s);
};

// FUNCTION: PMR 0x0041C990
void C41C990::SetName(const char* s)
{
    strcpy(m_name, s);
}

class C4158B0
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x68 : 0x34];
    C41BB40_Comp* m_34;
    void Remove(void* p);
    void Apply(__w64 int v);
    void RemoveAll();
    void ApplyB7C();
};

// FUNCTION: PMR 0x004158B0
void C4158B0::RemoveAll()
{
    for (;;) {
        C41BB40_B24* b = m_34;
        void* p = b->m_0->m_2c;
        if (!p)
            break;
        Remove(p);
    }
}

// FUNCTION: PMR 0x004158E0
void C4158B0::ApplyB7C()
{
    C41BB40_E6* e = m_34;
    C41BB40_B7C* b = static_cast<C41BB40_Comp*>(e);
    Apply(b->m_0);
}

// FUNCTION: PMR 0x00414500 // PSP: Player_AI::Init_Internal(ProcessManager*, NewPlayerData*)
bool Player_AI::Init_Internal(ProcessManager* manager, NewPlayerData* data)
{
    bool r = false;
    Init_TrackLogic();
    if (m_brain.Init(this))
        r = true;
    return r;
}

class C415380
{
public:
    u8 m_bits[1];
    bool TestBit(u32 n);
};

// FUNCTION: PMR 0x00415380
bool C415380::TestBit(u32 n)
{
    return (m_bits[n >> 3] & (1 << (n & 7))) != 0;
}

class GameSettings_Process
{
public:
    u32 GetCodeVariable(int code, int a, int b, int c, int d);
    void F444870();
    void SetMemcardDefaults(bool unlock);
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    void SetMovieToPlay(int id, float scale, int style);
    void LoadProfile(int a, int b);
};

struct S410830_Sub { u8 pad0[PMR_MATCHMAKER_ACTIVE]; __w64 int m_10; u8 pad1[PMR_MATCHMAKER_COUNT - PMR_MATCHMAKER_ACTIVE - sizeof(__w64 int)]; u8 m_de0; };
struct GameSettings_Process_Game_8
{
    u8 pad0[PMR_NETPROC_MATCHMAKER];
    S410830_Sub m_44;
    S410830_Sub* Get() { return m_44.m_10 ? &m_44 : 0; }
    void SetCodeVariable(int code, int a, int b, int c, int d, int e);
    u8 IsGamePaused();
    int IsFinished();
    void SetMovieToPlay(int a, int b, int c);
    struct S418C00_Info* GetGameData();
};

class State_ProgressionManager : public State_Base
{
public:
    State_ProgressionManager();
    PMR_STATE_SLOTS
    int m_28;
    int m_2c;
    int m_30;
    __w64 int m_34;
    int m_38;
};

// FUNCTION: PMR 0x0041C9B0 // PSP: State_ProgressionManager::State_ProgressionManager()
State_ProgressionManager::State_ProgressionManager() : State_Base(0x1299AD18, "StateProgMan")
{
    m_28 = 0;
    m_2c = 0;
    m_34 = 0;
    m_38 = 0;
    m_30 = 9;
}

class C42D9B0 { public: void Apply(__w64 int v); };
class ThingSource_Base { public: void Init(C41BB40_B08* p, u32 hash); };
class Thing_PMR_Kart_Manager : public ThingSource_Base
{
public:
    u8 pad0[PMR_KARTMGR_C];
    int m_c;
    void* m_10;
    C42D9B0 m_14;
    u8 pad1[PMR_KARTMGR_PROCESSES - PMR_KARTMGR_NETSOURCE - 1];
    C41BB40_Comp* m_48;
    void* m_4c;
    void Init(C41BB40_Comp* p);
    void ApplyB7C();
};

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Thing_PMR_Kart_Manager, m_14) == PMR_KARTMGR_NETSOURCE && __builtin_offsetof(Thing_PMR_Kart_Manager, m_48) == PMR_KARTMGR_PROCESSES
              && __builtin_offsetof(Thing_PMR_Kart_Manager, m_4c) == PMR_KARTMGR_SCRIPT, "Thing_PMR_Kart_Manager (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
// FUNCTION: PMR 0x0042D250 // PSP: Thing_PMR_Kart_Manager::Init(GameProcesses*)
void Thing_PMR_Kart_Manager::Init(C41BB40_Comp* p)
{
    m_48 = p;
    m_4c = 0;
    m_c = 0;
    m_10 = 0;
    ThingSource_Base::Init(p, 0x18721B16);
}

// FUNCTION: PMR 0x0042D670
void Thing_PMR_Kart_Manager::ApplyB7C()
{
    C41BB40_E6* e = m_48;
    C41BB40_B7C* b = static_cast<C41BB40_Comp*>(e);
    m_14.Apply(b->m_0);
}

class C415910_Link;
class C415910_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void Release(C415910_Link* l); };
class C415910_Link
{
public:
    __w64 int m_0;
    C415910_Owner* m_owner;
    __w64 int m_8;
    void Detach()
    {
        if (m_owner)
            m_owner->Release(this);
        m_owner = 0;
        m_8 = 0;
    }
};
#define PMR_DECLARE_415910(C) \
    class C \
    { \
    public: \
        u8 pad0[PMR_NETSRCGAME_MESSAGE]; \
        __w64 int m_8; \
        C415910_Link m_c; \
        u8 pad1[PMR_NETSRCGAME_CLASS - PMR_NETSRCGAME_MSGCONN - sizeof(C415910_Link)]; \
        __w64 int m_24; \
        C415910_Link m_28; \
        void Reset(); \
    };
PMR_DECLARE_415910(C415910)
PMR_DECLARE_415910(C415950)
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(C415910, m_8) == PMR_NETSRCGAME_MESSAGE && __builtin_offsetof(C415910, m_c) == PMR_NETSRCGAME_MSGCONN
              && __builtin_offsetof(C415910, m_24) == PMR_NETSRCGAME_CLASS && __builtin_offsetof(C415910, m_28) == PMR_NETSRCGAME_OBJCONN
              && sizeof(C415910) == PMR_SIZEOF_NetSourceGame, "Player_Manager's NetSource_Game base natively");
#endif

// FUNCTION: PMR 0x00415910
void C415910::Reset()
{
    m_c.Detach();
    m_8 = 0;
    m_28.Detach();
    m_24 = 0;
}

// FUNCTION: PMR 0x00415950
void C415950::Reset()
{
    m_c.Detach();
    m_8 = 0;
    m_28.Detach();
    m_24 = 0;
}

struct S41C130_Sub { S41C130_Sub() throw(); u8 data[PMR_SIZEOF_WorldCtxBase]; };
class InterfaceManager_Process { public: void PauseAllInterface(int p); int CreateInterface(int h, int a, void* cb, void* who); int GetTotalActiveInterfaces(); void ReleaseInterface(int handle); int CreateInterface(int h, int a, int b, int c); };

class C41BF10_A { public: virtual void FA(); };
class C41BF10_B { public: virtual void FB(); };
struct C41BF10_Data { u32 w[0x966]; };
class C41BF10_State : public C41BF10_A, public C41BF10_B
{
public:
    C41BF10_Data m_8;
    int m_25a0;
    u8 m_25a4;
};
class C41BF10
{
public:
    u8 m_0;
    C41BF10_State* m_cur;
    C41BF10_State m_8;
    C41BF10_State m_25b0;
    int m_4b58;
    void Begin(int v);
};
// FUNCTION: PMR 0x0041BF10
void C41BF10::Begin(int v)
{
    m_8 = m_25b0;
    m_cur = &m_8;
    m_4b58 = v;
    m_0 = 1;
}

struct C41BB80_Pad8 { void* pad[8 / 4]; };
struct C41BB80_B08 { __w64 int m_0; };
struct C41BB80_B0C { __w64 int m_0; void* pad[0x1C / 4]; };
struct C41BB80_B2C { __w64 int m_0; void* pad[0x4 / 4]; };
struct C41BB80_B34 { __w64 int m_0; };
struct C41BB80_B38 { __w64 int m_0; void* pad[0x8 / 4]; };
struct C41BB80_B44 { __w64 int m_0; void* pad[0x4 / 4]; };
struct C41BB80_B4C { __w64 int m_0; };
struct C41BB80_B50 { __w64 int m_0; void* pad[0xC / 4]; };
struct C41BB80_B60 { __w64 int m_0; void* pad[0x4 / 4]; };
struct C41BB80_B68 { __w64 int m_0; void* pad[0x4 / 4]; };
struct C41BB80_B70 { __w64 int m_0; void* pad[0x4 / 4]; };
struct C41BB80_B78 { __w64 int m_0; };
class C41BB80_Slots : public C41BB80_Pad8, public C41BB80_B08, public C41BB80_B0C, public C41BB80_B2C
                     , public C41BB80_B34, public C41BB80_B38, public C41BB80_B44, public C41BB80_B4C
                     , public C41BB80_B50, public C41BB80_B60, public C41BB80_B68, public C41BB80_B70
                     , public C41BB80_B78
{
};
#if !defined(_MSC_VER)
static_assert(sizeof(C41BB80_Slots) == 2 * 0x7C, "C41BB80_Slots: native table layout");
#endif
class C41BB80_Base { public: bool F49D830(__w64 int a, int b); };
class C41BB80 : public C41BB80_Base
{
public:
    void* pad0[0x1C / 4];
    C41BB80_Slots m_1c;
    template <class B> bool Start(__w64 int a, int b)
    {
        bool r = false;
        C41BB80_Slots* s = &m_1c;
        if (static_cast<B*>(s)->m_0 == 0)
        {
            static_cast<B*>(s)->m_0 = a;
            r = F49D830(a, b);
            if (!r)
                static_cast<B*>(s)->m_0 = 0;
        }
        return r;
    }
};
// FUNCTION: PMR 0x0041BB80 sym=??$Start@UC41BB80_B68@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B68>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BBD0 sym=??$Start@UC41BB80_B38@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B38>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BC20 sym=??$Start@UC41BB80_B78@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B78>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BC70 sym=??$Start@UC41BB80_B70@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B70>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BCC0 sym=??$Start@UC41BB80_B0C@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B0C>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BD10 sym=??$Start@UC41BB80_B4C@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B4C>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BD60 sym=??$Start@UC41BB80_B44@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B44>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BDB0 sym=??$Start@UC41BB80_B50@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B50>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BE00 sym=??$Start@UC41BB80_B2C@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B2C>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BE50 sym=??$Start@UC41BB80_B34@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B34>(__w64 int a, int b);
// FUNCTION: PMR 0x0041BEC0 sym=??$Start@UC41BB80_B60@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B60>(__w64 int a, int b);
// FUNCTION: PMR 0x0041C080 sym=??$Start@UC41BB80_B08@@@C41BB80@@QAE_NHH@Z
template bool C41BB80::Start<C41BB80_B08>(__w64 int a, int b);

class C415C90_Registry { public: virtual void V0(); PMR_VDTOR_2ND virtual void Add(void* entry, void* link); };
class C415C90_Src1 { public: virtual void V0(); PMR_VDTOR_2ND virtual C415C90_Registry* GetRegistry(); };
class C415C90_Src2 { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual C415C90_Registry* GetRegistry(); };
struct C415C90_Link1
{
    int m_0;
    C415C90_Src1* m_src;
    u8 m_8[0x0C];
    void Attach(C415C90_Src1* src) { m_src = src; src->GetRegistry()->Add(m_8, this); }
};
struct C415C90_Link2
{
    int m_0;
    void* m_owner;
    void* m_user;
    C415C90_Src2* m_src;
    u8 m_10[0x0C];
    void Init(void* owner, void* user) { m_owner = owner; m_user = user; }
    void Attach(C415C90_Src2* src) { m_src = src; src->GetRegistry()->Add(m_10, this); }
};
struct C415C90_Table1 { u8 pad[PMR_SIZEOF_NetTypePair + PMR_NETTYPEPAIR_C]; C415C90_Src1* m_1c; u8 pad20[PMR_SIZEOF_NetTypePair - sizeof(void*)]; C415C90_Src1* m_2c; };
struct C415C90_Table2 { u8 pad[PMR_NETTYPEPAIR_C]; C415C90_Src2* m_c; u8 pad10[PMR_SIZEOF_NetTypePair - sizeof(void*)]; C415C90_Src2* m_1c; };
struct C415C90_Owner { u8 pad[PMR_NETPROC_GAME_TYPEPAIRS]; C415C90_Table2* m_1ad0; u8 pad1ad4[PMR_NETPROC_GAME_MESSAGEPAIRS - PMR_NETPROC_GAME_TYPEPAIRS - sizeof(void*)]; C415C90_Table1* m_1b04; };
class C415C90
{
public:
    int m_0;
    C415C90_Link1 m_4;
    C415C90_Link2 m_18;
    void Attach(C415C90_Owner* o);
};
// FUNCTION: PMR 0x00415C90
void C415C90::Attach(C415C90_Owner* o)
{
    m_4.Attach(o->m_1b04->m_1c);
    m_18.Init(o, this);
    m_18.Attach(o->m_1ad0->m_c);
}
class C42D9B0_Links
{
public:
    int m_0;
    C415C90_Link1 m_4;
    C415C90_Link2 m_18;
    void Attach(C415C90_Owner* o);
};
// FUNCTION: PMR 0x0042D9B0
void C42D9B0_Links::Attach(C415C90_Owner* o)
{
    m_4.Attach(o->m_1b04->m_2c);
    m_18.Init(o, this);
    m_18.Attach(o->m_1ad0->m_1c);
}

// FUNCTION: PMR 0x004145E0 // PSP: Player_AI::~Player_AI()
Player_AI::~Player_AI()
{
}
// FUNCTION: PMR 0x004147F0 sym=??1Player_PMR_TrackLogic@@UAE@XZ

struct S41FA20_Info { u8 pad[0x10]; float m_10; float m_14; float m_18; };
class Thing_PMR_Kart_5
{
public:
    virtual void V0(); virtual void V1();
    virtual S41FA20_Info* GetInfo();
    u8 pad4[PMR_KPAD(0x4, 0x134)];
    u32 m_flags;
    u8 pad138[PMR_KPAD(0x138, 0x490)];
    float m_490;
    float m_494;
    float m_498;
    u8 pad49c[PMR_KPAD(0x49C, 0x8FC)];
    int m_8fc;
    void F41F8C0();
    void Spinout();
};
// FUNCTION: PMR 0x0041FA20 // PSP: Thing_PMR_Kart::Spinout()
void Thing_PMR_Kart_5::Spinout()
{
    m_flags |= 0x4000;
    m_8fc = 1300;
    m_490 = GetInfo()->m_10 * 12000.0f;
    m_494 = GetInfo()->m_14 * 12000.0f;
    m_498 = GetInfo()->m_18 * 12000.0f;
    F41F8C0();
}

namespace IO { class InputManager { public: void FFEnable(int handle, bool on); }; }
class C410180_Node
{
public:
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3();
    virtual int IsActive();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x30)];
    C410180_Node* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x4C - 0x20, 0x34)];
    int m_4c;
    u8 pad50[0x5C - 0x50];
    int m_5c;
    u8 m_60;
};
struct C410180_List { u8 pad[PMR_VIEW_SIZE(0x2C, 0x40)]; C410180_Node* m_head; };
struct C410180_Owner { u8 pad[PMR_VIEW_SIZE(0xBC, 0xE0)]; C410180_List* m_bc; };
class C410180_Base { public: u8* F4446A0(int id); bool IsSet(int id) { return *F4446A0(id) != 0; } };
class GameSettings_Process_Game : public C410180_Base
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x20F8, 0x2118)];
    C410180_Owner* m_20f8;
    u8 pad20fc[PMR_VIEW_SIZE(0x3B3C - 0x20FC, 0x3BB0 - 0x2120)];
    void* m_3b3c;
    void SetPlayerControls();
    int GetMCP();
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(GameSettings_Process_Game, m_20f8) == 0x2118
              && __builtin_offsetof(GameSettings_Process_Game, m_3b3c) == 0x3BB0), "unit_00410000.cpp: GameSettings_Process_Game view (pmr/GameSettings_Process.h m_pThingManager / m_mcp)");
#endif
class C4156C0_Item { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual bool IsFinished(); };
class C4156C0_Registry { public: virtual void V0(); PMR_VDTOR_2ND virtual void Add(C4156C0_Item* it, int flag); };
class C4156C0_Owner { public: virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4(); virtual C4156C0_Registry* GetRegistry(); };
class C4156C0_Signal { public: virtual void V0(); C4156C0_Owner* m_slot; C4156C0_Registry* GetRegistry() { return m_slot ? m_slot->GetRegistry() : 0; } };
class Player_Manager
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x68 : 0x34];
    C41BB40_Comp* m_34;
    int m_count;
    int m_finished;
    C4156C0_Signal m_signal;
    C4156C0_Registry* GetRegistry() { return m_signal.GetRegistry(); }
    void AddPlayer(C4156C0_Item* it);
    void Remove(C4156C0_Item* it);
};
// FUNCTION: PMR 0x004156C0 // PSP: Player_Manager::AddPlayer(Player_Base*)
void Player_Manager::AddPlayer(C4156C0_Item* it)
{
    m_count++;
    if (it->IsFinished())
        m_finished++;
    if (GetRegistry())
        GetRegistry()->Add(it, 1);
}

struct S41F8C0_Info { u8 pad[0x40]; };
class __declspec(align(16)) C41F8C0_Vec
{
public:
    void InvTransform(const void* v, const S41F8C0_Info* m);
    float x, y, z, w;
};
#if defined(_MSC_VER)
class Vector { public: void TransformOrientation(const C41F8C0_Vec* v, const S41F8C0_Info* m); float v[4]; };
#else
class alignas(16) Vector { public: void TransformOrientation(const C41F8C0_Vec* v, const S41F8C0_Info* m); float v[4]; };
#endif
class Thing_PMR_Kart_3
{
public:
    virtual void V0(); virtual void V1();
    virtual S41F8C0_Info* GetInfo();
    u8 pad4[PMR_KPAD(0x4, 0x490)];
    float m_490[3];
    u8 pad49c[0x4C0 - 0x49C];
    float m_4c0[16];
    Vector m_500;
    void RefreshAngularVelocity();
};
// FUNCTION: PMR 0x0041F8C0 // PSP: Thing_PMR_Kart::RefreshAngularVelocity()
void Thing_PMR_Kart_3::RefreshAngularVelocity()
{
    C41F8C0_Vec t;
    t.InvTransform(m_490, GetInfo());
    C41F8C0_Vec s;
    s.x = t.x * m_4c0[0];
    s.y = t.y * m_4c0[5];
    s.z = t.z * m_4c0[10];
    m_500.TransformOrientation(&s, GetInfo());
}

class C415420_Writer
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V1(c0) PMR_V1(c1) PMR_V1(c2)
    virtual void WriteInt(int v, __w64 int ctx);
    virtual void V12();
    virtual void WriteShort(s16 v, __w64 int ctx);
    virtual void V14();
    virtual void WriteByte(u8 v, __w64 int ctx);
};
class C415420
{
public:
    int m_0;
    int m_4;
    u8 m_8;
    u8 m_9;
    s16 m_a;
    s16 m_c;
    s16 m_e;
    s16 m_10;
    void Write(__w64 int ctx, __w64 int unused, C415420_Writer* w);
};
// FUNCTION: PMR 0x00415420
void C415420::Write(__w64 int ctx, __w64 int unused, C415420_Writer* w)
{
    w->WriteInt(m_0, ctx);
    w->WriteInt(m_4, ctx);
    w->WriteByte(m_8, ctx);
    w->WriteByte(m_9, ctx);
    w->WriteShort(m_a, ctx);
    w->WriteShort(m_c, ctx);
    w->WriteShort(m_e, ctx);
    w->WriteShort(m_10, ctx);
}

class C4154A0_Reader
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2)
    virtual void ReadInt(__w64 int ctx, int* v);
    virtual void V4();
    virtual void ReadShort(__w64 int ctx, s16* v);
    virtual void V6();
    virtual void ReadByte(__w64 int ctx, u8* v);
};
struct S4154A0_Bytes
{
    u8 m_0, m_1;
    void Read(__w64 int ctx, C4154A0_Reader* r) { r->ReadByte(ctx, &m_0); r->ReadByte(ctx, &m_1); }
};
struct S4154A0_Shorts
{
    s16 m_0, m_2, m_4, m_6;
    void Read(__w64 int ctx, C4154A0_Reader* r) { r->ReadShort(ctx, &m_0); r->ReadShort(ctx, &m_2); r->ReadShort(ctx, &m_4); r->ReadShort(ctx, &m_6); }
};
class C4154A0
{
public:
    int m_0;
    int m_4;
    S4154A0_Bytes m_8;
    S4154A0_Shorts m_a;
    void Read(__w64 int ctx, C4154A0_Reader* r);
};
// FUNCTION: PMR 0x004154A0
void C4154A0::Read(__w64 int ctx, C4154A0_Reader* r)
{
    r->ReadInt(ctx, &m_0);
    r->ReadInt(ctx, &m_4);
    m_8.Read(ctx, r);
    m_a.Read(ctx, r);
}

class C4107B0_Entry;
struct S4107B0_Link { int m_0; C4107B0_Entry* m_4; void LinkTo(C4107B0_Entry* e); };
class C4107B0_Entry { public: void F45BFB0(int c); void F45BF90(S4107B0_Link* l); };
inline void S4107B0_Link::LinkTo(C4107B0_Entry* e)
{
    e->F45BFB0(0);
    m_4 = e;
    e->F45BF90(this);
}
struct S41F930_Info { u8 pad[0x40]; };
class Vector_2;
class __declspec(align(16)) C41F930_Vec
{
public:
    void InvTransform(const Vector_2* v, const S41F930_Info* m);
    float x, y, z, w;
};
class Vector_2
{
public:
    void Set(const void* p);
    void TransformOrientation(const C41F930_Vec* v, const S41F930_Info* m);
    float v[4];
};
class Thing_PMR_Kart_4
{
public:
    virtual void V0(); virtual void V1();
    virtual S41F930_Info* GetInfo();
    u8 pad4[PMR_KPAD(0x4, 0x490)];
    Vector_2 m_490;
    u8 pad4a0[0x4C0 - 0x4A0];
    float m_4c0[16];
    Vector_2 m_500;
    void SetAngularVelocity(const void* p);
};
// FUNCTION: PMR 0x0041F930 // PSP: Thing_PMR_Kart::SetAngularVelocity(Vector*)
void Thing_PMR_Kart_4::SetAngularVelocity(const void* p)
{
    if (p)
        m_500.Set(p);
    C41F930_Vec t;
    t.InvTransform(&m_500, GetInfo());
    t.x /= m_4c0[0];
    t.y /= m_4c0[5];
    t.z /= m_4c0[10];
    m_490.TransformOrientation(&t, GetInfo());
}

class C415610_Visitor
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void VisitBytes(__w64 int ctx, void* p, int n);
    virtual void V2();
    virtual void VisitInt(__w64 int ctx, int* v);
    virtual void VisitObj(__w64 int ctx, void* o);
    virtual void V5(); virtual void V6();
    virtual void VisitByte(__w64 int ctx, u8* v);
};
extern "C" C415610_Visitor* GetVisitor_4AE5D0();
struct S415610_Named
{
    u8 m_flag;
    char m_name[0x40];
    u8 pad41[3];
    int m_44;
    void Visit(__w64 int ctx, C415610_Visitor* v) { v->VisitByte(ctx, &m_flag); v->VisitInt(ctx, &m_44); v->VisitBytes(ctx, m_name, 0x40); }
};
class C415610_Rec { public: void Read(__w64 int ctx, C415610_Visitor* v); };
class C415610
{
public:
    u8 m_tag;
    u8 pad1[3];
    int m_4;
    union
    {
        S415610_Named m_named;
        int m_handle;
    };
    C415610_Rec* Rec() { return (C415610_Rec*)&m_handle; }
    void Visit(__w64 int ctx);
};
// FUNCTION: PMR 0x00415610
void C415610::Visit(__w64 int ctx)
{
    C415610_Visitor* v = GetVisitor_4AE5D0();
    v->VisitByte(ctx, &m_tag);
    v->VisitObj(ctx, &m_4);
    switch (m_tag)
    {
    case 2:
        Rec()->Read(ctx, v);
        break;
    case 1:
        v->VisitObj(ctx, &m_handle);
        break;
    case 0:
        m_named.Visit(ctx, v);
        break;
    }
}

class C415990_Item { public: void Init(int a, const char* b); u8 pad[PMR_PLAYER_REMOTE]; u8 m_60; };
class Player_Manager_2
{
public:
    u8 pad0[PMR_PLAYERMGR_PROCESSES];
    C41BB40_Comp* m_34;
    void CreateNetInstance(C415990_Item* it, int mode);
    void AddPlayer(C415990_Item* it);
    __forceinline C415990_Item* Create(u32 hash, int id, const char* arg, u8 flag, int mode)
    {
        C41BB40_B24* m = m_34;
        S4158B0_Node* f = m->m_0;
        C415990_Item* it = f->Create(hash, &flag);
        if (it)
        {
            it->Init(id, arg);
            C41BB40_E2* e = m_34;
            C41BB40_B74* g = static_cast<C41BB40_Comp*>(e);
            g->m_0->SetCodeVariable(0x7DD, id, 0, 0, 0, 0);
            if (!it->m_60)
            {
                CreateNetInstance(it, mode);
                AddPlayer(it);
            }
        }
        return it;
    }
    C415990_Item* CreateHumanPlayer(int id, const char* arg, u8 flag);
    C415990_Item* CreateAIPlayer(int id, const char* arg, u8 flag);
};
// FUNCTION: PMR 0x00415990 // PSP: Player_Manager::CreateHumanPlayer(unsigned int, const char*, bool)
C415990_Item* Player_Manager_2::CreateHumanPlayer(int id, const char* arg, u8 flag)
{
    return Create(0x12991031, id, arg, flag, 0);
}
// FUNCTION: PMR 0x00415A20 // PSP: Player_Manager::CreateAIPlayer(unsigned int, const char*, bool)
C415990_Item* Player_Manager_2::CreateAIPlayer(int id, const char* arg, u8 flag)
{
    return Create(0x18465169, id, arg, flag, 1);
}

PMR_VIEW_SIZE_CHECK(Player_Human, PMR_SIZEOF_Player_Human)
PMR_VIEW_SIZE_CHECK(Player_AI, PMR_SIZEOF_Player_AI)

// FUNCTION: PMR 0x004152E0 // PSP: Player_Human::Player_Human()
Player_Human::Player_Human() : m_ffModel(-2)
{
    m_keyHistoryPos = 0;
}
// FUNCTION: PMR 0x00415400 sym=??_GPlayer_Human@@UAEPAXI@Z
// FUNCTION: PMR 0x004153F0 sym=??_EPlayer_Human@@WHI@AEPAXI@Z

// FUNCTION: PMR 0x00414710 // PSP: Player_AI::Player_AI()
Player_AI::Player_AI()
{
}
// FUNCTION: PMR 0x00414CE0 sym=??_GPlayer_AI@@UAEPAXI@Z
// FUNCTION: PMR 0x00414880 sym=??_EPlayer_AI@@WHI@AEPAXI@Z

struct S414FD0_Keys
{
    u8 bits[5];
    bool Any() const
    {
        int i = sizeof(bits);
        do
        {
            i--;
            if (bits[i])
                return true;
        } while (i);
        return false;
    }
};
class C414FD0_Panel { public: virtual void V0(); virtual bool Query(int id, int a, int b); };
#if defined(_MSC_VER)
#define C414FD0_HELD(p, id, a, b) ((p).Query(id, a, b))
#else
static inline bool C414FD0_Held(C414FD0_Panel* p, int id, int a, int b) { typedef bool (*Fn)(void*, u32, u32, char); return (*(Fn**)p)[1](p, (u32)id, (u32)a, (char)b); }
#define C414FD0_HELD(p, id, a, b) C414FD0_Held(&(p), id, a, b)
#endif
class C414FD0
{
public:
    u8 pad0[PMR_VIEW_SIZE(0xB4, 0xF0)];
    C414FD0_Panel m_b4;
    u8 padb8[PMR_VIEW_SIZE(0x210 - 0xB8, 0x250 - 0xF8)];
    S414FD0_Keys m_keys;
    u8 pad215[PMR_VIEW_SIZE(0x370 - 0x215, 0x3B0 - 0x255)];
    S414FD0_Keys m_history[16];
    u32 m_historyPos;
    S414FD0_Keys GetKeys() { return m_keys; }
    void Advance();
    void Record();
};
// FUNCTION: PMR 0x00414FD0
void C414FD0::Record()
{
    if (C414FD0_HELD(m_b4, 0x17, 0, 0))
    {
        if (!GetKeys().Any())
            return;
        m_history[m_historyPos] = m_keys;
        if (++m_historyPos >= 16)
            m_historyPos = 0;
        Advance();
    }
    else
        m_historyPos = 0;
}

struct S414EC0_Keys
{
    u8 bits[5];
    bool TestBit(u32 n) { return (bits[n >> 3] & (1 << (n & 7))) != 0; }
};
class C414EC0
{
public:
    u8 pad0[PMR_PLAYER_NUM];
    int m_4c;
    u8 pad50[PMR_PLAYER_REMOTE - PMR_PLAYER_NUM - 4];
    u8 m_60;
    u8 pad61[PMR_VIEW_SIZE(0x370 - 0x61, 0x3B0 - 0x89)];
    S414EC0_Keys m_history[16];
    u32 m_historyPos;
    void CheckCode();
};
// FUNCTION: PMR 0x00414EC0
void C414EC0::CheckCode()
{
    if (m_historyPos == 7 && m_history[1].TestBit(0) && m_history[2].TestBit(1) && m_history[3].TestBit(0)
        && m_history[4].TestBit(0) && m_history[5].TestBit(1) && m_history[6].TestBit(0) && !m_60
        && Singleton<GameSettings_Process>::pSingleton->GetCodeVariable(0xDA, 0, 0, 0, 0) == 1)
    {
        Singleton<GameSettings_Process>::pSingleton->SetCodeVariable(0x7E6, m_4c, 0, 0, 0, 0);
        Singleton<GameSettings_Process>::pSingleton->SetCodeVariable(0x7E6, m_4c, 1, 0, 1, 0);
    }
}

struct S41FC10_Rot { float r[3][4]; };
class __declspec(align(16)) S41FC10_Vec
{
public:
    void Rotate(const S41FC10_Vec* v, const S41FC10_Rot* rot);
    float x, y, z, w;
};
struct S41FC10_Xform { S41FC10_Rot m_0; float m_30, m_34, m_38; };
class C41FC10
{
public:
    virtual void V0(); virtual void V1();
    virtual S41FC10_Xform* GetXform();
    u8 pad4[PMR_KPAD(0x4, 0x30)];
    u32 m_flags;
    u8 pad34[PMR_KPAD(0x34, 0x140)];
    float m_140, m_144, m_148;
    void MoveOrigin(float x, float y, float z);
};
// FUNCTION: PMR 0x0041FC10
void C41FC10::MoveOrigin(float x, float y, float z)
{
    S41FC10_Vec d;
    S41FC10_Vec r;
    d.x = x - m_140;
    d.y = y - m_144;
    d.z = z - m_148;
    r.Rotate(&d, &GetXform()->m_0);
    GetXform()->m_30 -= r.x;
    GetXform()->m_34 -= r.y;
    GetXform()->m_38 -= r.z;
    m_flags |= 0x4000;
    m_140 = x;
    m_144 = y;
    m_148 = z;
}

// FUNCTION: PMR 0x00414890 sym=??0?$Control_Game@$0CG@@@QAE@XZ
template <int N> Control_Game<N>::Control_Game()
{
    memcpy(m_lastValue, m_value, sizeof(m_lastValue));
    memset(m_value, 0, sizeof(m_value));
    m_down.Clear();
    m_up.Clear();
    memset(m_lastValue, 0, sizeof(m_lastValue));
    memset(m_multiTapTimer, 0, sizeof(m_multiTapTimer));
    memset(m_taps, 0, sizeof(m_taps));
    memset(m_cleared, 0, sizeof(m_cleared));
}
template Control_Game<38>::Control_Game();

struct S418B00_Set;
class FileStreaming_Process
{
public:
    void StallWhileLoadingThreadRunning();
    int LoadDataPack(int key, int a, int b, int c, int d);
    S418B00_Set* InitializeDataPack(int q, int a, int b);
    void RefreshTextures(S418B00_Set* s);
    int GetScript(S418B00_Set* s, int id);
    void ReleaseAllDataPacks(int a, int b);
    u32 GetDataPackIDs(int name, int entry, u32* out, int max, int order);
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
    u8 pad0[0x1BC];
    u32 GetState(u32 hash);
};
struct S418B00_Set { u8 pad[0x2C]; u32 m_count; u16* m_ids; };
namespace Gfx { class GFX_Base { public: void UnloadTexture(u16 id); }; }

class __declspec(align(16)) C41FB10_Vec
{
public:
    C41FB10_Vec& operator=(const C41FB10_Vec& o);
    void SetScaled(const C41FB10_Vec* v, float s);
    void SetDiff(const C41FB10_Vec* a, const C41FB10_Vec* b);
    void F47B900(const C41FB10_Vec* v);
    void Cross(const C41FB10_Vec* a, const C41FB10_Vec* b);
    void SetSum(const C41FB10_Vec* a, const C41FB10_Vec* b);
    float x, y, z, w;
};
struct C41FB10_Mtx { C41FB10_Vec m_0, m_10, m_20, m_pos; };
class Thing_PMR_Kart_6
{
public:
    virtual void V0(); virtual void V1();
    virtual C41FB10_Mtx* GetMatrix();
    virtual C41FB10_Vec* GetPos();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x134)];
    u32 m_flags;
    u8 pad138[PMR_KPAD(0x138, 0x4A0)];
    C41FB10_Vec m_linVel;
    C41FB10_Vec m_angVel;
    u8 pad4c0[0x500 - 0x4C0];
    C41FB10_Vec m_500;
    void ProcessForce(const C41FB10_Vec* at, const C41FB10_Vec* dir, float amount);
};
// FUNCTION: PMR 0x0041FB10 // PSP: Thing_PMR_Kart::ProcessForce(Vector*, Vector*, float)
void Thing_PMR_Kart_6::ProcessForce(const C41FB10_Vec* at, const C41FB10_Vec* dir, float amount)
{
    C41FB10_Vec imp;
    C41FB10_Vec torque;
    C41FB10_Vec arm;
    C41FB10_Vec pos;
    C41FB10_Vec spin;
    C41FB10_Vec point;
    pos = *GetPos();
    imp.SetScaled(dir, amount);
    arm.SetDiff(at, &GetMatrix()->m_pos);
    pos.F47B900(dir);
    spin.Cross(&m_500, &arm);
    point.SetSum(GetPos(), &spin);
    torque.Cross(&arm, &imp);
    m_flags |= 0x4000000;
    m_linVel.x += imp.x;
    m_linVel.y += imp.y;
    m_linVel.z += imp.z;
    m_angVel.x += torque.x;
    m_angVel.y += torque.y;
    m_angVel.z += torque.z;
}

class __declspec(align(16)) C41F7B0_Vec
{
public:
    void SetSum(const C41F7B0_Vec* a, const C41F7B0_Vec* b);
    float x, y, z, w;
};
struct C41F7B0_Mtx { void SetIdentity(); float& At(int r, int c) { return m[r][c]; } float m[4][4]; };
struct C41F7B0_Box { C41F7B0_Vec m_0, m_size, m_20; };
struct C41F7B0_Shape { C41F7B0_Vec m_0, m_10; };
struct C41F7B0_Desc { u8 pad0[0xC]; u8 m_c; u8 padd[3]; C41F7B0_Shape* m_10; u8 pad14[PMR_VIEW_SIZE(0x30 - 0x14, 0x48 - 0x18)]; float m_30, m_34, m_38; };
struct C41F7B0_DescRef { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; C41F7B0_Desc** m_4; };
struct C41F7B0_Mass { u8 pad0[4]; float m_4; };
struct C41F7B0_MassRef { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; C41F7B0_Mass* m_4; };
struct C41F7B0_Model { u8 pad0[PMR_KSCRIPT(0xB4)]; C41F7B0_MassRef* m_b4; C41F7B0_DescRef* m_b8; };
class Thing_PMR_Kart_2
{
public:
    virtual void V0();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x138)];
    C41F7B0_Model* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x140)];
    C41F7B0_Vec m_140;
    u8 pad150[PMR_KPAD(0x150, 0x4C0)];
    C41F7B0_Mtx m_invInertia;
    C41F7B0_Desc* Desc() { return *m_138->m_b8->m_4; }
    float Mass() { return m_138->m_b4->m_4->m_4; }
    void InitInverseBodyInertiaTensor();
};
// FUNCTION: PMR 0x0041F7B0 // PSP: Thing_PMR_Kart::InitInverseBodyInertiaTensor()
void Thing_PMR_Kart_2::InitInverseBodyInertiaTensor()
{
    m_invInertia.SetIdentity();
    C41F7B0_Box box;
    memset(&box, 0, sizeof(box));
    C41F7B0_Desc* d = Desc();
    if (!d->m_c)
    {
        C41F7B0_Shape* s = d->m_10;
        box.m_size.SetSum(&s->m_10, &m_140);
        box.m_0.SetSum(&s->m_0, &m_140);
    }
    m_invInertia.At(0, 0) = 1.0f / ((box.m_size.y * box.m_size.y + box.m_size.z * box.m_size.z) * Desc()->m_30 * Mass());
    m_invInertia.At(1, 1) = 1.0f / ((box.m_size.x * box.m_size.x + box.m_size.z * box.m_size.z) * Desc()->m_34 * Mass());
    m_invInertia.At(2, 2) = 1.0f / ((box.m_size.x * box.m_size.x + box.m_size.y * box.m_size.y) * Desc()->m_38 * Mass());
}

class StateManager { public: void* pad0[4]; Game_3* m_10; void SetNextState(u32 title, u32 text); };

// FUNCTION: PMR 0x00415840
void Player_Manager::Remove(C4156C0_Item* it)
{
    m_count--;
    if (it->IsFinished())
        m_finished--;
    if (GetRegistry())
        GetRegistry()->Add(it, 1);
    C41BB40_B24* b = m_34;
    b->m_0->Remove(it);
}

class C414640
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x60, 0x88)];
    u8 m_60;
    u8 pad61[PMR_VIEW_SIZE(0x500 - 0x61, 0x620 - 0x89)];
    C414FD0_Panel m_500;
    u8 pad504[PMR_VIEW_SIZE(0x65C - 0x504, 0x780 - 0x628)];
    S414FD0_Keys m_65c;
    u8 pad661[PMR_VIEW_SIZE(0x7BE - 0x661, 0x8E2 - 0x785)];
    S414FD0_Keys m_history[16];
    u8 pad80e[2];
    u32 m_historyPos;
    S414FD0_Keys GetKeys() { return m_65c; }
    void Record();
};
// FUNCTION: PMR 0x00414640
void C414640::Record()
{
    if (!m_60 && C414FD0_HELD(m_500, 0x17, 0, 0))
    {
        if (!GetKeys().Any())
            return;
        m_history[m_historyPos] = m_65c;
        if (++m_historyPos < 16)
            return;
    }
    m_historyPos = 0;
}

class C417CC0_Kart;
struct StreamLoop { StreamLoop(const StreamLoop& o) : m_0(o.m_0) {} u32 m_0; };   // lib4ad/music.hh
class AudioStream { public: void Pause(bool p); void Stop(); static StreamLoop FLAG_LOOP; };
class StreamingAudio { public: AudioStream* GetStream(int i); };

struct S41E9C0_WheelDef { u8 m_0, m_1, m_2, m_3; u8 pad4[0x10]; };
struct S41E9C0_Tuning
{
    u8 pad0[PMR_VIEW_SIZE(0x1C, 0x38)];
    float m_1c;
    u8 pad20[PMR_VIEW_SIZE(0x38 - 0x20, 0x1C)];
    u32 m_wheelCount;
    S41E9C0_WheelDef* m_wheels;
    u8 pad40[PMR_VIEW_SIZE(0x58 - 0x40, 0x30)];
    float m_58;
    float m_5c;
};
struct S41E9C0_Model { u8 pad[PMR_KSCRIPT(0xBC)]; S41E9C0_Tuning* m_bc; };
struct S41E9C0_Wheel { float m_0; float m_4; u8 pad8[PMR_KPAD(0x5D4, 0x5EC)]; float m_20; u8 pad24[PMR_KPAD(0x5F0, 0x62C)]; };
class Motion { public: void ExtractBlendedKeyFrame(__w64 unsigned int t); };
class Thing_PMR_Kart
{
public:
    u8 pad0[PMR_KPAD(0x0, 0x134)];
    u32 m_flags;
    S41E9C0_Model* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x250)];
    Motion m_250;
    u8 pad251[PMR_KPAD(0x251, 0x510)];
    float m_510, m_514, m_518;
    u8 pad51c[PMR_KPAD(0x51C, 0x56C)];
    float m_56c;
    u8 pad570[PMR_KPAD(0x570, 0x57C)];
    float m_57c;
    u8 pad580[PMR_KPAD(0x580, 0x58C)];
    float m_58c;
    u8 pad590[PMR_KPAD(0x590, 0x59C)];
    float m_59c;
    u8 pad5a0[PMR_KPAD(0x5A0, 0x5CC)];
    S41E9C0_Wheel m_wheels[4];
    u8 pad74c[PMR_KPAD(0x74C, 0x8D4)];
    float m_8d4;
    u8 pad8d8[PMR_KPAD(0x8D8, 0x900)];
    int m_900;
    u8 pad904[PMR_KPAD(0x904, 0x9D8)];
    float m_9d8;
    bool TestFlag(int bit) { return (m_flags >> bit) & 1; }
    void Extract_Keyframes(__w64 unsigned int t);   // (t: a Gfx::AnimNode*)
};

// FUNCTION: PMR 0x0041E9C0 // PSP: Thing_PMR_Kart::Extract_Keyframes(Gfx::AnimNode*)
void Thing_PMR_Kart::Extract_Keyframes(__w64 unsigned int t)
{
    m_250.ExtractBlendedKeyFrame(t);
    for (u32 i = 0; i < m_138->m_bc->m_wheelCount; i++)
    {
        S41E9C0_WheelDef* wd = &m_138->m_bc->m_wheels[i];
        if (!TestFlag(25) && m_138->m_bc->m_58 != 0.0f && wd->m_3 != 2)
        {
            m_wheels[i].m_0 = (m_wheels[i].m_20 + m_138->m_bc->m_5c) / m_138->m_bc->m_58;
            m_wheels[i].m_4 = (cosf(m_wheels[i].m_0) - 1.0f) * m_138->m_bc->m_58;
            if (wd->m_3 == 1)
            {
                m_wheels[i].m_0 *= -1.0f;
                m_wheels[i].m_4 *= -1.0f;
            }
        }
    }
    if (!TestFlag(25))
    {
        float s = m_8d4 * 1.2732395f;
        s = s * m_138->m_bc->m_1c * 10.0f;
        if (s < 0.0f)
            s *= 0.99f;
        m_56c = s;
        if (m_900 <= 0)
        {
            if (!TestFlag(21))
            {
                m_9d8 += g_fDeltaTimeSec * 4.0f;
                if (m_9d8 > 1.0f)
                    m_9d8 = 1.0f;
            }
            else
            {
                m_9d8 -= g_fDeltaTimeSec * 4.0f;
                if (m_9d8 < 0.0f)
                    m_9d8 = 0.0f;
            }
        }
        m_57c = -(m_510 * m_9d8);
        m_58c = -(m_514 * m_9d8);
        m_59c = -(m_518 * m_9d8);
    }
}

struct S41FFC0_Info { u8 pad[0x40]; };
class __declspec(align(16)) C41FFC0_Vec
{
public:
    C41FFC0_Vec& operator=(const C41FFC0_Vec& o) { Set(&o); return *this; }
    void Set(const C41FFC0_Vec* v);
    C41FFC0_Vec& SetIdentity();
    void InvTransform(const C41FFC0_Vec* v, const S41FFC0_Info* m);
    void Transform(const C41FFC0_Vec* v, const S41FFC0_Info* m);
    float LenSq();
    void Rotate(const void* m);
    float x, y, z, w;
};
struct S41FFC0_Mass { u8 pad0[4]; float m_4; };
struct S41FFC0_Limit { u8 pad0[PMR_VIEW_SIZE(0x24, 0x30)]; float m_24; };
struct S41FFC0_P4 { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S41FFC0_Mass* m_4; };
struct S41FFC0_P4b { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S41FFC0_Limit* m_4; };
struct S41FFC0_Def { u8 pad0[PMR_KSCRIPT(0xB4)]; S41FFC0_P4* m_b4; S41FFC0_P4b* m_b8; };
struct S41FFC0_Pos { float x, y, z; };
struct S41FFC0_Mtx { u8 pad0[0x10]; u8 m_10[0x30]; };
class Thing_PMR_Kart_8
{
public:
    virtual void V0(); virtual void V1();
    virtual S41FFC0_Mtx* GetInfo();
    virtual S41FFC0_Pos* GetPos();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x30)];
    u32 m_30;
    u8 pad34[PMR_KPAD(0x34, 0x134)];
    u32 m_134;
    S41FFC0_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x490)];
    C41FFC0_Vec m_490;
    C41FFC0_Vec m_4a0;
    C41FFC0_Vec m_4b0;
    float m_4c0[16];
    u8 pad500[PMR_KPAD(0x500, 0x5B8)];
    int m_5b8;
    u8 pad5bc[PMR_KPAD(0x5BC, 0x904)];
    int m_904;
    u8 pad908[PMR_KPAD(0x908, 0xA24)];
    float m_a24;
    void RefreshAngularVelocity();
    bool TestA(int bit) { return (m_30 >> bit) & 1; }
    bool TestB(int bit) { return (m_134 >> bit) & 1; }
    void IntegrateNonLateral();
};
// FUNCTION: PMR 0x0041FFC0 // PSP: Thing_PMR_Kart::IntegrateNonLateral()
void Thing_PMR_Kart_8::IntegrateNonLateral()
{
    // GLOBAL: PMR 0x0050AB98
    static float s_script_peelout_angVel_Limiter = 9.0f;
    float s = g_fDeltaTimeSec / m_138->m_b4->m_4->m_4;
    if (TestA(7))
    {
        m_4a0 = m_4b0.SetIdentity();
        return;
    }
    GetPos()->x += s * m_4a0.x;
    GetPos()->y += s * m_4a0.y;
    GetPos()->z += s * m_4a0.z;
    if (TestB(5))
    {
        m_904 += g_iDeltaTimeMS;
        m_4b0.Rotate(GetInfo()->m_10);
    }
    m_490.x += g_fDeltaTimeSec * m_4b0.x;
    m_490.y += g_fDeltaTimeSec * m_4b0.y;
    m_490.z += g_fDeltaTimeSec * m_4b0.z;
    RefreshAngularVelocity();
    if (m_5b8 == 0 || m_a24 < 1.0f)
    {
        float lim = m_138->m_b8->m_4->m_24;
        if (m_a24 < 1.0f)
            lim = s_script_peelout_angVel_Limiter;
        C41FFC0_Vec loc;
        loc.InvTransform(&m_490, (S41FFC0_Info*)GetInfo());
        C41FFC0_Vec t;
        t.x = loc.x * m_4c0[0];
        t.y = loc.y * m_4c0[5];
        t.z = loc.z * m_4c0[10];
        float l2 = t.LenSq();
        if (l2 > lim * lim)
        {
            float f = lim / sqrtf(l2);
            t.x *= f;
            t.y *= f;
            t.z *= f;
            loc.x = t.x / m_4c0[0];
            loc.y = t.y / m_4c0[5];
            loc.z = t.z / m_4c0[10];
            m_490.Transform(&loc, (S41FFC0_Info*)GetInfo());
        }
    }
    m_4a0.SetIdentity();
    m_4b0.SetIdentity();
}

extern "C" int __cdecl _stricmp(const char* a, const char* b);
struct S41FCC0_Info { u8 pad0[0x30]; float m_30[4]; };
class __declspec(align(16)) S41FCC0_Vec
{
public:
    void Set(const S41FCC0_Vec* v);
    void SetDiff(const S41FCC0_Vec* a, const void* b);
    void Cross(const S41FCC0_Vec* a, const S41FCC0_Vec* b);
    void Transform(const S41FCC0_Vec* v, const S41FCC0_Info* m);
    void InvTransform(const S41FCC0_Vec* v, const S41FCC0_Info* m);
    float LenSq();
    float x, y, z, w;
};
float Dot_41FCC0(const S41FCC0_Vec* a, const S41FCC0_Vec* b);
struct S41FCC0_Mass { u8 pad0[4]; float m_4; };
struct S41FCC0_P4m { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S41FCC0_Mass* m_4; };
struct S41FCC0_Rest { u8 pad0[8]; float m_8; };
struct S41FCC0_Mat { u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; S41FCC0_Rest* m_2c; };   // Script_Physical_Properties::m_surfaceScript
struct S41FCC0_Lim { S41FCC0_Mat* m_0; u8 pad4[PMR_VIEW_SIZE(0x24 - 4, 0x28)]; float m_24; };
struct S41FCC0_P4l { u8 pad0[PMR_VIEW_SIZE(4, 0x8)]; S41FCC0_Lim* m_4; };
struct S41FCC0_Def { u8 pad0[PMR_KSCRIPT(0xB4)]; S41FCC0_P4m* m_b4; S41FCC0_P4l* m_b8; };
struct S41FCC0_Pos { float x, y, z; };
class Thing_PMR_Kart_7
{
public:
    PMR_V1(v0) PMR_V1(v1)
    virtual S41FCC0_Info* GetInfo();
    virtual S41FCC0_Pos* GetVel();
    PMR_KVGAP16 u8 pad10[PMR_KPAD(0x10, 0x137)];
    u8 m_137;
    S41FCC0_Def* m_138;
    u8 pad13c[PMR_KPAD(0x13C, 0x490)];
    S41FCC0_Vec m_490;
    u8 pad4a0[0x4C0 - 0x4A0];
    float m_4c0[16];
    u8 pad500[PMR_KPAD(0x500, 0x5B8)];
    u32 m_5b8;
    void RefreshAngularVelocity();
    void ProcessImpulse(const S41FCC0_Vec* n, const S41FCC0_Vec* p, const S41FCC0_Vec* v, float e);
};
// FUNCTION: PMR 0x0041FCC0 // PSP: Thing_PMR_Kart::ProcessImpulse(Vector*, Vector*, Vector*, float)
void Thing_PMR_Kart_7::ProcessImpulse(const S41FCC0_Vec* n, const S41FCC0_Vec* p, const S41FCC0_Vec* v, float e)
{
    S41FCC0_Vec vel;
    vel.Set(v);
    S41FCC0_Vec r;
    r.SetDiff(p, GetInfo()->m_30);
    float d = Dot_41FCC0(&vel, n);
    float num = -(e * m_138->m_b8->m_4->m_0->m_2c->m_8 + 1.0f) * d;
    S41FCC0_Vec c;
    c.Cross(&r, n);
    S41FCC0_Vec t;
    t.InvTransform(&c, GetInfo());
    S41FCC0_Vec s;
    s.x = t.x * m_4c0[0];
    s.y = t.y * m_4c0[5];
    s.z = t.z * m_4c0[10];
    S41FCC0_Vec u;
    u.Transform(&s, GetInfo());
    S41FCC0_Vec w;
    w.Cross(&u, &r);
    float den = Dot_41FCC0(&w, n) + 1.0f / m_138->m_b4->m_4->m_4;
    if (den == 0.0f) den = 0.1f;
    float j = num / den;
    S41FCC0_Vec imp;
    imp.x = j * n->x;
    imp.y = j * n->y;
    imp.z = j * n->z;
    GetVel()->x += imp.x / m_138->m_b4->m_4->m_4;
    GetVel()->y += imp.y / m_138->m_b4->m_4->m_4;
    GetVel()->z += imp.z / m_138->m_b4->m_4->m_4;
    t.Cross(&r, &imp);
    m_490.x += t.x;
    m_490.y += t.y;
    m_490.z += t.z;
    if (m_5b8 <= 1)
    {
        float lim = m_138->m_b8->m_4->m_24;
        t.InvTransform(&m_490, GetInfo());
        s.x = t.x * m_4c0[0];
        s.y = t.y * m_4c0[5];
        s.z = t.z * m_4c0[10];
        float len = s.LenSq();
        if (len > lim * lim)
        {
            float f = lim / sqrtf(len);
            s.x *= f;
            s.y *= f;
            s.z *= f;
            t.x = s.x / m_4c0[0];
            t.y = s.y / m_4c0[5];
            t.z = s.z / m_4c0[10];
            m_490.Transform(&t, GetInfo());
        }
    }
    RefreshAngularVelocity();
    m_137 |= 4;
}

class C41D7B0_Menu
{
public:
    PMR_V1(a0) PMR_VDTOR_2ND PMR_V1(a1) PMR_V1(a2) PMR_V1(a3) PMR_V4(b) PMR_V1(c0) PMR_V1(c1) PMR_V1(c2) PMR_GS_SERIALIZER_SLOTS PMR_V1(c3) PMR_V1(d0) PMR_V1(d1)
    virtual int* GetList(int id);
    u8 pad4[(sizeof(void*) == 8 ? 0x2E38 : 0x2DF0) - sizeof(void*)];
    int* m_2df0;
    int m_2df4;
    int m_2df8;
    u8 m_2dfc;
    u8 pad2dfd[3];
    int m_2e00;
    int m_2e04;
    u8 m_2e08;
    u8 pad2e09[3];
    int m_2e0c;
    u8 pad2e10[sizeof(void*) == 8 ? 0xC : 8];
    int m_2e18;
    u8 m_2e1c;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C41D7B0_Menu, m_2df0) == 0x2E38 && __builtin_offsetof(C41D7B0_Menu, m_2e0c) == 0x2E58 && __builtin_offsetof(C41D7B0_Menu, m_2e18) == 0x2E68 && __builtin_offsetof(C41D7B0_Menu, m_2e1c) == 0x2E6C), "native C41D7B0_Menu");
#endif
class C41D7B0_Slots
{
public:
    bool StartSlot(void* p, int b);
    bool StartB2C(void* p, int b);
};
class Game_4
{
public:
    u8 pad0[sizeof(void*) == 8 ? 0x1E0 : 0x1BC];
    C41D7B0_Slots m_1bc;
    void* GetProcess(u32 hash);
};
class C41D7B0_Render { public: void Flush(); void SetMode(int m); };

// FUNCTION: PMR 0x0041D7B0 // PSP: State_ProgressionManager::Initialize(StateManager*, State_Base*)
bool State_ProgressionManager::Initialize(StateManager* sm, State_Base* prev)
{
    bool r = false;
    Game_4* w = (Game_4*)sm->m_10;
    if (w)
    {
        C41D7B0_Slots* s = &w->m_1bc;
        C41D7B0_Menu* m = (C41D7B0_Menu*)w->GetProcess(0x17E8EF0B);
        ((C41D7B0_Render*&)Singleton<Gfx::GFX_Base>::pSingleton)->Flush();
        ((C41D7B0_Render*&)Singleton<Gfx::GFX_Base>::pSingleton)->SetMode(1);
        if (s->StartSlot(w->GetProcess(0x17E8C612), 1) && s->StartB2C(w->GetProcess(0x128AB965), 1))
        {
            if (!prev)
            {
                m->m_2e0c = 0;
                m->m_2df4 = 1;
                return true;
            }
            u32 h = prev->m_id;
            if (h == 0x1882BFAC || h == 0x1299AD18)
            {
                m->m_2df0 = m->GetList(m->m_2df8);
                m->m_2df4 = 0;
                m->m_2e04 = 0;
                m->m_2e08 = 0;
                m->m_2e0c = 0;
                if (!m->m_2df0 || m->m_2e00 >= *m->m_2df0)
                    m->m_2e00 = 0;
                m->m_2e1c = 1;
                m->m_2e18 = 0;
            }
            else if (h == 0x1299AD16 || h == 0x1882BF45)
            {
                m->m_2e0c = 0;
                if (m->m_2df0)
                {
                    m->m_2e04 = 0;
                    if (m->m_2dfc)
                    {
                        m->m_2df4 = 0;
                        return true;
                    }
                    m->m_2df4 = 2;
                }
            }
            else
            {
                if (h != 0x1DFD7B9F || !m->m_2df0)
                    return false;
                switch (m->m_2df4)
                {
                case 0:
                case 2:
                    m->m_2e04++;
                    break;
                }
            }
            r = true;
        }
    }
    return r;
}

class C415080_Input { public: int GetState(u32 pad, u32 i); u16 GetAxis(u32 pad, u32 i); };
// FUNCTION: PMR 0x00415080 // PSP: Player_Human::InputHeartbeat_Internal()
void Player_Human::InputHeartbeat_Internal()
{
    ControlGame* d = GetControl();
    d->Clear();
    if (TestFlag(1))
        return;
    for (u32 i = 0; i < 0x26; i++)
    {
        d->SetValue(i, (float)((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), i) * (1.0f / 65535.0f));
        if (((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetState(GetInputSet(), i) == 3)
            d->SetDown(i);
    }
    ProcessComboSystem();
    int lxi = ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 6) * 127 / 0xFFFF;
    lxi += ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 7) * -128 / 0xFFFF;
    int lyi = ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 3) * 127 / 0xFFFF;
    lyi += ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 4) * -128 / 0xFFFF;
    int rxi = ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 0x1F) * 127 / 0xFFFF;
    rxi += ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 0x1E) * -128 / 0xFFFF;
    int ryi = ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 0x1C) * 127 / 0xFFFF;
    ryi += ((C415080_Input*&)Singleton<IO::InputManager>::pSingleton)->GetAxis(GetInputSet(), 0x1D) * -128 / 0xFFFF;
    d->m_2a0 = (char)lxi;
    d->m_2a8 = (char)lyi;
    d->m_2a4 = (char)rxi;
    d->m_2ac = (char)ryi;
}

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C4156A0, m_34) == 0x68 && __builtin_offsetof(C4156A0, m_3c) == 0x74
              && __builtin_offsetof(C4158B0, m_34) == 0x68 && __builtin_offsetof(Player_Manager, m_count) == 0x70 && __builtin_offsetof(Player_Manager, m_signal) == 0x78),
              "native Player_Manager views");
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Player_AI, m_brain) == PMR_PLAYERAI_BRAIN, "Player_AI (pmr/ViewSize.h)");
static_assert(__builtin_offsetof(Player_Base, m_name) == PMR_PLAYER_NAME && __builtin_offsetof(Player_Base, m_playerNum) == PMR_PLAYER_NUM
              && __builtin_offsetof(Player_Base, m_group) == PMR_PLAYER_GROUP && __builtin_offsetof(Player_Base, m_tile) == PMR_PLAYER_TILE && __builtin_offsetof(Player_Base, m_processes) == PMR_PLAYER_PROCESSES
              && __builtin_offsetof(Player_Base, m_14) == PMR_PLAYER_OWNER && __builtin_offsetof(Player_Base, m_next) == PMR_PLAYER_NEXT
              && __builtin_offsetof(Player_Base, m_thing) == PMR_PLAYER_THING && __builtin_offsetof(Player_Base, m_engine) == PMR_PLAYER_ENGINE
              && __builtin_offsetof(Player_Base, m_50) == PMR_PLAYER_CAMMODE && __builtin_offsetof(Player_Base, m_68) == PMR_PLAYER_68
              && __builtin_offsetof(Player_PMR_TrackLogic, m_navPoint) == PMR_TRACK_NAVPOINT && __builtin_offsetof(Player_PMR_TrackLogic, m_raceRank) == PMR_TRACK(0xAE)
              && __builtin_offsetof(Player_PMR_TrackLogic, m_b3) == PMR_TRACK(0xB3)
              && __builtin_offsetof(Player_Base, m_remote) == PMR_PLAYER_REMOTE && __builtin_offsetof(C415990_Item, m_60) == PMR_PLAYER_REMOTE
              && __builtin_offsetof(Player_Manager_2, m_34) == PMR_PLAYERMGR_PROCESSES, "Player views (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif

PMR_KOFFSET(PlayerKart, m_flags, 0x30);
PMR_KOFFSET(Thing_PMR_Kart_5, m_flags, 0x134); PMR_KOFFSET(Thing_PMR_Kart_5, m_494, 0x494); PMR_KOFFSET(Thing_PMR_Kart_5, m_8fc, 0x8FC);
PMR_KOFFSET(Thing_PMR_Kart_3, m_490, 0x490); PMR_KOFFSET(Thing_PMR_Kart_3, m_4c0, 0x4C0); PMR_KOFFSET(Thing_PMR_Kart_3, m_500, 0x500);
PMR_KOFFSET(Thing_PMR_Kart_4, m_490, 0x490); PMR_KOFFSET(Thing_PMR_Kart_4, m_4c0, 0x4C0); PMR_KOFFSET(Thing_PMR_Kart_4, m_500, 0x500);
PMR_KOFFSET(Thing_PMR_Kart_6, m_flags, 0x134); PMR_KOFFSET(Thing_PMR_Kart_6, m_angVel, 0x4B0); PMR_KOFFSET(Thing_PMR_Kart_6, m_500, 0x500);
PMR_KOFFSET(Thing_PMR_Kart_2, m_138, 0x138); PMR_KOFFSET(Thing_PMR_Kart_2, m_140, 0x140); PMR_KOFFSET(Thing_PMR_Kart_2, m_invInertia, 0x4C0);
PMR_KOFFSET(Thing_PMR_Kart, m_flags, 0x134); PMR_KOFFSET(Thing_PMR_Kart, m_57c, 0x57C); PMR_KOFFSET(Thing_PMR_Kart, m_9d8, 0x9D8);
PMR_KOFFSET(Thing_PMR_Kart_8, m_134, 0x134); PMR_KOFFSET(Thing_PMR_Kart_8, m_4b0, 0x4B0); PMR_KOFFSET(Thing_PMR_Kart_8, m_a24, 0xA24);
PMR_KOFFSET(Thing_PMR_Kart_7, m_137, 0x137); PMR_KOFFSET(Thing_PMR_Kart_7, m_490, 0x490); PMR_KOFFSET(Thing_PMR_Kart_7, m_5b8, 0x5B8);

#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C414FD0, m_b4) == 0xF0 && __builtin_offsetof(C414FD0, m_keys) == 0x250
              && __builtin_offsetof(C414FD0, m_history) == 0x3B0 && __builtin_offsetof(C414FD0, m_historyPos) == 0x400
              && __builtin_offsetof(C414640, m_60) == 0x88 && __builtin_offsetof(C414640, m_500) == 0x620
              && __builtin_offsetof(C414640, m_65c) == 0x780 && __builtin_offsetof(C414640, m_history) == 0x8E2
              && __builtin_offsetof(C414640, m_historyPos) == 0x934), "C414FD0 / C414640 (pmr/Player.h)");
#endif

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(C414EC0, m_4c) == __builtin_offsetof(Player_Human, m_playerNum) && __builtin_offsetof(C414EC0, m_60) == __builtin_offsetof(Player_Human, m_remote)
              && __builtin_offsetof(C414EC0, m_history) == __builtin_offsetof(Player_Human, m_keyHistory) && __builtin_offsetof(C414EC0, m_historyPos) == __builtin_offsetof(Player_Human, m_keyHistoryPos)
              && __builtin_offsetof(C415C90_Owner, m_1ad0) == 0x23A8 && __builtin_offsetof(C415C90_Owner, m_1b04) == 0x23F8
              && __builtin_offsetof(C415C90_Table2, m_c) == 0x10 && __builtin_offsetof(C415C90_Table2, m_1c) == 0x28
              && __builtin_offsetof(C415C90_Table1, m_1c) == 0x28 && __builtin_offsetof(C415C90_Table1, m_2c) == 0x40
              && __builtin_offsetof(GameSettings_Process_Game_8, m_44) == 0x68 && __builtin_offsetof(S410830_Sub, m_10) == 0x18
              && __builtin_offsetof(S410830_Sub, m_de0) == 0xE98), "unit_00410000.cpp's player / network views (pmr/Player.h, pmr/NetworkProcessView.h)");
#pragma clang diagnostic pop
#endif
PMR_KOFFSET(C41FC10, m_flags, 0x30); PMR_KOFFSET(C41FC10, m_140, 0x140);
