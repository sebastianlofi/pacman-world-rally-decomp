#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#line 9 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Players_Process.cpp"

class ProcessManager { public: class Process_Base* GetProcess(u32 id); };

class Player_Human;
class Player_Base
{
public:
    virtual ~Player_Base();
    virtual void OnNetDataChange();
    virtual void OnNetEvent(int e, const void* data);
    virtual void OnNetInstanceDestroy(void* inst);
    virtual Player_Human* GetPlayerHuman();
    bool Create(__w64 unsigned int engine, PlayerTypeData* type);
    bool Init(ProcessManager* mgr, __w64 unsigned int data);
    void Release();
    void InputHeartbeat();
    void Heartbeat();
    void ReleaseInterface();
    void DetachThingDeath();
    void* pad4;             // (NetInstantiable::m_netInstance)
    PlayerList* m_group;
    void* padc;             // (the kart's tile)
    __w64 unsigned int m_10;
    void* pad14[2];
    Player_Base* m_next;
    Player_Base* m_prev;
    u8 pad24[PMR_VIEW_SIZE(0x4C - 0x24, 0x2C)];
    u32 m_playerNum;
};

// FUNCTION: PMR 0x0044EE00 // PSP: PlayerList::Init()
void PlayerList::Init()
{
    m_head = 0;
    m_valid = 0;
}

// FUNCTION: PMR 0x0044EE10 // PSP: PlayerList::Append(Player_Base*)
void PlayerList::Append(Player_Base* node)
{
    if (m_head) {
        m_head->m_prev = node;
        node->m_next = m_head;
    } else {
        m_valid = node->m_10;
    }
    m_head = node;
}

// FUNCTION: PMR 0x0044EE40 // PSP: PlayerList::Remove(Player_Base*)
void PlayerList::Remove(Player_Base* node)
{
    if (m_valid && node) {
        if (node->m_prev == 0)
            m_head = node->m_next;
        else
            node->m_prev->m_next = node->m_next;
        if (node->m_next)
            node->m_next->m_prev = node->m_prev;
        node->m_next = 0;
        node->m_prev = 0;
    }
}

