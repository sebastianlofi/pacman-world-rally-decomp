#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/NetInstance.h"
#include "pmr/Thing_Base.h"
#include "pmr/Thing_Destructible.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include "pmr/GFX_Base.h"
#include "pmr/Set.h"
#include "pmr/ViewSize.h"
#if defined(__LP64__) || defined(_WIN64)
#define TILE_HDR_PAD8(T, n)
#else
#define TILE_HDR_PAD8(T, n) T pad8[n];
#endif
#line 19 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Tiles_Process.cpp"

#define VSLOTS4(a) virtual void a##0(); virtual void a##1(); virtual void a##2(); virtual void a##3();

struct EngineProcesses;
struct ThingTypeData;
class Script_Radar_Blip;
struct Script_Sound_Sequence;
class Vector;
class Player_Base;
class ProcessManager;

struct Thing_Movable_View { u8 pad[PMR_VIEW_SIZE(0x2C0, 0x330)]; u8 m_2c0; };

// Definitions of the destructible / movable / item tiles.
struct SpSub { u8 m_0; u8 m_1; u8 pad2[0xA]; u8 m_c; };
struct SpPart { u32 m_0; SpSub* m_4; u32 m_8; };
struct SpGroupItem { u32 m_0; SpPart* m_part; u8 pad8[PMR_VIEW_SIZE(0x38, 0x40)]; };
struct SpLinks { u32 m_count; SpGroupItem* m_items; };
struct SpDef { u8 m_0, m_1, m_group; u8 pad3; sbi::Shape::Header* m_model; __w64 unsigned int m_8; SpSub* m_c; u32 m_10; __w64 unsigned int m_14; float m_radius; SpLinks m_links; };
struct TileItemDef { u8 pad[PMR_VIEW_SIZE(0x24, 0x38)]; float m_24; u8 pad28[PMR_VIEW_SIZE(0x44 - 0x28, 0x68 - 0x3C)]; __w64 unsigned int m_44; };   // Script_Item: m_height, m_spawn

struct WGX_TileBase
{
    u32 m_id;
    u16 m_type;
    u8 pad6[2];
    Thing_Base* m_thing;
    u16 m_state;
    u8 m_flags;
    u8 padf[5];
    u32 m_14;
    u32 m_18;
    Script_Radar_Blip* m_1c;
    float m_pos[4];
    union {
        struct { float m_rot[4]; __w64 unsigned int m_40; u32 m_44; SpDef* m_def; u8 m_4c, m_4d, m_4e; u8 pad4f; float m_50; } t1;   // movable
        struct { Script_Sound_Sequence* m_script; } t3;                                                              // speaker
        struct { float m_30, m_34, m_38; u8 pad3c[4]; __w64 unsigned int m_40; u8 pad44[0x5C - 0x44]; u8 m_5c; } t10;               // critter
        struct { float m_rot[4]; SpDef* m_def; float m_44; u8 m_48; u8 pad49; u8 m_4a; u8 pad4b; u8 m_4c; u8 pad4d[3]; float m_50; } t13;   // destructible
        struct { float m_30[4]; __w64 unsigned int m_40; __w64 unsigned int m_44; float m_48; u8 m_4c, m_4d; u16 m_4e; } t14;
        struct { u32 m_30; int m_timer; TileItemDef* m_def; float m_3c; u8 pad40[8]; u8 m_48, m_49; u8 pad4a[2]; u8 m_4c; } t15;   // item
    };
};

struct TileCritterParams
{
    u32 m_0;
    __w64 unsigned int m_4;
    u32 pad8[PMR_VIEW_SIZE(2, 4)];
    Vector_Base m_pos;
    Quaternion_Base m_rot;
    Quaternion_Base m_30;
    __w64 unsigned int m_40;
    __w64 unsigned int m_44;
    u8 m_48;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(SpDef, m_c) == 0x18 && __builtin_offsetof(SpDef, m_radius) == 0x30 && sizeof(SpGroupItem) == 0x50), "SpDef: Script_Destructible's native layout");
