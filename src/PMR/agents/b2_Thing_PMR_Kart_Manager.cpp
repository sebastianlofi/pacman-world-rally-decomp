#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Vector.h"
#include "pmr/NetSource.h"
#include "pmr/ThingSource_Base.h"
#include "pmr/ViewSize.h"

class Player_Base;
class Thing_Base;
class Thing_PMR_Kart;
class ThingList;
class Process_Base;
class WGX_Tile_BW_Car { public: u8 pad0[PMR_BWCAR(0x40)]; void* m_script; };
namespace sbi { namespace net { class Message; class MessageReader; class NetObject; } }

class NetInstance;
class NetInstantiable
{
public:
    virtual ~NetInstantiable();
    virtual void OnNetDataChange();
    virtual void OnNetEvent(int event, const void* data);
    virtual void OnNetInstanceDestroy(NetInstance* instance);
    NetInstance* m_instance;
    u8 m_8[PMR_KPAD(0x10, 0x18)];
};
class NetSourceBase;
class NetInstance
{
public:
    void SetLocal(NetInstantiable* object);
    u8 pad0[8];
    NetInstantiable* m_local;
    u8 padc[PMR_VIEW_SIZE(4, 0x8)];
    NetSourceBase* m_source;
};
struct CollisionActorVptr { virtual void V0(); };
struct ITypeVptr { virtual void V0(); };
class Thing_Base : public CollisionActorVptr, public ITypeVptr, public NetInstantiable {};

struct GP_Tag0 {}; struct GP_Tag1 {}; struct GP_Tag2 {}; struct GP_Tag3 {}; struct GP_Tag4 {}; struct GP_Tag5 {}; struct GP_Tag6 {};
#if !defined(_MSC_VER)
struct GP_Pad08 { void* pad[2]; };
#endif
template <class T, int OFFSET> struct ProcessSlot { T* m_process; };
struct WGX_TileBase;
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 layer, u32 id); };
class Network_Process { public: NetInstance* GetInstance(int key); NetInstance* CreateInstance(NetSourceBase* source, int key, int type); };
#define PMR_SLOT(off) public ProcessSlot<void, off>
struct EngineProcesses : PMR_SLOT(0x08), PMR_SLOT(0x0C), PMR_SLOT(0x10), PMR_SLOT(0x14), PMR_SLOT(0x18), PMR_SLOT(0x1C),
                         PMR_SLOT(0x20), PMR_SLOT(0x24), PMR_SLOT(0x28), PMR_SLOT(0x2C), PMR_SLOT(0x30), PMR_SLOT(0x34),
                         PMR_SLOT(0x38), PMR_SLOT(0x3C), PMR_SLOT(0x40), PMR_SLOT(0x44), PMR_SLOT(0x48), PMR_SLOT(0x4C),
                         PMR_SLOT(0x50), PMR_SLOT(0x54), PMR_SLOT(0x58), PMR_SLOT(0x5C), PMR_SLOT(0x60), PMR_SLOT(0x64),
                         PMR_SLOT(0x68), public ProcessSlot<Tiles_Process, 0x6C>, PMR_SLOT(0x70), PMR_SLOT(0x74),
                         PMR_SLOT(0x78), public ProcessSlot<Network_Process, 0x7C>, PMR_SLOT(0x80) {};
class GameProcesses : public GP_Tag0, public GP_Tag1, public GP_Tag2, public GP_Tag3, public GP_Tag4, public GP_Tag5, public GP_Tag6,
#if !defined(_MSC_VER)
                      public GP_Pad08,
#endif
                      public EngineProcesses
{
public:
    Tiles_Process* GetTiles() { return static_cast<ProcessSlot<Tiles_Process, 0x6C>*>(this)->m_process; }
    Network_Process* GetNetwork()
    {
        return static_cast<ProcessSlot<Network_Process, 0x7C>*>(static_cast<GameProcesses*>(static_cast<GP_Tag6*>(this)))->m_process;
    }
};

class KartWindow;
class ThingSource_PMR_Kart : public ThingSource_Base
{
public:
    ThingSource_PMR_Kart() { m_window = 0; }
    virtual void Destroy() {}
    void Init(GameProcesses* processes);
    u32 m_c;
    KartWindow* m_window;
};

// FUNCTION: PMR 0x0042D200
void ThingSource_PMR_Kart::Init(GameProcesses* processes)
{
    m_c = 0;
    m_window = 0;
    ThingSource_Base::Init(processes, 0x18721B16);
}

struct NetKartData;

class Thing_PMR_Kart : public Thing_Base {};

namespace NetKartEvent {
class Event
{
public:
    void Receive(sbi::net::MessageReader* reader);
    u8 m_type;
    u8 pad1[3];
    int m_instanceKey;
    int m_playerKey;
    u32 m_tileID;
    u32 m_script;
    u8 pad14[0x24 - 0x14];
};
}
void Dprintf(const char* format, ...);

class Thing_PMR_Kart_Manager : public ThingSource_PMR_Kart,
                               public NetSource_Game<NetMessageSource_Game<2>, NetObjectSource_Game<NetKartData, 1> >
{
public:
    Thing_PMR_Kart_Manager();
    virtual void Destroy();
    virtual Thing_Base* GetThing(NetInstance* instance);
    virtual void OnMessage(int message, int from, sbi::net::MessageReader* reader);
    void GameInit();
    Thing_PMR_Kart* CreateLocalKart(Player_Base* player, WGX_Tile_BW_Car* tile, u32 script);
    Thing_PMR_Kart* CreateLocalKart(Player_Base* player, WGX_Tile_BW_Car* tile);
    Thing_PMR_Kart* CreatePassiveKart(Player_Base* player, WGX_Tile_BW_Car* tile, u32 script);
    Thing_PMR_Kart* CreatePassiveKart(Player_Base* player, WGX_Tile_BW_Car* tile);
    void InitScript(WGX_Tile_BW_Car* tile, u32 script);
    GameProcesses* m_processes;
    void* m_4c;
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Thing_PMR_Kart_Manager, m_c) == PMR_KARTMGR_C
              && sizeof(ThingSource_PMR_Kart) == PMR_KARTMGR_NETSOURCE   , "Thing_PMR_Kart_Manager bases");
