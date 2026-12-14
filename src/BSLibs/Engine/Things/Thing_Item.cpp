#include "pmr/types.h"
#include "pmr/NetworkProcessView.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Player.h"
#include "pmr/NetInstance.h"
#include "pmr/NetSource.h"
#include "pmr/RandomNumberGenerator.h"
#include "PMR/agents/d2c_things.h"

class Script_CollisionProperties;
class Triggers_Process { public: void ThingPickedUp(Thing_Base* thing, Thing_Base* item); };
class NavPoints_Process
{
public:
    int FindIndexOfNearestNavPoint(Vector* pos, int from, char a, float range, void* groups);
};
class Players_Process { public: u8 pad0[PMR_VIEW_SIZE(0x2C, 0x40)]; Player_Base* m_pFirst; };   // the player list's newest entry

struct WGX_TileBase { u32 m_id; u16 m_type; u16 m_6; Thing_Base* m_thing; u8 pad0c[PMR_VIEW_SIZE(0x30 - 0xC, 0x38 - 0x10)]; int m_respawnTime;
                      int m_respawnTimeNext; };
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(WGX_TileBase, m_respawnTime) == 0x38 && __builtin_offsetof(WGX_TileBase, m_respawnTimeNext) == 0x3C), "WGX_TileBase: the type-15 tile natively");
#endif
class Tiles_Process { public: WGX_TileBase* GetTileByID(u32 type, u32 id); };
#include "pmr/MessageFormatter.h"
#include "pmr/TypeRegistrationObject.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif
namespace sbi { namespace net {
struct ClientSet { ClientSet() : m_count(0), m_mask(0) {} int m_count; u32 m_mask; };
class Message
{
public:
    virtual ~Message();
    virtual void V1();
    virtual void V2();
    virtual void Send(char type, ClientSet& clients, const char* buf, unsigned int size, bool reliable);
    static MessageFormatter* GetFormatter();
};
} }
struct NetMessages { u8 pad0[PMR_NETPROC_ITEMMESSAGE]; sbi::net::Message* m_item; };
class Network_Process
{
public:
    NetInstance* GetInstance(int key);
    u8 pad0[PMR_NETPROC_MESSAGEPAIRS];
    NetMessages* m_pMessages;
};
struct EngineProcesses_Head { void* pad0[0x64 / 4]; };
struct EngineProcesses_Tiles { Tiles_Process* m_pTiles; };
struct EngineProcesses_Pad68 { void* pad68[(0x74 - 0x68) / 4]; };
struct EngineProcesses_Network { Network_Process* m_pNetwork; };
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Tiles, public EngineProcesses_Pad68,
                         public EngineProcesses_Network {};

