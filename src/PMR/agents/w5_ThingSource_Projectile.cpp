#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include <string.h>

class NetInstance
{
public:
    u32 m_key;
    void SetLocal(class NetInstantiable* obj);
    void SetRemote(void* obj);
};
class NetInstantiable
{
public:
    virtual ~NetInstantiable();
    NetInstance* m_instance;
    u32 GetKey() { u32 key; if (m_instance) key = m_instance->m_key; else key = (u32)-1; return key; }
};
class NetSourceBase
{
public:
    virtual ~NetSourceBase();
    virtual void* GetSocket();
};
class Network_Process { public: NetInstance* CreateInstance(NetSourceBase* source); };
struct NetProcesses { Network_Process* m_network; };
struct EngineProcesses_Base { void* pad[0x74 / 4]; };
struct EngineProcesses : EngineProcesses_Base, NetProcesses {};

class CollisionActor_Base9 { public: virtual void V0(); };
class IType9 { public: virtual void V0(); };
class Thing_Base : public CollisionActor_Base9, public IType9, public NetInstantiable {};

struct NetAddress { u32 a, b; NetAddress() : a(0), b(0) {} };
struct ProjVec3
{
    float x, y, z;
    ProjVec3& operator=(const ProjVec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct ProjPair { u32 a, b; ProjPair(u32 x, u32 y) : a(x), b(y) {} };
struct ProjColorF { float r, g, b, a; };
struct ProjPackInfo { s8 m_0; s8 m_1; u8 pad[2]; u32 m_4; };
class DataPack_PTR
{
public:
    DataPack_PTR(const void* p);
    u8 m_0, m_1;
    u32 m_4;
};
// Creation data of a projectile.
struct ProjectileData
{
    u32 m_0;
    u8 pad4[0xC];
    ProjVec3 m_pos;
    u8 pad1c[4];
    ProjVec3 m_dir;
    u8 pad2c[4];
    u32 m_30;
    u8 pad34[0xC];
    ProjColorF m_color;
    u8* m_script;
    NetInstantiable* m_target;
};
class ProjectileCreateBody
{
public:
    u8 data[0x34];
    void Set(const ProjPair& owner, const ProjVec3& pos, const ProjVec3& dir, u32 d, const ProjColorF& color,
             const ProjPackInfo& pack, u32 target);
};
class ProjectileCreateMessage
{
public:
    u32 m_key;
    ProjectileCreateBody m_body;
    void Send(void* socket, struct NetAddress addr) PMR_NATIVE_SYMBOL("_ZN7C49CD804SendEP13ISocket49CD8015ClientSet49CD80");
};

class ThingList;
class ThingSource_Base
{
public:
    virtual void Destroy();
    virtual char IsThingTypeIncludedInMoveThings();
    virtual char IsThingTypeRenderable();
#if defined(_MSC_VER)
    virtual Thing_Base* Create(Thing_Base* master, void* data);
    virtual Thing_Base* Create(Thing_Base* master, Thing_Base* slave, ThingList* list, void* data, u16 a, u8 b);
#else
    virtual Thing_Base* Create(Thing_Base* master, Thing_Base* slave, ThingList* list, void* data, u16 a, u8 b);
    virtual Thing_Base* Create(Thing_Base* master, void* data);
#endif
    Thing_Base* AllocateThing();
    Thing_Base* InitThing(Thing_Base* thing, Thing_Base* master, void* data);
    EngineProcesses* m_processes;
    u32 m_8;
};
class ThingSource_Projectile : public ThingSource_Base, public NetSourceBase
{
public:
#if !defined(_MSC_VER)
    virtual void Destroy();
#endif
#if defined(_MSC_VER)
    virtual Thing_Base* Create(Thing_Base* master, void* data);
    virtual Thing_Base* Create(Thing_Base* master, Thing_Base* slave, ThingList* list, void* data, u16 a, u8 b);
#else
    virtual Thing_Base* Create(Thing_Base* master, Thing_Base* slave, ThingList* list, void* data, u16 a, u8 b);
    virtual Thing_Base* Create(Thing_Base* master, void* data);
#endif
};

// FUNCTION: PMR 0x0049C720 sym=?Create@ThingSource_Projectile@@UAEPAVThing_Base@@PAV2@0PAVThingList@@PAXGE@Z // PSP: ThingSource_Projectile::Create(Thing_Base*, Thing_Base*, ThingList*, void*, unsigned short, unsigned char)
Thing_Base* ThingSource_Projectile::Create(Thing_Base* master, Thing_Base* slave, ThingList* list, void* data, u16 a, u8 b)
{
    return 0;
}

// FUNCTION: PMR 0x0049C770 sym=?Create@ThingSource_Projectile@@UAEPAVThing_Base@@PAV2@PAX@Z // PSP: ThingSource_Projectile::Create(Thing_Base*, void*)
Thing_Base* ThingSource_Projectile::Create(Thing_Base* master, void* p)
{
    Thing_Base* thing = AllocateThing();
    if (thing)
    {
        ProjectileData* data = (ProjectileData*)p;
        if (GetSocket() && *data->m_script)
        {
            NetProcesses* procs = m_processes;
            NetInstance* inst = procs->m_network->CreateInstance(this);
            if (inst)
            {
                NetInstantiable* local = thing;
                inst->SetRemote(0);
                local->m_instance = inst;
                inst->SetLocal(local);
                u32 target = data->m_target ? data->m_target->GetKey() : (u32)-1;
                u32 id = data->m_0;
                DataPack_PTR pack(data->m_script);
                ProjPackInfo info;
                memset(&info, 0, sizeof(info));
                info.m_0 = pack.m_0;
                info.m_1 = pack.m_1;
                info.m_4 = pack.m_4;
                ProjectileCreateBody body;
                body.Set(ProjPair(master ? master->GetKey() : (u32)-1, id), data->m_pos, data->m_dir, data->m_30, data->m_color, info, target);
                ProjectileCreateMessage msg;
                msg.m_key = inst->m_key;
                msg.m_body = body;
                msg.Send(GetSocket(), NetAddress());
            }
        }
        InitThing(thing, master, p);
    }
    return thing;
}
