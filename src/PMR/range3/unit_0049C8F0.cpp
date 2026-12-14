#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Vector.h"
struct IArchive491670
{
    virtual void V0(); PMR_VDTOR_2ND virtual void V1();
    virtual void SerializeS32(__w64 unsigned int ctx, int* v);
    virtual void SerializeF32(__w64 unsigned int ctx, float* v);
    virtual void SerializeU32(__w64 unsigned int ctx, void* v);
};
namespace sbi { namespace net { class MessageFormatter; class MessageReader; class Message { public: static MessageFormatter* GetFormatter(); }; } }
// Spawner: create the remote copy of a spawned thing from its network body.
struct Packed49C8F0 { s8 x, y, z, w; void ToFloat(void* out) const; };
#if !defined(_MSC_VER)
#include "pmr/GhostKartData.h"
void Packed49C8F0::ToFloat(void* out) const
{
    static_assert(sizeof(Packed49C8F0) == sizeof(GhostKartRotation), "0x00413CE0's view");
    Quaternion q = *(const GhostKartRotation*)this;
    __builtin_memcpy(out, &q, sizeof q);
}
#endif
struct Body49C8F0
{
    u32 m_class;
    float m_4;
    float m_pos[3];
    float m_vel[3];
    float m_20;
    Packed49C8F0 m_rot;
    u8 m_owner0, m_owner1;
    int m_ownerSlot;
    int m_parent;
    void Serialize(__w64 unsigned int ctx, IArchive491670* ar);
};
struct Msg49C8F0 { u32 m_id; Body49C8F0 m_body; };
struct SpawnDesc49C8F0
{
    float m_0;
    __w64 unsigned int m_4;
#if !(defined(__LP64__) || defined(_WIN64))
    u8 pad8[8];
#endif
    Vector m_pos;
    Vector m_vel;
    float m_30;
    u8 pad34[0xC];
    Vector m_rot;
    void* m_target;
    __w64 unsigned int m_parent;
    u8 m_remote;
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(SpawnDesc49C8F0, m_4) == 8 && __builtin_offsetof(SpawnDesc49C8F0, m_target) == 0x50
              && __builtin_offsetof(SpawnDesc49C8F0, m_parent) == 0x58 && __builtin_offsetof(SpawnDesc49C8F0, m_remote) == 0x60),
              "SpawnDesc49C8F0: NewProjectileData natively");