static_assert(__builtin_offsetof(Thing_PMR_Kart_Manager, m_processes) == PMR_KARTMGR_PROCESSES
              && __builtin_offsetof(Thing_PMR_Kart_Manager, m_4c) == PMR_KARTMGR_SCRIPT
              && __builtin_offsetof(Thing_PMR_Kart_Manager, m_class) == PMR_KARTMGR_NETCLASS, "Thing_PMR_Kart_Manager (pmr/ViewSize.h)");
static_assert(sizeof(GameProcesses) == PMR_GAMEPROC(0x84), "GameProcesses (pmr/ViewSize.h PMR_GAMEPROC)");
#pragma clang diagnostic pop
#endif

// FUNCTION: PMR 0x0042D8F0
Thing_PMR_Kart_Manager::Thing_PMR_Kart_Manager()
{
    m_4c = 0;
}

// FUNCTION: PMR 0x0042DA60 sym=??_GThing_PMR_Kart_Manager@@UAEPAXI@Z

// FUNCTION: PMR 0x0042DA30 sym=??_EThing_PMR_Kart_Manager@@WBE@AEPAXI@Z
// FUNCTION: PMR 0x0042DA40 sym=??_EThing_PMR_Kart_Manager@@WBI@AEPAXI@Z
// FUNCTION: PMR 0x0042DA50 sym=??_EThing_PMR_Kart_Manager@@WCM@AEPAXI@Z

// FUNCTION: PMR 0x0042D2B0
void Thing_PMR_Kart_Manager::GameInit()
{
}

// FUNCTION: PMR 0x0042D630
void Thing_PMR_Kart_Manager::Destroy()
{
    NetMessageSource_Game<2>::Detach();
    NetObjectSource_Game<NetKartData, 1>::Detach();
    ThingSource_PMR_Kart::Destroy();
    m_4c = 0;
}

// FUNCTION: PMR 0x0042D730
Thing_PMR_Kart* Thing_PMR_Kart_Manager::CreateLocalKart(Player_Base* player, WGX_Tile_BW_Car* tile, u32 script)
{
    InitScript(tile, script);
    return CreateLocalKart(player, tile);
}

// FUNCTION: PMR 0x0042D760
Thing_PMR_Kart* Thing_PMR_Kart_Manager::CreatePassiveKart(Player_Base* player, WGX_Tile_BW_Car* tile, u32 script)
{
    if (!tile->m_script)
        InitScript(tile, script);
    return CreatePassiveKart(player, tile);
}

// FUNCTION: PMR 0x0042DA10
Thing_Base* Thing_PMR_Kart_Manager::GetThing(NetInstance* instance)
{
    return static_cast<Thing_Base*>(instance->m_local);
}

// FUNCTION: PMR 0x0042D790
void Thing_PMR_Kart_Manager::OnMessage(int message, int from, sbi::net::MessageReader* reader)
{
    NetKartEvent::Event event;
    event.Receive(reader);
    NetInstance* instance = m_processes->GetNetwork()->GetInstance(event.m_instanceKey);
    if (event.m_type)
    {
        bool dispatched = false;
        if (instance)
        {
            NetInstantiable* object = instance->m_local;
            if (object)
            {
                object->OnNetEvent(from, &event);
                dispatched = true;
            }
        }
        if (!dispatched)
            Dprintf("Unable to dispatch kart event type %i to key %i\n", event.m_type, event.m_instanceKey);
        return;
    }
    if (!instance)
    {
        instance = m_processes->GetNetwork()->CreateInstance(this, event.m_instanceKey, from);
        if (!instance)
            return;
    }
    WGX_Tile_BW_Car* tile = (WGX_Tile_BW_Car*)m_processes->GetTiles()->GetTileByID(0, event.m_tileID);
    NetInstance* playerInstance = m_processes->GetNetwork()->GetInstance(event.m_playerKey);
    Player_Base* player = playerInstance ? playerInstance->m_source->GetPlayer(playerInstance) : 0;
    Thing_PMR_Kart* kart = CreatePassiveKart(player, tile, event.m_script);
    if (kart)
    {
        NetInstantiable* object = kart;
        object->m_instance = instance;
        instance->SetLocal(object);
    }
}

#if defined(_MSC_VER)
class Matrix { public: Vector m_x, m_y, m_z, m_pos; };
#else
class alignas(16) Matrix { public: Vector m_x, m_y, m_z, m_pos; };
#endif
class BoneController
{
public:
    virtual bool Apply(Matrix& m) = 0;
    virtual char EffectsBone(u32 bone);
    u32 m_4;
    u32 m_bone;
};
class SuspensionBoneController : public BoneController
{
public:
    virtual bool Apply(Matrix& m);
    const Vector* m_axis;
    float m_amount;
};

// FUNCTION: PMR 0x0042DBF0
bool SuspensionBoneController::Apply(Matrix& m)
{
    const Vector* axis = m_axis ? m_axis : &m.m_y;
    m.m_pos.ScaleAdd(*axis, m_amount);
    return true;
}