struct Script_ItemSprite { u16 m_texture; u16 m_2; u8 m_4; u8 m_5, m_6, m_7; u32 m_8; float m_height; Color* m_color; };
struct Script_ItemHealth { int m_hitPoints; u8 m_retarget; u8 m_5, m_6, m_7; float m_range; u32 m_thing; };
struct Script_SlaveScript { u16 m_0, m_2; u32 m_4, m_8, m_c, m_10, m_14; u16 m_18; u8 m_1a; };
struct Script_Slave { u8 m_kind; u8 m_1, m_2, m_3; Script_SlaveScript* m_script; u32 m_8[(sizeof(void*) == 8 ? 0x40 : 0x40 - 8) / 4]; };
class Script_Slave_ARRAY { public: u32 m_count; Script_Slave* m_data; u32 m_8; };
struct Script_ItemData { u32 m_0, m_4, m_8, m_c, m_10; u16 m_14; };
#if defined(_MSC_VER)
#define ITEM_PTR32(T) T*
#else
template <class T> struct ItemPtr32 { u32 v; operator T*() const { return (T*)(unsigned long long)v; } T* operator->() const { return (T*)(unsigned long long)v; } };
#define ITEM_PTR32(T) ItemPtr32<T>
#endif
struct Script_Item
{
    ITEM_PTR32(Script_ItemData) m_data;
    u32 m_lifetime;
    u8 m_sprite;
    u8 m_anyone;
    u8 m_delay;
    char m_kind;
    Script_ItemSprite* m_spriteDef;
    __w64 unsigned int m_10;
    float m_radius;
    float m_magnet;
    float m_magnetAccel;
    __w64 unsigned int m_20;
    float m_height;
    float m_spin[2];
    __w64 unsigned int m_collect;
    float m_fxHeight;
    u8 m_fxAtCollector;
    u8 m_fxCollectorRotation;
    u8 m_fxVelocity;
    u8 m_damageable;
    __w64 unsigned int m_sound;
    Script_Item* m_next;
    __w64 unsigned int m_spawn;
    __w64 unsigned int m_expire;
    float m_viewDistance;
    Script_ItemHealth* m_health;
    u8 m_hasCollision;
    u8 m_55, m_56, m_57;
    Script_CollisionProperties* m_collision;
    ITEM_PTR32(const Script_TargetInfo) m_targetInfo;
    Script_Slave_ARRAY m_slaves;
    u32 m_maxCount;
};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(Script_Item, m_height) == 0x38 && __builtin_offsetof(Script_Item, m_spawn) == 0x68 &&
              __builtin_offsetof(Script_Item, m_targetInfo) == 0x98 && __builtin_offsetof(Script_Item, m_slaves) == 0xA0 &&
              sizeof(Script_Item) == 0xC0, "Script_Item: the native pack layout (pmr/PackRecords_Thing.h)");
#endif

// Thing_EventSequence's init data (the item's effects).
struct EventSequence_InitData
{
    int m_team;
    u32 m_4;
    u32 m_8, m_c;
    Vector m_pos;
    Quaternion m_rotation;
    Vector m_velocity;
    Vector m_spin;
    __w64 unsigned int m_thingType;
    Player_Base* m_player;
    float m_58;
    float m_5c;
    u32 m_60;
    u8 m_flag;
};

// Init_Internal's data.
struct Item_InitData
{
    int m_team;
    u32 m_4, m_8, m_c;
    Quaternion m_rotation;
    Vector m_pos;
    Vector m_velocity;
    Script_Item* m_script;
    float m_viewDistance;
    u8 m_48;
    int m_respawn;
    int m_respawnRange;
};

// The light an item of kind 1 shows (GFX_Base::Add3DSprite).
struct ItemSprite { float x, y, z; u32 m_c; u32 m_10; Color m_color; u32 m_18; u16 m_1c; u8 m_1e; u8 m_1f; };

// Targeting (ValidateTarget): the type's item-kind filter, the selection's modes.
struct Script_TargetFilter { u32 m_0; const char* m_kinds; };
class Script_TargetType { public: u32 m_0; Script_TargetFilter* m_filter; };
class Script_TargetSelection { public: u32 m_0[(sizeof(void*) == 8 ? 0x28 : 0x20) / 4]; u16 m_20; u8 m_mode; u8 m_percent; };

namespace CollisionLib { class CollisionInfo { public: CollisionInfoThing m_a; }; }
static inline Player_Base* PlayerOf(Thing_Base* t) { return t->m_pPlayer; }
static inline Player_Base* Hitter(CollisionLib::CollisionInfo* info)
{
    Thing_Base* t = info->m_a.Get();
    return t ? PlayerOf(t) : 0;
}

static inline bool TestFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }
static inline float Dot(const Vector& a, const Vector& b) { return DotProduct(a, b); }
static inline int NetKey(NetInstance*& n) { return n ? n->m_key : -1; }
static inline Tiles_Process* TilesOf(Thing_Base* t) { return static_cast<EngineProcesses_Tiles*>(t->m_pEngineProcesses)->m_pTiles; }

// DYNINIT: PMR 0x004F6F80
TypeRegistrationObject Thing_Item::m_TypeID(1, "Thing_Item");

// FUNCTION: PMR 0x00487430 // PSP: Thing_Item::Release_Internal()
void Thing_Item::Release_Internal()
{
    if (m_script) {
        if (m_script->m_slaves.m_8 > 0)
            m_script->m_slaves.m_8--;
        else
            m_script->m_slaves.m_8 = 0;
    }
}