#endif
struct DataPack_PTR { u8 m_0, m_1; int m_4; void* GetPtr(); };
struct NetInstance;
struct ThingIf49C8F0 { virtual void V0(); PMR_VDTOR_2ND virtual void V1(); virtual __w64 unsigned int GetClass(NetInstance* t); virtual __w64 unsigned int GetHandle(NetInstance* t); };
struct NetInstance { u8 pad0[PMR_VIEW_SIZE(0x10, 0x18)]; ThingIf49C8F0* m_10; void SetLocal(void* link); };
struct Links49C8F0 { u32 m_0; };
struct Network_Process
{
    NetInstance* GetInstance(u32 id);
    NetInstance* CreateInstance(Links49C8F0* owner, u32 id, u32 from);
};
struct ThingsBase49C8F0 { Network_Process* m_0; };
struct GameHead49C8F0 { void* pad0[0x74 / 4]; };
struct Game49C8F0 : GameHead49C8F0, ThingsBase49C8F0 {};
struct Link49C8F0 { __w64 unsigned int m_0; NetInstance* m_thing; };
struct Spawned49C8F0 { u8 pad0[PMR_VIEW_SIZE(8, 0x10)]; Link49C8F0 m_8; };
class Spawner49C8F0;
struct ThingSource_Projectile
{
    virtual void V0(); PMR_VDTOR_2ND
    virtual void OnMessage(int message, int from, sbi::net::MessageReader* reader);
#if defined(_MSC_VER)
    Spawner49C8F0* Owner() { return (Spawner49C8F0*)((u8*)this - 0x10); }
    Links49C8F0* LinksOf() { return Owner() ? (Links49C8F0*)((u8*)this - 4) : 0; }
    Game49C8F0* GameOf() { return *(Game49C8F0**)((u8*)this - 0xC); }
#else
    Spawner49C8F0* Owner() { return (Spawner49C8F0*)(void*)this; }
    Links49C8F0* LinksOf() { return (Links49C8F0*)((u8*)this + 0x18); }
    Game49C8F0* GameOf() { return *(Game49C8F0**)((u8*)this + 8); }
#endif
    Network_Process* Things() { ThingsBase49C8F0* b = GameOf(); return b->m_0; }
};
class ThingSource_Base
{
public:
    virtual void V0();
    Game49C8F0* m_game;
    u32 m_8;
    Spawned49C8F0* AllocateThing();
    void InitThing(Spawned49C8F0* s, __w64 unsigned int cls, SpawnDesc49C8F0* d);
};
class SpawnerCore49C8F0 : public ThingSource_Base, public Links49C8F0 {};
class Spawner49C8F0 : public SpawnerCore49C8F0, public ThingSource_Projectile
{
public:
    Network_Process* Things() { ThingsBase49C8F0* b = m_game; return b->m_0; }
};
#if !defined(_MSC_VER)
static_assert(sizeof(void*) != 8 || (__builtin_offsetof(Game49C8F0, m_0) == 0xE8 && __builtin_offsetof(Spawned49C8F0, m_8.m_thing) == 0x18
              && __builtin_offsetof(ThingSource_Base, m_game) == 8 && sizeof(ThingSource_Base) == 0x18),
              "unit_0049C8F0 views natively (EngineProcesses, Thing_Base's NetInstantiable, b2_00430000.cpp's ThingSource_Projectile)");
#endif

// FUNCTION: PMR 0x0049C8F0 // PSP: ThingSource_Projectile::OnMessage(int, int, sbi::net::MessageReader*)
void ThingSource_Projectile::OnMessage(int message, int from, sbi::net::MessageReader* reader)
{
    __w64 unsigned int ctx = (__w64 unsigned int)reader;
    IArchive491670* ar = (IArchive491670*)sbi::net::Message::GetFormatter();
    Msg49C8F0 msg;
    ar->SerializeU32(ctx, &msg.m_id);
    msg.m_body.Serialize(ctx, ar);
    NetInstance* t = Things()->GetInstance(msg.m_id);
    if (!t)
        t = Things()->CreateInstance(LinksOf(), msg.m_id, from);
    DataPack_PTR key;
    key.m_0 = msg.m_body.m_owner0;
    key.m_1 = msg.m_body.m_owner1;
    key.m_4 = msg.m_body.m_ownerSlot;
    void* target = key.GetPtr();
    if (target && t)
    {
        __w64 unsigned int parent = 0;
        if (msg.m_body.m_parent != -1)
        {
            NetInstance* p = Things()->GetInstance(msg.m_body.m_parent);
            if (p)
                parent = p->m_10->GetHandle(p);
        }
        SpawnDesc49C8F0 d;
        d.m_0 = msg.m_body.m_4;
        d.m_4 = 0;
        Vector v(msg.m_body.m_pos[0], msg.m_body.m_pos[1], msg.m_body.m_pos[2], 1.0f);
        d.m_pos = v;
        d.m_30 = msg.m_body.m_20;
        msg.m_body.m_rot.ToFloat(&v);
        d.m_rot = v;
        v(msg.m_body.m_vel[0], msg.m_body.m_vel[1], msg.m_body.m_vel[2], 1.0f);
        d.m_vel = v;
        d.m_target = target;
        d.m_parent = parent;
        d.m_remote = 1;
        Spawned49C8F0* s = Owner()->AllocateThing();
        if (s)
        {
            Link49C8F0* l = &s->m_8;
            l->m_thing = t;
            t->SetLocal(l);
            NetInstance* c = Things()->GetInstance(msg.m_body.m_class);
            Owner()->InitThing(s, c ? c->m_10->GetClass(c) : 0, &d);
        }
    }
}
