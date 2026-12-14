#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Process_Base.h"

class ProcessManager { public: class Process_Base* GetProcess(u32 id); };

#if defined(_MSC_VER)
struct Matrix { Vector m_x, m_y, m_z, m_pos; };
#else
struct alignas(16) Matrix { Vector m_x, m_y, m_z, m_pos; };
#endif

class Thing_Base
{
public:
    virtual void V0();
    virtual void V1();
    virtual Matrix* GetMatrix();
};
class Player_Base
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x44, 0x68)];
    Thing_Base* m_thing;
    u8 pad48[4];
    u32 m_playerNum;
};
struct WGX_TileBase
{
    u8 pad0[8];
    Thing_Base* m_thing;
};
class World_Process
{
public:
    u32 GetTilesOfType(u32 type, void** tiles, u32 a, u32* size);
};

struct TACScript_Action { u8 pad0[PMR_VIEW_SIZE(0x10, 0x20)]; u32 m_count; u32 m_savedCount; };
struct TACScript_Action_ARRAY { u32 m_count; TACScript_Action* m_data; };
struct TACScript_T_LevelStatus { char m_status; };
struct TACScript_T_TileStatus;
struct TACScript_Trigger;

struct MissionTarget
{
    char m_valid;
    u8 pad1[3];
    Thing_Base* m_thing;
};

class Triggers_Process : public Process_Base, public Process_Serializer
{
public:
#if !defined(_MSC_VER)
    virtual ~Triggers_Process();
#endif
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual WGX_TileBase* TestTileStatus_Internal_GetTileSelection(TACScript_T_TileStatus* t, WGX_TileBase* tile);
    virtual char TestTileStatus_Internal_Comparison(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char TestTileStatus_Internal_TriggerType(TACScript_T_TileStatus* t, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);
    virtual char ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b);

    void Destroy();
    void MissionTarget_Init();
    char TestLevelStatus(TACScript_T_LevelStatus* t, WGX_TileBase* tile);
    float MissionTarget_CalculateNewTarget_TileSet(u32 type, Player_Base* player, float best);
    u32 MissionTarget_GetNumTargetsRemaining_CountTiles(u32 type);

    ProcessManager* m_mgr;
    Process_Base* m_thingManager;
    World_Process* m_world;
    Process_Base* m_actionManager;
    Process_Base* m_players;
    char m_paused;
    char m_frozen;
    char m_36;
    u8 pad37;
    void* m_missionObjectives;
    MissionTarget m_targets[5];
    u32 m_numTargets;
};

// FUNCTION: PMR 0x0044F7C0
float Triggers_Clamp(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0044F7F0 // PSP: Triggers_Process::Destroy()
void Triggers_Process::Destroy()
{
}

// FUNCTION: PMR 0x0044F800 // PSP: Triggers_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Triggers_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_world = 0;
        m_actionManager = 0;
        m_thingManager = 0;
    } else {
        switch (p->m_id) {
        case 0x17E9FFC2:
            m_actionManager = 0;
            break;
        case 0x128C8D77:
            m_world = 0;
            m_missionObjectives = 0;
            break;
        case 0x128ABB0F:
            m_thingManager = 0;
            break;
        }
    }
    if (m_active && (!m_world || !m_actionManager || !m_thingManager)) {
        m_paused = 0;
        m_frozen = 0;
        m_missionObjectives = 0;
        m_active = 0;
    }
}

// FUNCTION: PMR 0x004505F0 // PSP: ActionArray_SaveState(TACScript_Action_ARRAY*)
bool ActionArray_SaveState(TACScript_Action_ARRAY* actions)
{
    for (u32 i = 0; i < actions->m_count; i++)
        actions->m_data[i].m_savedCount = actions->m_data[i].m_count;
    return true;
}

// FUNCTION: PMR 0x00450620 // PSP: ActionArray_RestoreState(TACScript_Action_ARRAY*)
bool ActionArray_RestoreState(TACScript_Action_ARRAY* actions)
{
    for (u32 i = 0; i < actions->m_count; i++)
        actions->m_data[i].m_count = actions->m_data[i].m_savedCount;
    return true;
}

// FUNCTION: PMR 0x00450DA0 // PSP: Triggers_Process::TestLevelStatus(TACScript_T_LevelStatus*, WGX_TileBase*)
char Triggers_Process::TestLevelStatus(TACScript_T_LevelStatus* t, WGX_TileBase* tile)
{
    if (m_active && !t->m_status)
        return 1;
    return 0;
}

// FUNCTION: PMR 0x00451650 // PSP: Triggers_Process::Shutdown(ProcessManager*)
bool Triggers_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00451660 // PSP: Triggers_Process::Startup(ProcessManager*)
bool Triggers_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00451790 // PSP: Triggers_Process::MissionTarget_Init()
void Triggers_Process::MissionTarget_Init()
{
    for (u32 i = 0; i < 5; i++) {
        m_targets[i].m_valid = 0;
        m_targets[i].m_thing = 0;
    }
    m_numTargets = 0;
}