// FUNCTION: PMR 0x00487450 // PSP: Thing_Item::Draw_Internal()
char Thing_Item::Draw_Internal()
{
    if (!m_respawnTime && !m_lodState)
    {
        if (TestFlag(this, 4))
        {
            Matrix& m = *GetMatrix();
            m.FromQuaternion_(m_rotation, 1.0f);
        }
        if (m_script->m_slaves.m_count > 0)
        {
            m_pThingManager->SharedSlaveHolder_DrawSharedSlaves(this, &m_script->m_slaves);
            DrawStatelessSlaves(&m_script->m_slaves);
        }
        if (m_script->m_sprite == 1)
        {
            Singleton<Gfx::GFX_Base>::pSingleton->SetWorldMatrix(Matrix_Base::m_identity);
            ItemSprite* s = (ItemSprite*)Singleton<Gfx::GFX_Base>::pSingleton->Add3DSprite(m_script->m_spriteDef->m_texture);
            s->x = GetMatrix()->m[3][0];
            s->y = GetMatrix()->m[3][1] + m_script->m_spriteDef->m_height;
            s->z = GetMatrix()->m[3][2];
            s->m_c = m_script->m_spriteDef->m_8;
            s->m_10 = 0;
            Color c = *m_script->m_spriteDef->m_color;
            s->m_color = c;
            s->m_1f = m_script->m_spriteDef->m_4;
            s->m_1e = 0;
        }
    }
    return true;
}

// FUNCTION: PMR 0x00487570 // PSP: Thing_Item::GetNearestNavPoint()
AINavPoint* Thing_Item::GetNearestNavPoint()
{
    return (AINavPoint*)m_nearestNavPoint;
}

// FUNCTION: PMR 0x00487580 // PSP: Thing_Item::EmancipateSlave()
void Thing_Item::EmancipateSlave()
{
    m_thingFlags &= ~4;
    if (GetThingShape(0) == 0)
    {
        m_pThingManager->AddToDOM(this);
        m_thingFlags &= ~0x10;
    }
}

#if defined(_WIN64)
void Thing_Item::InvalidateRange(long long a, long long b)
#else
// FUNCTION: PMR 0x004875B0 // PSP: Thing_Item::InvalidateRange(long, long)
void Thing_Item::InvalidateRange(long a, long b)
#endif
{
#if defined(__LP64__) || defined(_WIN64)
    if (DataPack_RangeHas64(a, b, m_script))
#else
    if ((long)m_script >= a && (long)m_script < b)
#endif
        Release();
}

// FUNCTION: PMR 0x004875D0 // PSP: Thing_Item::ValidateTarget(Script_TargetType*, ThingTargetData*, Script_TargetSelection*, ThingTarget*, float*, float*)
bool Thing_Item::ValidateTarget(Script_TargetType* type, ThingTargetData* data, Script_TargetSelection* sel,
                                ThingTarget* target, float* dist, float* angle)
{
    bool r = false;
    char kind = *type->m_filter->m_kinds;
    if (!kind || kind == m_script->m_kind)
    {
        if (m_pThingManager->VerifyTargetRangeAndAngle(data, (Vector*)GetMatrix()->m[3], GetMatrix(), sel, dist, angle))
            r = m_pThingManager->VerifyTargetSelection(data, target, sel->m_mode, sel->m_percent,
                                                       (Vector*)GetMatrix()->m[3], this, *dist, *angle);
    }
    return r;
}

// FUNCTION: PMR 0x00487670 // PSP: Thing_Item::GetCollisionProperties(Matrix*)
void* Thing_Item::GetCollisionProperties(Matrix* m)
{
    if (!m_script->m_hasCollision)
        return 0;
    return m_script->m_collision;
}

// FUNCTION: PMR 0x00487690 // PSP: Thing_Item::ResetTargetingScript()
void Thing_Item::ResetTargetingScript()
{
    m_targetInfo = m_script->m_targetInfo;
}

