#include "pmr/types.h"
#include "pmr/KartLayout.h"
#include "pmr/Vector.h"
#include "pmr/ThingManager_Process.h"

class Player_Base;
class WGX_TileBase;
class WGX_TilePlayer;
class NetInstance;
namespace sbi { namespace net { class MessageReader; } }

class NetSourceBase
{
public:
    virtual ~NetSourceBase();
    virtual void* GetNetMessage();
    virtual void* GetThing(NetInstance* instance);
    virtual Player_Base* GetPlayer(NetInstance* instance);
};
class NetInstance
{
public:
    u8 pad0[PMR_VIEW_SIZE(0x10, 0x18)];
    NetSourceBase* m_source;
};
class Network_Process { public: NetInstance* GetInstance(int key); };
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 layer, u32 id); };
class ThingManager_Process_Get : public ThingManager_Process
{
public:
    Tiles_Process* GetTiles() { return m_pTiles; }
};

namespace NetKartEvent {
class Event
{
public:
    u8 m_type;
    u8 pad1[3];
    int m_instanceKey;
    u8 pad8[0x14 - 0x08];
    int m_killerKey;
    u8 m_hasTile;
    u8 pad19[3];
    u32 m_tileID;
    int m_turbo;
};
}

namespace CollisionLib { class CollisionActor_Base { public: virtual u32 GetDOMMask() = 0; }; }
class IType { public: virtual bool IsOfType(u32 id) = 0; };
class NetInstantiable
{
public:
    virtual ~NetInstantiable() {}
    virtual void OnNetDataChange() {}
    virtual void OnNetEvent(int event, const void* data) {}
    virtual void OnNetInstanceDestroy(NetInstance* instance) {}
    NetInstance* m_instance;
};
class Thing_Base : public CollisionLib::CollisionActor_Base, public IType, public NetInstantiable
{
public:
    void Release();
    u8 pad10[PMR_KPAD(0x10, 0x18)];
    ThingManager_Process_Get* m_world;
};
class Thing_PMR_Kart_Base : public Thing_Base
{
public:
    u8 pad1c[PMR_KPAD(0x1C, 0x480)];
};
namespace sbi { namespace net {
class NetObjectUpdateSlot { public: virtual ~NetObjectUpdateSlot() {} virtual void OnUpdate(); };
} }
class Thing_PMR_Kart : public Thing_PMR_Kart_Base, public sbi::net::NetObjectUpdateSlot
{
public:
#if !defined(_MSC_VER)
    virtual u32 GetWorldTileType();
#endif
    virtual void OnNetEvent(int event, const void* data);
    void ActivatePowerPellet();
    void ActivateEyes();
    void PlayNitro();
    void ActivateTurbo(int turbo);
    void PerformKill(Player_Base* killer, WGX_TilePlayer* tile);
};

// FUNCTION: PMR 0x0042A840
void Thing_PMR_Kart::OnNetEvent(int event, const void* data)
{
    const NetKartEvent::Event* e = (const NetKartEvent::Event*)data;
    switch (e->m_type)
    {
    case 6:
        Release();
        break;
    case 1:
        ActivatePowerPellet();
        break;
    case 2:
        ActivateEyes();
        break;
    case 3:
        PlayNitro();
        break;
    case 4:
        ActivateTurbo(e->m_turbo);
        break;
    case 5:
    {
        Player_Base* killer = 0;
        if (e->m_killerKey != -1)
        {
            NetInstance* instance = m_world->GetNetwork()->GetInstance(e->m_killerKey);
            if (instance)
                killer = instance->m_source->GetPlayer(instance);
        }
        WGX_TilePlayer* tile = 0;
        if (e->m_hasTile)
            tile = (WGX_TilePlayer*)m_world->GetTiles()->GetTileByID(11, e->m_tileID);
        PerformKill(killer, tile);
        break;
    }
    }
}

inline bool IsIdentity(const Quaternion& q) { return q.w == 1.0f && q.x == 0.0f && q.y == 0.0f && q.z == 0.0f; }
namespace Gfx {
class AnimNodeEx
{
public:
    Quaternion m_rotation;
    Vector m_position;
    u8 pad20[0x20];
};
}

// FUNCTION: PMR 0x0042BFC0
void CombineNodeArrays(Gfx::AnimNodeEx* dst, Gfx::AnimNodeEx* src, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
    {
        if (!IsIdentity(src[i].m_rotation))
            dst[i].m_rotation *= src[i].m_rotation;
        dst[i].m_position.x += src[i].m_position.x;
        dst[i].m_position.y += src[i].m_position.y;
        dst[i].m_position.z += src[i].m_position.z;
    }
}