// FUNCTION: PMR 0x00451990 // PSP: Triggers_Process::MissionTarget_CalculateNewTarget_TileSet(unsigned int, Player_Base*, float)
float Triggers_Process::MissionTarget_CalculateNewTarget_TileSet(u32 type, Player_Base* player, float best)
{
    u8* tiles;
    u32 size;
    u32 n = m_world->GetTilesOfType(type, (void**)&tiles, 0, &size);
    if (n > 0 && player->m_thing) {
        for (u32 i = 0; i < n;) {
            WGX_TileBase* tile = (WGX_TileBase*)tiles;
            if (tile && tile->m_thing) {
                float d = player->m_thing->GetMatrix()->m_pos.DistanceSquared(tile->m_thing->GetMatrix()->m_pos);
                if (d < best) {
                    best = d;
                    m_targets[player->m_playerNum].m_thing = tile->m_thing;
                    m_targets[player->m_playerNum].m_valid = 1;
                }
            }
        }
    }
    return best;
}

// FUNCTION: PMR 0x00451BB0 // PSP: Triggers_Process::MissionTarget_GetNumTargetsRemaining_CountTiles(unsigned int)
u32 Triggers_Process::MissionTarget_GetNumTargetsRemaining_CountTiles(u32 type)
{
    u32 count = 0;
    u8* tiles;
    u32 size;
    u32 n = m_world->GetTilesOfType(type, (void**)&tiles, 0, &size);
    for (u32 i = 0; i < n; i++) {
        WGX_TileBase* tile = (WGX_TileBase*)tiles;
        tiles += size;
        if (tile && tile->m_thing)
            count++;
    }
    return count;
}

// FUNCTION: PMR 0x00451D30 // PSP: Triggers_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Triggers_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_paused = 0;
        m_frozen = 0;
        m_36 = 0;
        m_missionObjectives = 0;
        m_mgr = mgr;
        m_thingManager = mgr->GetProcess(0x128ABB0F);
        m_world = (World_Process*)mgr->GetProcess(0x128C8D77);
        m_actionManager = mgr->GetProcess(0x17E9FFC2);
        m_players = mgr->GetProcess(0x128ABB0E);
    } else {
        switch (p->m_id) {
        case 0x128C8D77:
            m_world = (World_Process*)p;
            break;
        case 0x128ABB0E:
            m_players = p;
            break;
        case 0x128ABB0F:
            m_thingManager = p;
            break;
        case 0x17E9FFC2:
            m_actionManager = p;
            break;
        }
    }
    MissionTarget_Init();
}

// FUNCTION: PMR 0x00453850 // PSP: Triggers_Process::ThingPickedUp_Internal(Thing_Base*, Thing_Base*, TACScript_Trigger*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process::ThingPickedUp_Internal(Thing_Base* thing, Thing_Base* by, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b)
{
    return 0;
}

// FUNCTION: PMR 0x00453860 // PSP: Triggers_Process::ThingDropped_Internal(Thing_Base*, Thing_Base*, unsigned int*, TACScript_Trigger*, WGX_TileBase*, WGX_TileBase*)
char Triggers_Process::ThingDropped_Internal(Thing_Base* thing, Thing_Base* by, u32* count, TACScript_Trigger* trigger, WGX_TileBase* a, WGX_TileBase* b)
{
    return 0;
}

#if !defined(_MSC_VER)
#include "pmr/ViewSize.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Triggers_Process, m_active) == PMR_TRIGGERS_ACTIVE && __builtin_offsetof(Triggers_Process, m_mgr) == PMR_TRIGGERS_MGR
              && __builtin_offsetof(Triggers_Process, m_thingManager) == PMR_TRIGGERS_THINGMGR && __builtin_offsetof(Triggers_Process, m_world) == PMR_TRIGGERS_WORLD
              && __builtin_offsetof(Triggers_Process, m_actionManager) == PMR_TRIGGERS_ACTMGR && __builtin_offsetof(Triggers_Process, m_players) == PMR_TRIGGERS_PLAYERS
              && __builtin_offsetof(Triggers_Process, m_paused) == PMR_TRIGGERS_PAUSED && __builtin_offsetof(Triggers_Process, m_missionObjectives) == PMR_TRIGGERS_OBJECTIVES
              && __builtin_offsetof(Triggers_Process, m_targets) == PMR_TRIGGERS_TARGETS && __builtin_offsetof(Triggers_Process, m_numTargets) == PMR_TRIGGERS_NUMTARGETS
              && sizeof(Triggers_Process) == PMR_SIZEOF_Triggers_Process, "Triggers_Process (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif
