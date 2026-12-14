#include "pmr/types.h"
#include "pmr/VSlots.h"

class ProcessManager;
class Process_Base;
class WGX_TileQuadrant;
class Thing_Base;
class Player_Base;

namespace DTK { class Menu; }
class KartWindow
{
public:
    KartWindow(DTK::Menu* menu);
    ~KartWindow();
    void SetName(const char* name);
    void SetIndex(int index);
    u8 pad0[0x2C];
    u8 m_2c, m_2d, m_2e;
    u8 pad2f[0x38 - 0x2F];
    u32 m_38;
};

// FUNCTION: PMR 0x00432560
KartWindow::KartWindow(DTK::Menu* menu)
{
    m_2c = 0;
    m_2d = 0;
    m_2e = 0;
    m_38 = 0;
}

// FUNCTION: PMR 0x00432580
KartWindow::~KartWindow()
{
}

// FUNCTION: PMR 0x00432590
void KartWindow::SetName(const char* name)
{
}

// FUNCTION: PMR 0x004325A0
void KartWindow::SetIndex(int index)
{
}

class WGX_TileBase { public: u8 pad0[4]; u16 m_type; u8 pad6[PMR_TILE(0x20) - 6]; float m_position[4]; };
class Tiles_Process_Game
{
public:
#if defined(_MSC_VER)
    virtual Thing_Base* CreateTile_Internal(WGX_TileBase* tile, char create);
    virtual float* GetTilePosition_Internal(WGX_TileBase* tile);
#else
    Thing_Base* CreateTile_Internal_(WGX_TileBase* tile, char create);
    float* GetTilePosition_Internal_(WGX_TileBase* tile);
#endif
    Thing_Base* CreatePMR_Kart(WGX_TileBase* tile);
};

// FUNCTION: PMR 0x00432A10
#ifdef _MSC_VER
float* Tiles_Process_Game::GetTilePosition_Internal(WGX_TileBase* tile)
#else
float* Tiles_Process_Game::GetTilePosition_Internal_(WGX_TileBase* tile)
#endif
{
    float* position = 0;
    if (tile->m_type == 0)
        position = tile->m_position;
    return position;
}

// FUNCTION: PMR 0x00432AF0
#ifdef _MSC_VER
Thing_Base* Tiles_Process_Game::CreateTile_Internal(WGX_TileBase* tile, char create)
#else
Thing_Base* Tiles_Process_Game::CreateTile_Internal_(WGX_TileBase* tile, char create)
#endif
{
    Thing_Base* thing = 0;
    if (tile->m_type == 0)
        thing = CreatePMR_Kart(tile);
    return thing;
}

#include "pmr/NetSource.h"
#include "pmr/NetInstance.h"
#include "pmr/ThingSource_Base.h"
#include "pmr/ThingManager_Process.h"
class Thing_Projectile;
struct CollisionActor_Base4325A0 { virtual void V0(); };
struct IType4325A0 { virtual void V0(); };
class Thing_Base : public CollisionActor_Base4325A0, public IType4325A0, public NetInstantiable {};

class ThingSource_Projectile : public ThingSource_Base, public NetSource<NetMessageSource<2>, NetEmptySource>
{
public:
    virtual void Destroy();
#if defined(_MSC_VER)
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 id, u8 flags);
#else
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 id, u8 flags);
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
#endif
    virtual Thing_Base* GetThing(NetInstance* instance) { return static_cast<Thing_Base*>(instance->m_local); }
    virtual void PreMove_Finish(ProcessManager* processes, Thing_Projectile* projectile) = 0;
    virtual u32 GetProximityDetectionDOMTypeMask(const class ThingManager_Process* things) = 0;
    virtual void OnMessage(int message, int from, sbi::net::MessageReader* reader);
};
#if !defined(_MSC_VER)
void ThingSource_Projectile::Destroy() { Detach(); }
#endif
class ThingSource_Projectile_Game : public ThingSource_Projectile
{
public:
    ThingSource_Projectile_Game();
#if defined(_MSC_VER)
    virtual void PreMove_Finish(ProcessManager* processes, Thing_Projectile* projectile);
#else
    virtual void PreMove_Finish(ProcessManager* processes, Thing_Projectile* projectile) { PreMove_Finish_(processes, projectile); }
    void PreMove_Finish_(ProcessManager* processes, Thing_Projectile* projectile);
#endif
    virtual u32 GetProximityDetectionDOMTypeMask(const class ThingManager_Process* things);
};

// FUNCTION: PMR 0x00432980 // PSP: ThingSource_Projectile_Game::ThingSource_Projectile_Game()
ThingSource_Projectile_Game::ThingSource_Projectile_Game()
{
}

// FUNCTION: PMR 0x004329C0 sym=??_E?$NetSource@V?$NetMessageSource@$01@@VNetEmptySource@@@@W3AEPAXI@Z

// FUNCTION: PMR 0x004329D0 sym=??_EThingSource_Projectile_Game@@WM@AEPAXI@Z
// FUNCTION: PMR 0x004329E0 sym=??_EThingSource_Projectile_Game@@WBA@AEPAXI@Z

// FUNCTION: PMR 0x004326D0
u32 ThingSource_Projectile_Game::GetProximityDetectionDOMTypeMask(const ThingManager_Process* things)
{
    u32 mask = things->GetThingTypeData(0x129A71C4)->m_domMask;
    mask |= things->GetThingTypeData(0x129A4A7E)->m_domMask;
    mask |= things->GetThingTypeData(0x18721B16)->m_domMask;
    return mask;
}

namespace sbi { namespace net {
template <class Token> class CompletionHandler
{
public:
    virtual void OnComplete(const Token& token) = 0;
    virtual ~CompletionHandler() {}
};
class AdhocConnectionToken
{
public:
    AdhocConnectionToken();
    u8 m_0;
    int m_result;
    CompletionHandler<AdhocConnectionToken>* m_handler;
    int m_c;
};
class AdhocScanToken { public: u8 pad0[4]; int m_result; };
class AdhocPlatform
{
public:
    virtual void V0(); PMR_VDTOR_2ND
    virtual void V1();
    virtual void Connect(const char* name, AdhocConnectionToken* token);
    virtual void V3();
    virtual void V4();
    virtual void Update();
};
} }

class AdhocConnector : public sbi::net::CompletionHandler<sbi::net::AdhocScanToken>,
                       public sbi::net::CompletionHandler<sbi::net::AdhocConnectionToken>
{
public:
    void Heartbeat();
    virtual void OnComplete(const sbi::net::AdhocScanToken& token);
    virtual void OnComplete(const sbi::net::AdhocConnectionToken& token);
    u8 m_8[8];
    sbi::net::AdhocPlatform* m_platform;
    int m_state;
};

// FUNCTION: PMR 0x00432D70
void AdhocConnector::Heartbeat()
{
    if (m_state == 1)
        m_platform->Update();
}

// FUNCTION: PMR 0x00432D80
void AdhocConnector::OnComplete(const sbi::net::AdhocConnectionToken& token)
{
    m_state = token.m_result ? 2 : 3;
}

// FUNCTION: PMR 0x00433CB0
void AdhocConnector::OnComplete(const sbi::net::AdhocScanToken& token)
{
    if (token.m_result == 0)
    {
        sbi::net::AdhocConnectionToken connect;
        connect.m_handler = this;
        m_platform->Connect("sbipmr", &connect);
    }
    else
        m_state = 2;
}