#endif
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(TileCritterParams, m_pos) == 0x20 && __builtin_offsetof(TileCritterParams, m_40) == 0x50 && __builtin_offsetof(TileCritterParams, m_48) == 0x60), "TileCritterParams: NewCritterData's native layout");
#endif
struct TileEmitterParams
{
    u32 m_0; __w64 unsigned int m_4;
    TILE_HDR_PAD8(u32, 2)
    Vector_Base m_pos;
    Vector_Base m_rot;
    u32 pad30[4];
    __w64 unsigned int m_40;
    __w64 unsigned int m_44;
    float m_48;
};
struct TileItemParams
{
    u32 m_0; __w64 unsigned int m_4;
    TILE_HDR_PAD8(u32, 2)
    u32 m_10[4];
    Vector_Base m_pos;
    u32 m_30[4];
    TileItemDef* m_def;
    float m_44;
    u8 m_48;
    u8 pad49, pad4a, pad4b;
    u32 m_4c;
    u32 m_50;
};
struct TileItemChildParams
{
    u32 m_0; __w64 unsigned int m_4;
    TILE_HDR_PAD8(u32, 2)
    Vector_Base m_pos;
    Vector_Base m_rot;
    float m_30[4];
    Quaternion_Base m_40;
    __w64 unsigned int m_50;
    __w64 unsigned int m_54;
    float m_58, m_5c;
    u32 pad60;
    u8 m_64;
};
struct TileSpawnParams
{
    u32 m_0;
    __w64 unsigned int m_4;
    TILE_HDR_PAD8(u8, 8)
    Vector_Base m_pos;
    Vector_Base m_rot;
    Quaternion_Base m_30;
    Vector_Base m_40;
    SpDef* m_def;
    u32 m_54;
    float m_58;
    u32 m_5c;
    u32 m_60;
    u32 m_64;
    __w64 unsigned int m_68;
    u32 m_6c;
    u8 m_70[0x10];
    TileSpawnParams() { m_6c = 0; }
};

class Coronas_Process { public: u16 AddCorona(__w64 unsigned int def, const float* pos, bool solo); };
class ProcessManager { public: Process_Base* GetProcess(u32 id); };
class ViewManager_Process { public: u8 pad0[PMR_VIEWMANAGER_PLAYERMODE]; int m_cameraMode; };
class ThingLights_Process { public: bool AddThing(void* t, u32 period); void LightThing(void* t); bool RemoveThing(void* t); };
class World_Process { public: u32 GetTilesOfType(u32 key, void* first, u32 flags, u32* stride); };
class ActionManager_Process
{
public:
    void SetTargetThing(Thing_Base* t, __w64 unsigned int a, __w64 unsigned int b, u32 c);
    void ChangeHitPointsThing(Thing_Base* t, __w64 unsigned int a);
};
Thing_Base* Thing_SoundSequence_Play(ThingManager_Process* tm, Script_Sound_Sequence* script, Vector* pos, char flag,
                                     Player_Base* player);

class Tiles_Process : public Process_Base, public Process_Serializer
{
public:
    Tiles_Process();
    bool Create(EngineProcesses* processes);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 14; }
    virtual void UnloadTile_Internal(WGX_TileBase* tile) {}
    virtual void LoadTile_Internal(WGX_TileBase* tile) {}
    virtual void TileHeartbeat_Internal(WGX_TileBase* tile, u32 dt) {}
    virtual void RenderQuadrantManagedTile_Internal(WGX_TileBase* tile) {}
    virtual Thing_Base* CreateTile_Internal(WGX_TileBase* tile, bool force) { return 0; }
    virtual float* GetTilePosition_Internal(WGX_TileBase* tile) { return 0; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();

    WGX_TileBase* GetTileByID(u32 type, u32 id);
    float* GetTilePosition(WGX_TileBase* tile);
    void UnloadTile(WGX_TileBase* tile);
    Thing_Base* CreateSpeaker(WGX_TileBase* tile);
    Thing_Base* CreateEmitter(WGX_TileBase* tile);
    Thing_Base* CreateDestructible(WGX_TileBase* tile);
    Thing_Base* CreateItem(WGX_TileBase* tile);
    Thing_Base* CreateCritter(WGX_TileBase* tile);
    Thing_Base* CreateMovable(WGX_TileBase* tile);
    Thing_Base* CreateTile(WGX_TileBase* tile, bool force);
    void LoadTile(WGX_TileBase* tile);
    void TileHeartbeat(WGX_TileBase* tile, int dt);
    void RenderQuadrantManagedTile(WGX_TileBase* tile);

    ProcessManager* m_mgr;
    EngineProcesses* m_engineProcesses;
    ThingManager_Process* m_thingManager;
    World_Process* m_world;
    ActionManager_Process* m_actionManager;
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Tiles_Process, m_thingManager) == PMR_TILES_THINGMANAGER, "Tiles_Process (pmr/ViewSize.h)");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x0045B240 // PSP: Tiles_Process::Create(EngineProcesses*)
bool Tiles_Process::Create(EngineProcesses* processes)
{
    m_engineProcesses = processes;
    return true;
}