// FUNCTION: PMR 0x0044EE80 // PSP: PlayerList::Pop()
Player_Base* PlayerList::Pop()
{
    Player_Base* r = 0;
    if (m_valid) {
        Player_Base* n = m_head;
        if (n) {
            Player_Base* next = n->m_next;
            r = n;
            if (next) {
                m_head = next;
                next->m_prev = 0;
            } else {
                m_head = 0;
            }
            n->m_next = 0;
            n->m_prev = 0;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0044EEC0 // PSP: PlayerList::GetTotal()
int PlayerList::GetTotal()
{
    int n = 0;
    if (m_valid) {
        for (Player_Base* p = m_head; p; p = p->m_next)
            n++;
    }
    return n;
}

// FUNCTION: PMR 0x0044EEE0 // PSP: Players_Process::Destroy()
void Players_Process::Destroy()
{
    if (m_types) {
        sbi::Memory::Deallocate(m_types);
        m_types = 0;
    }
}

// FUNCTION: PMR 0x0044EF00 // PSP: Players_Process::Heartbeat(ProcessManager*)
void Players_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active == 1) {
        Player_Base* p;
        Player_Base* next;
        for (p = m_players.m_head; p; p = next) {
            next = p->m_next;
            p->InputHeartbeat();
        }
        for (p = m_players.m_head; p; p = next) {
            next = p->m_next;
            p->Heartbeat();
        }
    }
}

// FUNCTION: PMR 0x0044EF40 // PSP: Players_Process::Render(ProcessManager*)
void Players_Process::Render(ProcessManager* mgr)
{
}

// FUNCTION: PMR 0x0044EF50 // PSP: Players_Process::GetPlayerByIndex(unsigned int, unsigned int)
Player_Base* Players_Process::GetPlayerByIndex(u32 type, u32 index)
{
    Player_Base* r = 0;
    if (type < m_numTypes && index < m_types[type].m_numPlayers)
        r = (Player_Base*)(m_types[type].m_players + m_types[type].m_playerSize * index);
    return r;
}

// FUNCTION: PMR 0x0044EF90 // PSP: Players_Process::GetPlayerByNum(unsigned int)
Player_Base* Players_Process::GetPlayerByNum(u32 num)
{
    Player_Base* p;
    for (p = m_players.m_head; p && p->m_playerNum != num; p = p->m_next)
        ;
    return p;
}

// FUNCTION: PMR 0x0044EFB0 // PSP: Players_Process::GetPlayerCount()
int Players_Process::GetPlayerCount()
{
    return m_players.GetTotal();
}

// FUNCTION: PMR 0x0044EFD0 // PSP: Players_Process::RemovePlayer(Player_Base*)
bool Players_Process::RemovePlayer(Player_Base* player)
{
    bool r = false;
    if (player) {
        player->DetachThingDeath();
        PlayerList* group = player->m_group;
        m_players.Remove(player);
        player->Release();
        group->Append(player);
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0044F060 // PSP: Players_Process::GetPlayerTypeData(unsigned int)
PlayerTypeData* Players_Process::GetPlayerTypeData(u32 typeID)
{
    PlayerTypeData* r = 0;
    for (u32 i = 0; i < m_numTypes && !r; i++)
        if (m_types[i].m_typeID == typeID)
            r = &m_types[i];
    return r;
}

// FUNCTION: PMR 0x0044F0A0 // PSP: Players_Process::GetHumanCount()
int Players_Process::GetHumanCount()
{
    int n = 0;
    for (Player_Base* p = m_players.m_head; p; p = p->m_next)
        if (p->GetPlayerHuman())
            n++;
    return n;
}

// FUNCTION: PMR 0x0044F0D0 // PSP: Players_Process::SaveProcess()
bool Players_Process::SaveProcess()
{
    return true;
}

// FUNCTION: PMR 0x0044F0E0 // PSP: Players_Process::RestoreProcess()
bool Players_Process::RestoreProcess()
{
    return true;
}

// FUNCTION: PMR 0x0044F0F0 // PSP: Players_Process::Shutdown(ProcessManager*)
bool Players_Process::Shutdown(ProcessManager* mgr)
{
    for (Player_Base* p = m_players.m_head; p; p = p->m_next)
        p->ReleaseInterface();
    return true;
}

// FUNCTION: PMR 0x0044F110 // PSP: Players_Process::Startup(ProcessManager*)
bool Players_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0044F120 // PSP: Players_Process::Players_Process()
Players_Process::Players_Process() : Process_Base(0x128ABB0E, "Players")
{
    m_types = 0;
}

// FUNCTION: PMR 0x0044F160 // PSP: Players_Process::~Players_Process() (Destroy inlined)
Players_Process::~Players_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0044F1D0 // PSP: Players_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Players_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (Player_Base* player = m_players.m_head; player; player = m_players.m_head) {
            player->ReleaseInterface();
            RemovePlayer(player);
        }
        m_thingManager = 0;
        m_active = 0;
    } else {
        switch (p->m_id) {
        case 0x128ABB0F:
            m_thingManager = 0;
            m_active = 0;
            break;
        case 0x17E8C612:
            m_interface = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x0044F230 // PSP: Players_Process::InitPlayerType(unsigned int)
void Players_Process::InitPlayerType(u32 typeID)
{
    u16 i = FindType(typeID);
    if (i < m_numTypes) {
        m_types[i].m_list.Init();
        for (u16 k = 0; k < m_types[i].m_numPlayers; k++) {
            Player_Base* t = GetPlayerByIndex(i, k);
            t->Create(m_engine, &m_types[i]);
            m_types[i].m_list.Append(t);
        }
    }
}

// FUNCTION: PMR 0x0044F320 // PSP: Players_Process::RegisterPlayerType(PlayerTypeData*)
bool Players_Process::RegisterPlayerType(const PlayerTypeData* type)
{
    bool ok = false;
    if (m_types && m_numTypes < m_maxTypes) {
        m_types[m_numTypes] = *type;
        m_numTypes++;
        if (m_active)
            InitPlayerType(m_types[m_numTypes - 1].m_typeID);
        ok = true;
    }
    return ok;
}

// FUNCTION: PMR 0x0044F390 // PSP: Players_Process::CreatePlayer(unsigned int, NewPlayerData*)
Player_Base* Players_Process::CreatePlayer(u32 typeID, __w64 unsigned int data)
{
    ProcessManager* ctx = ((ThingManager_Process*)m_thingManager)->m_pProcessManager;
    Player_Base* o = 0;
    if (m_active) {
        PlayerList* pool = (PlayerList*)GetPlayerTypeData(typeID);
        if (pool) {
            o = pool->Pop();
            if (o) {
                m_players.Append(o);
                if (!o->Init(ctx, data)) {
                    o->Release();
                    m_players.Remove(o);
                    pool->Append(o);
                    o = 0;
                }
            }
        }
    }
    return o;
}

// FUNCTION: PMR 0x0044F460 // PSP: Players_Process::Create(EngineProcesses*, unsigned short)
bool Players_Process::Create(__w64 unsigned int engine, u32 count)
{
    bool r = false;
    if (m_types) {
        sbi::Memory::Deallocate(m_types);
        m_types = 0;
    }
    m_engine = engine;
    u16 capacity = count + 1;
    m_types = (PlayerTypeData*)sbi::Memory::Allocate(capacity * sizeof(PlayerTypeData), __FILE__, 249, 0x20);
    if (m_types) {
        m_thingManager = 0;
        m_interface = 0;
        m_maxTypes = capacity;
        m_numTypes = 0;
        PlayerTypeData rec;
        RegisterPlayerType(&rec);
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0044F500 // PSP: Players_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Players_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_thingManager = mgr->GetProcess(0x128ABB0F);
        m_interface = mgr->GetProcess(0x17E8C612);
        for (u32 i = 0; i < m_numTypes; i++)
            InitPlayerType(m_types[i].m_typeID);
    } else {
        switch (p->m_id) {
        case 0x128ABB0F:
            m_thingManager = p;
            break;
        case 0x17E8C612:
            m_interface = p;
            break;
        }
    }
    if (m_thingManager)
        m_active = 1;
}

// FUNCTION: PMR 0x0044F590 sym=??1?$Singleton@VPlayers_Process@@@@QAE@XZ
// FUNCTION: PMR 0x0044F5A0 sym=??_GPlayers_Process@@UAEPAXI@Z

#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Players_Process, m_thingManager) == PMR_PLAYERS_THINGMANAGER && __builtin_offsetof(Players_Process, m_players) == PMR_PLAYERS_LIST
              && __builtin_offsetof(ThingManager_Process, m_pGameSettings) == PMR_THINGMANAGER_GAMESETTINGS
              && __builtin_offsetof(ThingManager_Process, m_pDrawThing) == PMR_THINGMANAGER_DRAWTHING, "Players_Process (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
