#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/VSlots.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GameSettings_Process.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/NetworkProcessView.h"

struct ControllerSettings { s8 m_0; u8 m_1; u8 pad2[6]; };
struct Profile_Data
{
    u8 pad0[0x2C];
    u32 m_2c;
    union {
        struct {
            u32 m_30;
            u8 m_34;
            u8 m_35;
            u8 pad36;
            u8 m_37;
            u8 pad38[2];
            s8 m_3a;
            u8 pad3b;
            u32 m_3c;
        };
        ControllerSettings m_pads[5];
    };
    u8 pad58[0x78 - 0x58];
    float m_78[40];
};

class SessionLobby
{
public:
    u8 pad0[PMR_MATCHMAKER_ACTIVE];
    __w64 int m_active;
    u8 pad14[PMR_MATCHMAKER_COUNT - PMR_MATCHMAKER_ACTIVE - sizeof(__w64 int)];
    u32 m_de0;
    void Run();
};
class SessionPart
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~SessionPart();
#endif
    virtual void V1();
    virtual u32 Count();
    virtual u8 IsReady();
};
class Session
{
public:
    u8 pad0[PMR_NETPROC_CONNECTION];
    SessionPart* m_3c;
    SessionPart* m_40;
    SessionLobby m_44;
    u8 pad[PMR_NETPROC_SHUTDOWN - PMR_NETPROC_MATCHMAKER - sizeof(SessionLobby)];
    u32 m_e4c;
    SessionLobby* Lobby() { return m_44.m_active ? &m_44 : 0; }
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Session, m_3c) == PMR_NETPROC_CONNECTION && __builtin_offsetof(Session, m_40) == PMR_NETPROC_SESSION
              && __builtin_offsetof(Session, m_44) == PMR_NETPROC_MATCHMAKER && __builtin_offsetof(Session, m_e4c) == PMR_NETPROC_SHUTDOWN
              && __builtin_offsetof(SessionLobby, m_de0) == PMR_MATCHMAKER_COUNT && sizeof(SessionLobby) == PMR_SIZEOF_MatchMaker,
              "Settings.cpp: Network_Process view (pmr/NetworkProcessView.h)");
#endif

struct RosterSlot { u8 pad0[PMR_VIEW_SIZE(0x14, 0x20)]; int m_state; u8 pad18[PMR_VIEW_SIZE(0x98 - 0x18, 0x128 - 0x24)]; __w64 unsigned int m_joined; };
struct Roster
{
    u8 pad0[PMR_VIEW_SIZE(8, 0x10)];
    u32 m_count;
    RosterSlot** m_slots;
    u32 m_teamCount;
#if defined(_MSC_VER)
    RosterSlot** m_teams;
#else
    struct Items32 { u32 v; operator RosterSlot**() const { return (RosterSlot**)(unsigned long long)v; } } m_teams;
#endif
};
struct RosterOwner { u8 pad0[PMR_VIEW_SIZE(0x18, 0x30)]; Roster* m_roster; };
class World_Process { public: u8 pad0[sizeof(void*) == 8 ? 0x40 : 0x2C]; RosterOwner* m_owner; };

struct RaceSlot
{
    u8 pad0[5];
    u8 m_done;
    u8 m_6;
    u8 m_winner;
    u8 pad8[0x14 - 8];
    u32 m_14;
    int m_rank;
    u8 pad1c[0x44 - 0x1C];
    u32 m_44;
    u8 pad48[0x4C - 0x48];
    u32 m_4c;
    u32 m_50;
    u32 m_54;
    u8 pad58[0x7C - 0x58];
    u32 m_7c;
    u32 m_80;
    u8 pad84[0xA8 - 0x84];
};

class Player_PMR_TrackLogic
{
public:
#if defined(_MSC_VER)
    virtual void V0();
#else
    virtual ~Player_PMR_TrackLogic();
#endif
    virtual void V1(); virtual void V2(); virtual void V3();
    virtual __w64 int IsLocal();
    virtual u8 IsActive();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x30)];
    Player_PMR_TrackLogic* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    struct PlayerKart* m_kart;
    u8 pad48[0x4C - 0x48];
    u32 m_id;
    u8 pad50[0x5C - 0x50];
    u32 m_pad;
    u8 m_60;
    void SetRaceRank(u16 rank, Player_PMR_TrackLogic** others, int count);
};
struct PlayerKartInfo { u8 pad0[0xA8]; u32 m_a8; };
struct PlayerKart { u8 pad0[PMR_KPAD(0x0, 0x248)]; PlayerKartInfo* m_248; };

namespace Gfx { class GFX_Base
{
public:
    virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual void V2(); virtual void V3();
    virtual void V4(); virtual void V5(); virtual void V6(); virtual void V7();
    virtual void V8();
    virtual void SetView(int a, int b, int c, float aspect, int e);
    float GetDisplayRatio();
    void SetDisplayFormat(int level);
    u32 GetDisplayFormat();
    void EnableLOD(bool on);
}; }

namespace IO { class InputManager
{
public:
    u32 CountConnected();
    u8 IsConnected(u32 pad);
    void FFEnable(int pad, bool on);
}; }

extern bool gINI_Disable_LODs;
void Settings_ResetNet();

class GameSettings_Process_Game : public GameSettings_Process
{
public:
    u8 pad2e24[PMR_VIEW_SIZE(0x2E48 - 0x2E24, PMR_GS_STATE(0x2E48) - 0x2E74)];
    u32 m_2e48;
    u8 pad2e4c[0x2E69 - 0x2E4C];
    u8 m_rankMode;
    u8 pad2e6a[0x2E78 - 0x2E6A];
    u32 m_2e78;
    u8 pad2e7c[0x2E88 - 0x2E7C];
    u8 m_ranked;
    u8 pad2e89[0x2E90 - 0x2E89];
    u32 m_finishOrder[8];
    u8 pad2eb0[0x2F74 - 0x2EB0];
    RaceSlot m_slots[8];
    u8 pad34b4[PMR_VIEW_SIZE(0x3BC0 - 0x34B4, 0x3C38 - 0x3528)];
    u32 m_wins[8];

    u32 Score(u32 i) { return m_slots[i].m_4c + m_slots[i].m_50 + m_slots[i].m_54; }
    void ArenaComplete();
};
PMR_OFFSET(GameSettings_Process_Game, m_2e48, 0x2E48);
PMR_OFFSET(GameSettings_Process_Game, m_wins, 0x3BC0);
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (offsetof(GameSettings_Process_Game, m_2e48) == PMR_GS_STATE(0x2E48) && offsetof(GameSettings_Process_Game, m_rankMode) == 0x2EDD
              && offsetof(GameSettings_Process_Game, m_slots) == 0x2FE8 && offsetof(GameSettings_Process_Game, m_wins) == 0x3C38), "Settings.cpp's GameSettings_Process_Game natively");
#endif