// FUNCTION: PMR 0x004876A0 // PSP: Thing_Item::SetTargetingScript(const Script_TargetInfo*)
void Thing_Item::SetTargetingScript(const Script_TargetInfo* info)
{
    m_targetInfo = info;
}

// FUNCTION: PMR 0x004876B0 // PSP: Thing_Item::GetTargetingScript() const
const Script_TargetInfo* Thing_Item::GetTargetingScript() const
{
    return m_targetInfo;
}

// FUNCTION: PMR 0x004876C0 // PSP: Thing_Item::SetScript(Script_Item*)
void Thing_Item::SetScript(Script_Item* script)
{
    if (script == m_script)
        return;
    if (m_script) {
        if (m_script->m_slaves.m_8 > 0)
            m_script->m_slaves.m_8--;
        else
            m_script->m_slaves.m_8 = 0;
        if (script->m_spawn) {
            EventSequence_InitData d;
            d.m_thingType = script->m_spawn;
            d.m_pos = *(Vector*)GetMatrix()->m[3];
            d.m_rotation = m_rotation;
            d.m_velocity.x = d.m_velocity.y = d.m_velocity.z = 0.0f;
            d.m_player = 0;
            d.m_58 = 0.0f;
            d.m_5c = 0.0f;
            d.m_spin.Zero();
            d.m_flag = (m_thingFlags >> 27) & 1;
            d.m_team = 0;
            d.m_4 = 0;
            m_pThingManager->CreateThing(this, 0x129960A0, &d);
        }
    }
    m_script = script;
    script->m_slaves.m_8++;
    SetRadius(m_script->m_magnet);
    Script_Item* cur = m_script;
    m_radiusSquared = cur->m_radius * cur->m_radius;
    if (cur->m_data)
        m_15E = cur->m_data->m_14;
    m_life = cur->m_delay;
    m_lifetime = cur->m_lifetime;
    m_speed = 0;
    m_target = 0;
    ResetTargetingScript();
    if (m_lodState != 1)
        m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_script->m_slaves, 0xFF);
    if (m_script->m_health)
        SetHitPoints(m_script->m_health->m_hitPoints, 0);
    m_thingFlags &= ~0x00800000;
    Script_Slave_ARRAY* slaves = &m_script->m_slaves;
    for (u32 i = 0; i < slaves->m_count; i++) {
        Script_Slave* e = &slaves->m_data[i];
        if (e->m_kind == 6 && e->m_script->m_1a)
            m_thingFlags |= 0x00800000;
    }
}

// FUNCTION: PMR 0x00487880 // PSP: Thing_Item::Init_Internal(void*)
char Thing_Item::Init_Internal(void* data)
{
    Item_InitData* d = (Item_InitData*)data;
    bool ok = false;
    m_script = 0;
    m_lodState = 0;
    m_respawn = d->m_respawn;
    m_respawnRange = d->m_respawnRange;
    m_respawnTime = 0;
    if (d->m_script->m_slaves.m_8 < d->m_script->m_maxCount) {
        m_nearestNavPoint = -1;
        m_shape = 2;
        *(Vector*)GetMatrix()->m[3] = d->m_pos;
        GetMatrix()->m[3][3] = 1.0f;
        *GetVelocity() = d->m_velocity;
        m_rotation = d->m_rotation;
        Matrix& m = *GetMatrix();
        m.FromQuaternion_(m_rotation, 1.0f);
        m_viewDistance = d->m_viewDistance;
        SetScript(d->m_script);
        if (m_viewDistance == 0.0f)
            m_viewDistance = m_script->m_viewDistance;
        m_thingFlags |= 0x00200000;
        Vector euler;
        euler.x = 0.0f;
        euler.y = RandomAdd(m_script->m_spin[0], m_script->m_spin[1]) * 0.017453292f;
        euler.z = 0.0f;
        Quaternion q;
        q = euler;
        Vector_Base axis;
        axis = q;
        m_thingFlags |= 0x10;
        m_spinAxis.x = axis.x;
        m_spinAxis.y = axis.y;
        m_spinAxis.z = axis.z;
        m_spinRate = axis.w;
        NavPoints_Process* nav = m_pThingManager->m_pNavPoints;
        if (nav)
            m_nearestNavPoint = nav->FindIndexOfNearestNavPoint((Vector*)GetMatrix()->m[3], -1, 0, 1.0e10f, 0);
        m_pThingManager->AddToDOM(this);
        m_180 = d->m_48;
        m_lifetime = m_script->m_lifetime;
        m_speed = 0;
        m_target = 0;
        ok = true;
    } else
        m_script = 0;
    return ok;
}