// FUNCTION: PMR 0x0045B250 // PSP: Tiles_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Tiles_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_mgr = mgr;
        m_thingManager = (ThingManager_Process*)mgr->GetProcess(0x128ABB0F);
        m_world = (World_Process*)mgr->GetProcess(0x128C8D77);
        m_actionManager = (ActionManager_Process*)mgr->GetProcess(0x17E9FFC2);
    } else {
        switch (p->m_id) {
        case 0x17E9FFC2:
            m_actionManager = (ActionManager_Process*)p;
            break;
        case 0x128C8D77:
            m_world = (World_Process*)p;
            break;
        case 0x128ABB0F:
            m_thingManager = (ThingManager_Process*)p;
            break;
        }
    }
    m_active = m_thingManager != 0;
}

// FUNCTION: PMR 0x0045B2F0 // PSP: Tiles_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Tiles_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_mgr = 0;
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
            break;
        case 0x128ABB0F:
            m_thingManager = 0;
            break;
        }
    }
    m_active = m_thingManager != 0;
}

// FUNCTION: PMR 0x0045B350 // PSP: Tiles_Process::GetTileByID(unsigned int, unsigned int)
WGX_TileBase* Tiles_Process::GetTileByID(u32 type, u32 id)
{
    WGX_TileBase* found = 0;
    if (m_world) {
        u8* p;
        u32 stride;
        u32 n = m_world->GetTilesOfType(type, &p, 0, &stride);
        for (; n > 0; n--) {
            if (found)
                break;
            if (((WGX_TileBase*)p)->m_id == id)
                found = (WGX_TileBase*)p;
            else
                p += stride;
        }
    }
    return found;
}

// FUNCTION: PMR 0x0045B3B0 // PSP: Tiles_Process::GetTilePosition(WGX_TileBase*)
float* Tiles_Process::GetTilePosition(WGX_TileBase* tile)
{
    float* r = 0;
    if (m_active) {
        switch (tile->m_type) {
        case 10: r = tile->m_pos; break;
        case 11: r = tile->m_pos; break;
        case 13: r = tile->m_pos; break;
        case 15: r = tile->m_pos; break;
        default:
            return GetTilePosition_Internal(tile);
        }
    }
    return r;
}

// FUNCTION: PMR 0x0045B400 // PSP: Tiles_Process::UnloadTile(WGX_TileBase*)
void Tiles_Process::UnloadTile(WGX_TileBase* tile)
{
    if (m_active) {
        switch (tile->m_type) {
        case 13:
            if (tile->m_thing && !tile->t13.m_def->m_group) {
                tile->m_thing->Release();
                tile->m_thing = 0;
            }
            break;
        case 14:
            if (tile->m_thing) {
                tile->m_thing->Release();
                tile->m_thing = 0;
            }
            break;
        case 15:
            if (tile->m_thing) {
                if (!tile->t15.m_timer)
                    tile->t15.m_4c = 0;
                tile->m_thing->Release();
                tile->m_thing = 0;
            }
            break;
        default:
            UnloadTile_Internal(tile);
            break;
        }
    }
}

// FUNCTION: PMR 0x0045B480 // PSP: Tiles_Process::CreateSpeaker(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateSpeaker(WGX_TileBase* tile)
{
    Thing_Base* t = tile->m_thing;
    if (!t && tile->t3.m_script)
        tile->m_thing = Thing_SoundSequence_Play(m_thingManager, tile->t3.m_script, (Vector*)tile->m_pos, 0, 0);
    return t;
}

// FUNCTION: PMR 0x0045B4C0 // PSP: Tiles_Process::SaveProcess()
bool Tiles_Process::SaveProcess()
{
    return true;
}

// FUNCTION: PMR 0x0045B4D0 // PSP: Tiles_Process::RestoreProcess()
bool Tiles_Process::RestoreProcess()
{
    return true;
}