// FUNCTION: PMR 0x00445AC0 // PSP: GameSettings_Process::SetCodeVariable(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
void GameSettings_Process::SetCodeVariable(u32 code, u32 index, u32 value, u32 c, u32 d, u32 e)
{
    if (!m_active)
        return;
    switch (code) {
    case 10:
        m_state.m_controllerState[0] = value;
        return;
    case 200:
        m_pProfileData->m_2c = value;
        return;
    case 0xC9:
        if (index >= 1 && index <= 8) {
            m_state.m_controllerState[index] = value;
            return;
        }
        break;
    case 0xCE:
        if (index <= 4) {
            m_pProfileData->m_pads[index].m_1 = (u8)value;
            ApplyDefaultGameData();
            return;
        }
        break;
    case 0xCD:
        m_state.m_total = (u16)value;
        return;
    case 0xDA:
        m_state.m_humans = (u16)value;
        return;
    case 0xD1:
        if (index <= 4) {
            m_pProfileData->m_pads[index].m_0 = (u8)value;
            ApplyDefaultGameData();
            Singleton<IO::InputManager>::pSingleton->FFEnable(index - 1, value > 0);
        }
        break;
    case 0x67:
        break;
    case 0xCF:
        if (value > 100)
            value = 100;
        m_pProfileData->m_35 = (u8)value;
        ApplyDefaultGameData();
        return;
    case 0xD0:
        if (value > 100)
            value = 100;
        m_pProfileData->m_34 = (u8)value;
        ApplyDefaultGameData();
        return;
    case 0xD6:
        if (value > 100)
            value = 100;
        m_pGlobalProfileData->m_c = value;
        ApplyDefaultGameData();
        return;
    case 0xD5:
        m_state.m_225c = value;
        return;
    case 0xCA:
        if (index < 40) {
            m_pProfileData->m_78[index] = (float)value;
            return;
        }
        break;
    case 0xD8:
        m_pProfileData->m_3a = value > 0;
        return;
    case 0xD9:
        m_pProfileData->m_3c = value;
        if (m_pProfileData->m_3c > 200) {
            m_pProfileData->m_3c = 200;
            return;
        }
        if (m_pProfileData->m_3c == 0) {
            m_pProfileData->m_3c = 1;
            return;
        }
        break;
    case 0x68:
        if (!gINI_Disable_LODs)
            m_state.m_lods = value != 0;
        Singleton<Gfx::GFX_Base>::pSingleton->EnableLOD(m_state.m_lods == 1);
        return;
    case 0x6D:
        m_state.m_2261 = value != 0;
        return;
    case 0x6E:
        switch (value) {
        case 0: Singleton<Gfx::GFX_Base>::pSingleton->SetDisplayFormat(0); return;
        case 1: Singleton<Gfx::GFX_Base>::pSingleton->SetDisplayFormat(1); return;
        case 2: Singleton<Gfx::GFX_Base>::pSingleton->SetDisplayFormat(2); return;
        case 3: Singleton<Gfx::GFX_Base>::pSingleton->SetDisplayFormat(3); return;
        }
        break;
    case 0x6F:
        m_pProfileData->m_37 = (u8)value;
        if (m_pProfileData->m_37 == 1) {
            Singleton<Gfx::GFX_Base>::pSingleton->SetView(0, 0, 0, 0.5625f, 0);
            return;
        }
        Singleton<Gfx::GFX_Base>::pSingleton->SetView(0, 0, 0, 0.75f, 0);
        return;
    case 300:
        m_state.m_2662 = value > 0;
        return;
    case 0x1FF:
        m_pProfileData->m_30 = value;
        return;
    case 0x12D:
        m_state.m_2664 = value;
        return;
    case 0x198:
        if (index == 1) {
            m_state.m_2684 = value;
            return;
        }
        m_state.m_2681 = value != 0;
        return;
    case 0x1F7:
        m_state.m_memoryCardPort = value;
        return;
    case 0x1F8:
        m_state.m_currentSlot = value;
        return;
    case 0x1FE:
        m_state.m_269c = value > 0;
        m_2c61 = value > 0;
        return;
    case 0x19B:
        m_state.m_268c = value > 0;
        return;
    case 0x19C:
        if (index < 40) {
            m_state.m_21bc[index] = (float)value;
            return;
        }
        break;
    case 0x19D:
        if (index > 0 && index <= 8) {
            m_state.m_2194[index - 1] = value;
            return;
        }
        break;
    case 0x200:
        if (value != 0) {
            Settings_ResetNet();
            m_state.m_2258 = 0;
            return;
        }
        break;
    case 0x2BC:
        m_state.m_26a4 = value != 0;
        return;
    case 0x2C0:
        if (index == 0 && GetSession()) {
            GetSession()->m_e4c = value;
            return;
        }
        break;
    case 0x2BE:
        m_state.m_26a8 = value;
        return;
    case 0x2BF:
        if (GetSession() && value > 0) {
            GetSession()->Lobby()->Run();
            return;
        }
        break;
    case 0x2C5:
        m_state.m_26ac = value != 0;
        return;
    case 0x2C3:
        m_state.m_26b0 = (u16)value;
        return;
    case 0x2C6:
        m_state.m_26ad = value != 0;
        return;
    case 0x2C7:
        m_state.m_26ae = value != 0;
        return;
    default:
        SetCodeVariable_Internal(code, index, value, c, d, e);
        return;
    }
}