// FUNCTION: PMR 0x00487A60 // PSP: Thing_Item::DoPickup(Thing_Base*)
bool Thing_Item::DoPickup(Thing_Base* thing)
{
    if (thing->Process_ThingPickup(this)) {
        if (thing->m_pThingManager->m_pTriggers)
            thing->m_pThingManager->m_pTriggers->ThingPickedUp(thing, this);
        if (m_script->m_collect) {
            EventSequence_InitData d;
            d.m_thingType = m_script->m_collect;
            if (!m_script->m_fxAtCollector)
                d.m_pos = *(Vector*)GetMatrix()->m[3];
            else
                d.m_pos = *(Vector*)thing->GetMatrix()->m[3];
            if (!m_script->m_fxCollectorRotation)
                d.m_rotation = m_rotation;
            else
                d.m_rotation = thing->m_rotation;
            d.m_pos.y += m_script->m_fxHeight;
            d.m_velocity.x = d.m_velocity.y = d.m_velocity.z = 0.0f;
            if (m_script->m_fxVelocity == 1)
                d.m_velocity = *thing->GetVelocity();
            d.m_player = thing->m_pPlayer;
            d.m_58 = 0.0f;
            d.m_5c = 0.0f;
            d.m_spin.Zero();
            d.m_flag = (m_thingFlags >> 27) & 1;
            d.m_team = thing->m_team;
            d.m_4 = 0;
            thing->m_pThingManager->CreateThing(this, 0x129960A0, &d);
        }
        if (m_d0 != -1 && thing->m_pThingManager->m_pTiles) {
            WGX_TileBase* tile = thing->m_pThingManager->m_pTiles->GetTileByID(15, m_d0);
            if (m_script->m_next == 0)
                tile->m_respawnTimeNext = tile->m_respawnTime;
            else
                m_respawn = tile->m_respawnTime;
        }
        if (m_respawn == 0) {
            if (m_script->m_next)
                SetScript(m_script->m_next);
            else
                Release();
            return true;
        }
        m_respawnTime = RandomAdd_s32(m_respawn, m_respawnRange);
        m_slaves.ReleaseSlavesBySlaveType(0xFF);
        return true;
    }
    return false;
}

// FUNCTION: PMR 0x00487C40 // PSP: Thing_Item::Pickup(Thing_Base*)
bool Thing_Item::Pickup(Thing_Base* thing)
{
    bool r = false;
    u32 type = GetWorldTileType();
    u32 id = m_d0;
    bool networked = TilesOf(this)->GetTileByID(type, id) != 0;
    if (!TestFlag(thing, 27) || !networked) {
        r = DoPickup(thing);
        if (r && !TestFlag(thing, 27) && networked && GetNetMessage() && thing->m_netInstance) {
            int key = NetKey(thing->m_netInstance);
            NetItemEvent::Event e;
            e.m_type = 0;
            e.m_id = id;
            e.m_value = key;
            e.Send(GetNetMessage(), sbi::net::ClientSet());
        }
    }
    return r;
}