// FUNCTION: PMR 0x0045B4E0 // PSP: Tiles_Process::Shutdown(ProcessManager*)
bool Tiles_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045B4F0 // PSP: Tiles_Process::Startup(ProcessManager*)
bool Tiles_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045B500 // PSP: Tiles_Process::Tiles_Process()
Tiles_Process::Tiles_Process() : Process_Base(0x128C19D9, "Tiles") {}

// FUNCTION: PMR 0x0045B530 // PSP: Tiles_Process::CreateEmitter(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateEmitter(WGX_TileBase* r)
{
    Thing_Base* t = r->m_thing;
    if (!t) {
        if (r->t14.m_40) {
            TileEmitterParams s;
            s.m_pos = PMR_LOAD_VEC(r->m_pos);
            s.m_40 = r->t14.m_40;
            s.m_rot = PMR_LOAD_VEC(r->t14.m_30);
            s.m_48 = r->t14.m_4c ? r->t14.m_48 : 0.0f;
            s.m_44 = 0;
            s.m_0 = 0;
            s.m_4 = 0;
            t = m_thingManager->CreateThing(0, 0x129A491C, &s);
            if (t) {
                r->m_thing = t;
                t->m_d0 = r->m_id;
            } else
                r->m_thing = 0;
        }
        if (r->t14.m_44 && !r->t14.m_4d) {
            ProcessManager* procs = m_thingManager->m_pProcessManager;
            Coronas_Process* coronas = (Coronas_Process*)procs->GetProcess(0x128AB8F2);
            if (coronas) {
                bool solo = true;
                Players_Process* p = m_thingManager->m_pPlayers;
                if (p && (u32)p->GetHumanCount() > 1)
                    solo = false;
                r->t14.m_4e = coronas->AddCorona(r->t14.m_44, r->m_pos, solo);
                r->t14.m_4d = 1;
            }
        }
    }
    return t;
}

// FUNCTION: PMR 0x0045B640 // PSP: Tiles_Process::CreateDestructible(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateDestructible(WGX_TileBase* r)
{
    Thing_Base* t = r->m_thing;
    if (!t) {
        TileSpawnParams s;
        if (r->t13.m_def->m_group) {
            for (u32 i = 0; i < r->t13.m_def->m_links.m_count; i++) {
                SpPart* p = r->t13.m_def->m_links.m_items[i].m_part;
                if (!p->m_8) {
                    p->m_8 = 1;
                    p->m_4->m_1 = m_thingManager->SharedSlaveHolder_Get((Script_SlaveTrack*)p);
                }
            }
            r->t13.m_50 = 1.0f;
        } else {
            s.m_5c = 0;
            s.m_60 = 0;
            s.m_58 = r->t13.m_48 ? r->t13.m_44 : 0.0f;
            s.m_pos = PMR_LOAD_VEC(r->m_pos);
            s.m_def = r->t13.m_def;
            s.m_40 = PMR_LOAD_VEC(r->t13.m_rot);
            s.m_rot = (const Vector&)s.m_30.Identity();
            s.m_6c = r->t13.m_4c;
            s.m_0 = r->t13.m_4a;
            s.m_4 = 0;
            t = m_thingManager->CreateThing(0, 0x129A4A7E, &s);
            if (t) {
                r->m_thing = t;
                t->m_d0 = r->m_id;
            }
        }
    }
    return t;
}

// FUNCTION: PMR 0x0045B7A0 // PSP: Tiles_Process::CreateItem(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateItem(WGX_TileBase* r)
{
    Thing_Base* t = r->m_thing;
    if (!t) {
        TileItemParams s;
        s.m_4c = 0;
        s.m_50 = 0;
        s.m_pos = PMR_LOAD_VEC(r->m_pos);
        s.m_pos.y += r->t15.m_def->m_24;
        s.m_30[0] = 0;
        s.m_30[1] = 0;
        s.m_30[2] = 0;
        s.m_def = r->t15.m_def;
        s.m_10[3] = 0x3F800000;
        s.m_10[0] = 0;
        s.m_10[1] = 0;
        s.m_10[2] = 0;
        s.m_44 = r->t15.m_48 ? r->t15.m_3c : 0.0f;
        s.m_48 = r->t15.m_49;
        r->t15.m_timer = 0;
        s.m_0 = 0;
        s.m_4 = 0;
        Thing_Base* n = m_thingManager->CreateThing(0, 0x129B0D7B, &s);
        if (n) {
            r->m_thing = n;
            n->m_d0 = r->m_id;
            r->t15.m_4c = 1;
            n->m_thingFlags |= 0x800;
            TileItemDef* d = r->t15.m_def;
            if (d->m_44 != 0) {
                TileItemChildParams c;
                c.m_50 = r->t15.m_def->m_44;     // reloaded, not d->m_44
                c.m_pos = PMR_LOAD_VEC(r->m_pos);
                c.m_rot = PMR_LOAD_VEC(s.m_10);
                c.m_30[2] = 0.0f;
                c.m_30[1] = 0.0f;
                c.m_30[0] = 0.0f;
                c.m_54 = 0;
                c.m_58 = 0.0f;
                c.m_5c = 0.0f;
                c.m_40.Identity();
                c.m_64 = 0;
                c.m_0 = 0;
                c.m_4 = 0;
                m_thingManager->CreateThing(n, 0x129960A0, &c);
            }
            return n;
        }
    }
    return t;
}