// FUNCTION: PMR 0x00446240 // PSP: GameSettings_Process::GetCodeVariable(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
u32 GameSettings_Process::GetCodeVariable(u32 code, u32 index, u32 c, u32 d, u32 e)
{
    if (m_active) {
    switch (code) {
    case 10:
        return m_state.m_controllerState[0];
    case 200:
        return m_pProfileData->m_2c;
    case 0x69:
    case 0xC9:
        return m_progressionScript;
    case 0x6A:
        return m_progressionScriptID;
    case 0xCD:
        return m_state.m_total;
    case 0xCF:
        return m_pProfileData->m_35;
    case 0xD0:
        return m_pProfileData->m_34;
    case 0xCA:
        if (index < 40)
            return (int)m_pProfileData->m_78[index];
        break;
    case 0x68:
        return m_state.m_lods != 0;
    case 0x6D:
        return m_state.m_2261;
    case 0x6E:
        return Singleton<Gfx::GFX_Base>::pSingleton->GetDisplayFormat();
    case 0x6F:
        return Singleton<Gfx::GFX_Base>::pSingleton->GetDisplayRatio() == 0.5625f;
    case 0x259:
        return 1;
    case 0x67:
        break;
    case 0xD1:
        if (index <= 8)
            return m_pProfileData->m_pads[index].m_0;
        break;
    case 0xD8:
        return m_pProfileData->m_3a;
    case 0xD9:
        return m_pProfileData->m_3c;
    case 0xDA:
        return m_state.m_humans;
    case 0xDB:
        if (m_pWorld && m_pWorld->m_owner && m_pWorld->m_owner->m_roster) {
            Roster* r = m_pWorld->m_owner->m_roster;
            u32 n = 0;
            for (u32 i = 0; i < r->m_count; i++) {
                if (r->m_slots[i]->m_joined)
                    n++;
            }
            return n;
        }
        break;
    case 0xDC:
        if (m_pWorld && m_pWorld->m_owner && m_pWorld->m_owner->m_roster)
            return m_pWorld->m_owner->m_roster->m_teamCount;
        break;
    case 0xDD: {
        if (!m_pWorld || !m_pWorld->m_owner || !m_pWorld->m_owner->m_roster)
            break;
        Roster* r = m_pWorld->m_owner->m_roster;
        u32 n = 0;
        for (u32 i = 0; i < r->m_teamCount; i++) {
            switch (r->m_teams[i]->m_state) {
            case 0:
                break;
            case 1:
                return n;
            default:
                n++;
                break;
            }
        }
    }
    case 0xCE:
        if (index <= 8)
            return m_pProfileData->m_pads[index].m_1;
        break;
    case 0xD6:
        return m_pGlobalProfileData->m_c;
    case 0xD3:
        return Singleton<IO::InputManager>::pSingleton->CountConnected();
    case 0xD4: {
        for (Player_PMR_TrackLogic* p = (Player_PMR_TrackLogic*)m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next) {
            if (!p->m_60 && p->IsActive()) {
                u32 pad = p->m_pad;
                if (!Singleton<IO::InputManager>::pSingleton->IsConnected(pad))
                    return p->m_pad + 1;
            }
        }
        break;
    }
    case 0xD2:
        break;
    case 0xD5:
        return m_state.m_225c;
    case 300:
        return m_state.m_2662;
    case 0x12D:
        return m_state.m_2664;
    case 0x196:
        if (m_pThingManager) {
            for (Player_PMR_TrackLogic* p = (Player_PMR_TrackLogic*)m_pThingManager->m_pPlayers->m_players.m_head; p; p = p->m_next) {
                if (p->m_id == index) {
                    if (p->IsLocal())
                        return p->m_id;
                    return 5;
                }
            }
        }
        break;
    case 0x198:
        if (index == 1)
            return m_state.m_2684;
        return m_state.m_2681;
    case 0x1F4:
        return m_2c6c;
    case 0x1F5:
        return m_2c70;
    case 0x1F6:
        return m_2c68;
    case 0x1F7:
        return m_state.m_memoryCardPort;
    case 0x1F8:
        return m_state.m_currentSlot;
    case 0x1F9:
        return m_state.m_saved;
    case 0x1FA:
        return m_state.m_loaded;
    case 0x1FB:
        return m_state.m_overwritingFile;
    case 0x1FC:
        return m_state.m_26a0;
    case 0x1FD:
        return m_state.m_269a;
    case 0x1FE:
        return m_state.m_269c;
    case 0x19B:
        return m_state.m_268c;
    case 0x19C:
        if (index < 40)
            return (int)m_state.m_21bc[index];
        break;
    case 0x19D:
        if (index <= 8)
            return m_state.m_2194[index - 1];
        break;
    case 0x1FF:
        return m_pProfileData->m_30;
    case 0x258:
        break;
    case 0x25A:
        return 2;
    case 0x25B:
        return g_iFPS;
    case 0x2BC:
        return m_state.m_26a4;
    case 0x2C5:
        return m_state.m_26ac;
    case 0x2C6:
        return m_state.m_26ad;
    case 0x2C7:
        return m_state.m_26ae;
    case 0x2C0:
        if (index == 0 && GetSession())
            return GetSession()->m_e4c;
        break;
    case 0x2C2:
        if (GetSession() && GetSession()->m_40)
            return GetSession()->m_40->IsReady() ? 1 : 0;
        break;
    case 0x2C4:
        if (GetSession() && GetSession()->m_3c)
            return GetSession()->m_3c->Count();
        break;
    case 0x2BD:
        if (GetSession())
            return GetSession()->Lobby()->m_de0;
        break;
    case 0x2BE:
        return m_state.m_26a8;
    case 0x2C3:
        return m_state.m_26b0;
    default:
        return GetCodeVariable_Internal(code, index, c, d, e);
    }
    }
    return 0;
}