// FUNCTION: PMR 0x00487D00 // PSP: Thing_Item::DynamicCollideImpact(CollisionLib::CollisionInfo*, float, int)
void Thing_Item::DynamicCollideImpact(CollisionLib::CollisionInfo* info, float impulse, int damage)
{
    if (0.0f == (float)damage || !m_script->m_damageable)
        return;
    SetHitPoints(GetHitPoints() - damage, 0);
    if (GetHitPoints() > 0)
        return;
    if (m_script->m_health->m_retarget) {
        Player_Base* player = Hitter(info);
        if (player) {
            Thing_Base* t = player->m_thing;
            if (t) {
                float d = ((Vector*)t->GetMatrix()->m[3])->Distance(*(Vector*)GetMatrix()->m[3]);
                if (d < m_script->m_health->m_range) {
                    Pickup(player->m_thing);
                    return;
                }
            }
        }
    }
    if (m_respawn == 0) {
        if (m_script->m_next)
            SetScript(m_script->m_next);
        else
            Release();
    } else {
        m_respawnTime = RandomAdd_s32(m_respawn, m_respawnRange);
        m_slaves.ReleaseSlavesBySlaveType(0xFF);
    }
    if (m_script->m_health->m_thing) {
        EventSequence_InitData d;
        d.m_thingType = m_script->m_health->m_thing;
        d.m_pos = *(Vector*)GetMatrix()->m[3];
        d.m_rotation = m_rotation;
        d.m_velocity.x = d.m_velocity.y = d.m_velocity.z = 0.0f;
        d.m_58 = 0.0f;
        d.m_5c = 0.0f;
        d.m_player = 0;
        d.m_spin.Zero();
        d.m_flag = (m_thingFlags >> 27) & 1;
        d.m_team = m_team;
        d.m_4 = 0;
        m_pThingManager->CreateThing(this, 0x129960A0, &d);
    }
}

// FUNCTION: PMR 0x00487EC0 // PSP: Thing_Item::OnEvent(const NetItemEvent::Event&)
void Thing_Item::OnEvent(const NetItemEvent::Event& e)
{
    if (e.m_type != 0)
        return;
    EngineProcesses_Network* processes = m_pEngineProcesses;
    Network_Process* network = processes->m_pNetwork;
    int key = e.m_value;
    NetInstance* instance = network->GetInstance(key);
    if (!instance)
        return;
    Thing_Base* t = instance->m_source->GetThing(instance);
    if (t)
        DoPickup(t);
}