// FUNCTION: PMR 0x0045B940 // PSP: Tiles_Process::CreateCritter(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateCritter(WGX_TileBase* r)
{
    Thing_Base* t = r->m_thing;
    if (!t) {
        TileCritterParams s;
        Matrix m;
        s.m_pos = PMR_LOAD_VEC(r->m_pos);
        s.m_30.Identity();
        s.m_40 = r->t10.m_40;
        s.m_0 = r->t10.m_5c;
        s.m_44 = 0;
        s.m_4 = 0;
        s.m_48 = 0;
        m(r->t10.m_34, r->t10.m_30, r->t10.m_38);
        s.m_rot = m;
        t = m_thingManager->CreateThing(0, 0x129A71C4, &s);
        if (t) {
            r->m_thing = t;
            t->m_d0 = r->m_id;
        }
    }
    return t;
}

// FUNCTION: PMR 0x0045B9F0 // PSP: Tiles_Process::CreateMovable(WGX_TileBase*)
Thing_Base* Tiles_Process::CreateMovable(WGX_TileBase* r)
{
    Thing_Base* t = r->m_thing;
    if (!t) {
        TileSpawnParams s;
        s.m_5c = 0;
        s.m_60 = 1;
        s.m_pos = PMR_LOAD_VEC(r->m_pos);
        s.m_def = r->t1.m_def;
        s.m_58 = r->t1.m_4d ? r->t1.m_50 : 0.0f;
        s.m_40 = PMR_LOAD_VEC(r->t1.m_rot);
        s.m_rot = (const Vector&)s.m_30.Identity();
        s.m_68 = r->t1.m_40;
        s.m_64 = r->t1.m_44;
        s.m_70[0] = r->t1.m_4e;
        s.m_0 = 0;
        s.m_4 = 0;
        if (!r->t1.m_4c)
            s.m_def->m_c->m_c = 4;
        t = m_thingManager->CreateThing(0, 0x129B5A1C, &s);
        if (t) {
            r->m_thing = t;
            t->m_d0 = r->m_id;
            if (r->m_state == 2)
                ((Thing_Movable_View*)t)->m_2c0 = 1;
        }
    }
    return t;
}

// FUNCTION: PMR 0x0045BAF0 // PSP: Tiles_Process::CreateTile(WGX_TileBase*, char)
Thing_Base* Tiles_Process::CreateTile(WGX_TileBase* r, bool force)
{
    Thing_Base* thing = r->m_thing;
    if (m_active && !(r->m_flags & 1)) {
        Thing_Base* t = 0;
        switch (r->m_type) {
        case 14:
            if (!thing)
                t = CreateEmitter(r);
            break;
        case 13:
            if (!thing)
                t = CreateDestructible(r);
            break;
        case 15:
            if (!thing)
                t = CreateItem(r);
            break;
        case 1:
            if (!thing)
                t = CreateMovable(r);
            break;
        case 10:
            if (!thing && force)
                t = CreateCritter(r);
            break;
        case 3:
            if (!thing)
                t = CreateSpeaker(r);
            break;
        default:
            t = CreateTile_Internal(r, force);
            break;
        }
        if (t) {
            if (r->m_flags & 2)
                t->m_thingFlags |= 0x400000;
            if (r->m_flags & 4)
                t->m_thingFlags |= 0x10;
            if (!(r->m_flags & 8))
                t->SlaveChangeMode_RadarBlip(0, 0);
            if (r->m_1c)
                t->SlaveChangeMode_RadarBlip(2, r->m_1c);
            if (m_actionManager) {
                if (r->m_14)
                    m_actionManager->SetTargetThing(t, r->m_14, 0, 0);
                if (r->m_18)
                    m_actionManager->ChangeHitPointsThing(t, r->m_18);
            }
            thing = t;
        }
    }
    return thing;
}