#if !defined(_MSC_VER)
static u32 CodeVariableLowHalf(void* p)
{
    u32 low = (u32)(uptr)p;
    return (!low && p) ? 1 : low;
}

void GameSettings_Process::SetCodeVariablePtr(u32 id, void* value)
{
    SetCodeVariable(id, 0, CodeVariableLowHalf(value), 0, 0, 0);
#if PMR_PTR64
    if (m_active && id == 10)
        m_state.m_codeVariable10 = value;
#endif
}

void* GameSettings_Process::GetCodeVariablePtr(u32 id)
{
    u32 low = GetCodeVariable(id, 0, 0, 0, 0);
#if PMR_PTR64
    if (m_active && id == 10 && low && low == CodeVariableLowHalf(m_state.m_codeVariable10))
        return m_state.m_codeVariable10;
#endif
    return (void*)(uptr)low;
}
#endif

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Course.h"
static_assert(sizeof(void*) != 8 || (offsetof(RosterOwner, m_roster) == offsetof(WorldData, m_tac) && offsetof(Roster, m_count) == offsetof(TACScript_Root, m_objectiveCount)
              && offsetof(Roster, m_slots) == offsetof(TACScript_Root, m_objectives) && offsetof(Roster, m_teamCount) == offsetof(TACScript_Root, m_10) && offsetof(Roster, m_teams) == offsetof(TACScript_Root, m_10) + 4
              && offsetof(RosterSlot, m_state) == offsetof(TACScript_MissionObjective, m_dependents) + 2 * sizeof(void*)
              && offsetof(RosterSlot, m_joined) == offsetof(TACScript_MissionObjective, m_98)), "Settings.cpp's roster views (pmr/PackRecords_Course.h)");
#endif