// FUNCTION: PMR 0x00487F10 // PSP: Thing_Item::Move_Internal(char)
void Thing_Item::Move_Internal(char a)
{
    if (a)
        return;
    if (m_lifetime > 0)
    {
        if (m_lifetime > g_iDeltaTimeMS)
            m_lifetime -= g_iDeltaTimeMS;
        else if (m_respawn == 0)
        {
            Script_Item* s = m_script;
            if (s->m_next)
                SetScript(s->m_next);
            else
            {
                if (s->m_expire)
                {
                    EventSequence_InitData d;
                    d.m_thingType = m_script->m_expire;
                    d.m_pos = *(Vector*)GetMatrix()->m[3];
                    d.m_rotation = m_rotation;
                    d.m_velocity.x = d.m_velocity.y = d.m_velocity.z = 0.0f;
                    d.m_player = 0;
                    d.m_58 = 0.0f;
                    d.m_5c = 0.0f;
                    d.m_spin.Zero();
                    d.m_flag = (m_thingFlags >> 27) & 1;
                    d.m_team = 0;
                    d.m_4 = 0;
                    m_pThingManager->CreateThing(this, 0x129960A0, &d);
                }
                Release();
                return;
            }
        }
        else
        {
            m_respawnTime = RandomAdd_s32(m_respawn, m_respawnRange);
            m_slaves.ReleaseSlavesBySlaveType(0xFF);
        }
    }
    if (m_respawnTime > 0)
    {
        if (m_respawnTime > g_iDeltaTimeMS)
        {
            m_respawnTime -= g_iDeltaTimeMS;
            return;
        }
        m_respawnTime = 0;
        if (m_script->m_next)
            SetScript(m_script->m_next);
        if (m_lodState != 1)
            m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_script->m_slaves, 0xFF);
        return;
    }
    if (m_viewDistance != 0.0f)
    {
        Gfx::GFX_Base* gfx = Singleton<Gfx::GFX_Base>::pSingleton;
        float d = gfx->FindMinCameraDistSquared(*(Vector*)GetMatrix()->m[3]);
        if (d > m_viewDistance * m_viewDistance)
        {
            if (m_lodState == 0)
            {
                m_lodState = 2;
                if (CanSlavesBeRemovedForPerformanceOptimization())
                {
                    m_slaves.ReleaseSlavesBySlaveType(0xFF);
                    m_lodState = 1;
                }
            }
        }
        else
        {
            if (m_lodState == 1)
                m_slaves.InitAllSlavesNow(m_pThingManager, this, this, &m_script->m_slaves, 0xFF);
            m_lodState = 0;
        }
    }
    if (m_life > 0 && (m_life -= g_iDeltaTimeMS) < 0)
        SetPlayer(0);
    if (m_lodState == 0 && m_spinRate != 0.0f)
    {
        Quaternion q;
        q(m_spinAxis, g_fDeltaTimeSec * m_spinRate * 10.0f);
        Quaternion r;
        r.Multiply(m_rotation, q);
        m_rotation = r;
    }
    Player_Base* owner = m_pPlayer;
    if (m_script->m_kind == 7 && owner)
    {
        Thing_Base* t = owner->m_thing;
        if (t)
            m_nearestNavPoint = (int)t->GetNearestNavPoint();
    }
    Thing_Base* target = m_target;
    Player_Base* p;
    if (target && ((u8&)target->m_thingFlags & 1 || (u8)(target->m_thingFlags >> 1) & 1 || ((p = target->m_pPlayer) && p->IsPlayerGameComplete())))
        m_target = 0;
    for (Player_Base* n = m_pThingManager->m_pPlayers->m_pFirst; n; n = n->m_next)
    {
        Thing_Base* t = n->m_thing;
        if (t && !((u8)(t->m_thingFlags >> 27) & 1) && (m_script->m_anyone || n->IsHumanPlayer()) && !n->IsPlayerGameComplete())
        {
            float d = ((Vector*)t->GetMatrix()->m[3])->DistanceSquared(*(Vector*)GetMatrix()->m[3]);
            if (d < m_radiusSquared)
            {
                Pickup(t);
                return;
            }
            if (!m_target && m_script->m_magnet > 0.0f && d < m_script->m_magnet * m_script->m_magnet)
                m_target = t;
        }
    }
    if (m_target)
    {
        m_speed += g_fDeltaTimeSec * m_script->m_magnetAccel;
        m_thingFlags = (m_thingFlags & ~0x10) | 0x400;
        Vector dir;
        dir = *GetVelocity();
        *GetVelocity() = *(Vector*)m_target->GetMatrix()->m[3];
        *GetVelocity() -= *(Vector*)GetMatrix()->m[3];
        if (Dot(*GetVelocity(), dir) < 0.0f)
        {
            Pickup(m_target);
            return;
        }
        GetVelocity()->Normalize();
        *GetVelocity() *= m_speed;
        return;
    }
    if (m_speed > 0.0f)
    {
        m_speed = 0.0f;
        m_thingFlags = (m_thingFlags & ~0x400) | 0x10;
        GetVelocity()->Zero();
    }
}

// FUNCTION: PMR 0x00488450 // PSP: NetItemEvent::Event::Send(sbi::net::Message*, sbi::net::ClientSet)
inline void NetItemEvent::Event::Send(sbi::net::Message* message, sbi::net::ClientSet clients)
{
    char buf[12];
    char* p = buf;
    sbi::net::MessageFormatter* f = sbi::net::Message::GetFormatter();
    char type = 3;
    f->Write(m_type, p);
    f->Write(m_id, p);
    if (m_type == 0)
    {
        type = 2;
        f->Write(m_value, p);
    }
    message->Send(type, clients, buf, p - buf, true);
}

// FUNCTION: PMR 0x004884F0
inline sbi::net::Message* Thing_Item::GetNetMessage()
{
    if (static_cast<EngineProcesses_Network*>(m_pEngineProcesses)->m_pNetwork)
        return static_cast<EngineProcesses_Network*>(m_pEngineProcesses)->m_pNetwork->m_pMessages->m_item;
    return 0;
}