// FUNCTION: PMR 0x0045BC50 // PSP: Tiles_Process::LoadTile(WGX_TileBase*)
void Tiles_Process::LoadTile(WGX_TileBase* e)
{
    if (m_active) {
        switch (e->m_type) {
        case 13:
            if (e->m_state == 3 && e->t15.m_49)
                e->m_state = 1;
            if (e->m_state == 1)
                CreateTile(e, 1);
            break;
        case 14:
            if (e->m_state != 0)
                CreateTile(e, 1);
            break;
        default:
            LoadTile_Internal(e);
            break;
        }
    }
}

// FUNCTION: PMR 0x0045BCB0 // PSP: Tiles_Process::TileHeartbeat(WGX_TileBase*, unsigned int)
void Tiles_Process::TileHeartbeat(WGX_TileBase* e, int dt)
{
    if (m_active) {
        if (e->m_type != 15) {
            TileHeartbeat_Internal(e, dt);
        } else {
            Thing_Base* owner = e->m_thing;
            if ((e->t15.m_timer != 0 || e->t15.m_4c == 0) && e->t15.m_def && owner == 0 && (e->m_state == 1 || e->m_state == 3)) {
                e->t15.m_timer -= dt;
                if (e->t15.m_timer <= 0)
                    CreateTile(e, 1);
            }
        }
    }
}

inline Gfx::GFX_Base* GFX() { return Singleton<Gfx::GFX_Base>::pSingleton; }
// FUNCTION: PMR 0x0045BD20 // PSP: Tiles_Process::RenderQuadrantManagedTile(WGX_TileBase*)
void Tiles_Process::RenderQuadrantManagedTile(WGX_TileBase* r)
{
    if (m_active) {
        if (r->m_type != 13) {
            RenderQuadrantManagedTile_Internal(r);
        } else {
            SpDef* d = r->t13.m_def;
            if (d->m_group) {
                Thing_Destructible o;
                Thing_Base* t = &o;
                t->Create(m_engineProcesses, m_thingManager->GetThingTypeData(0x129A4A7E));
                float dist = Singleton<Gfx::GFX_Base>::pSingleton->FindMinCameraDistSquared(PMR_LOAD_VEC(r->m_pos));
                ViewManager_Process* pl = m_thingManager->m_pViewManager;
                if (pl && pl->m_cameraMode > 1)
                    dist *= 4.0f;
                float rad = r->t13.m_48 ? r->t13.m_44 : r->t13.m_def->m_radius;
                if (!(dist > rad * rad) && Singleton<Gfx::GFX_Base>::pSingleton->FrustumSphereTestAny(PMR_LOAD_VEC(r->m_pos), r->t13.m_50) != -1) {
                    t->m_thingFlags = 0;
                    t->m_rotation = PMR_LOAD_AS(Quaternion, r->t13.m_rot);
                    Matrix* m = t->GetMatrix();
                    m->FromQuaternion_(t->m_rotation, 1.0f);
                    r->m_pos[3] = 1.0f;
                    Vector* p = (Vector*)t->GetMatrix()->m[3];
                    *p = PMR_LOAD_VEC(r->m_pos);
                    m_thingManager->SharedSlaveHolder_DrawSharedSlaves(t, (Script_Slave_ARRAY*)&d->m_links);
                    if (!r->t13.m_def->m_0) {
                        sbi::Shape::Header* model = d->m_model;
                        ThingLights_Process* lights = m_thingManager->m_pThingLights;
                        if (lights) {
                            lights->AddThing(t, t->GetThingLightRefreshRate());
                            m_thingManager->m_pThingLights->LightThing(t);
                            m_thingManager->m_pThingLights->RemoveThing(t);
                        }
                        GFX()->DrawShape(*model, *t->GetMatrix(), Set<Gfx::ViewIndex>(0xFFFFFFFF));
                    }
                }
            }
        }
    }
}

#include "pmr/ViewSize.h"
PMR_VIEW_SIZE_CHECK(Tiles_Process, PMR_SIZEOF_Tiles_Process)
