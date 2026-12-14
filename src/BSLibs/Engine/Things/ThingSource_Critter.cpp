#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/NetTrace.h"
#include "pmr/NetTypeLib.h"
#include <string.h>
#include "pmr/MessageFormatter.h"
#include "pmr/GhostKartData.h"
#include "pmr/NetCritterEvent.h"
#include "PMR/agents/w8_net_sources.h"
#include "pmr/NetworkProcessView.h"

namespace sbi { namespace net {
class NetObject;
struct ClientSet { u32 m_0; u32 m_4; };
class MessageSignal
{
public:
    virtual ~MessageSignal();
    virtual void Connect(NetSignalConnection* connection, MessageSlot* slot);
};
class Message
{
public:
    virtual ~Message();
    virtual MessageSignal* GetSignal();
    virtual int GetID() const;
    virtual void Send(char channel, ClientSet& to, const char* data, unsigned int size, bool reliable);
    static MessageFormatter* GetFormatter();
};
class NetClassSignal
{
public:
    virtual ~NetClassSignal();
    virtual void Connect(NetSignalConnection* connection, NetClassSlot* slot);
};
class NetClass
{
public:
    virtual ~NetClass();
    virtual NetObject* CreateObject(int ownership, unsigned int a, bool b, bool c, void* data, const char* name);
    virtual NetClassSignal* GetSignal();
};
} }

class Player_Base : public NetInstantiable {};

class Network_Process
{
public:
    NetInstance* GetInstance(int key);
    NetInstance* CreateInstance(NetSourceBase* source, int key, int owner);
    NetInstance* CreateInstance(NetSourceBase* source);
    u8 pad0[PMR_NETPROC_TYPES];
    NetTypes m_types;
    NetMessages m_messages;
};

struct EngineProcesses_Head { void* pad0[0x74 / 4]; };
struct EngineProcesses_Network { Network_Process* m_pNetwork; };
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Network {};

class DataPack_PTR
{
public:
    DataPack_PTR() {}
    DataPack_PTR(const void* data);
    void* GetPtr();
    u8 m_pack;
    u8 m_file;
    int m_index;
};

struct Script_Critter { u8 pad0[PMR_VIEW_SIZE(0x7B, 0xB3)]; u8 m_netCreate; };

void DebugPrintf(const char* fmt, ...);

static inline Network_Process* Network(EngineProcesses* processes)
{
    EngineProcesses_Network* p = processes;
    return p->m_pNetwork;
}

// Thing_Base flag 27 (the thing's network object is detached).
static inline bool IsDetached(Thing_Base* thing)
{
    return ((thing->m_thingFlags >> 27) & 1) != 0;
}

static inline int NetKey(NetInstance* instance)
{
    int key;
    if (instance)
        key = instance->m_key;
    else
        key = -1;
    return key;
}

// FUNCTION: PMR 0x00491B40 // STANDIN: emitted through a dead if (0) reference in ThingSource_Critter::Init
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x00490DD0 // PSP: ThingSource_Critter::Init(EngineProcesses*)
void ThingSource_Critter::Init(EngineProcesses* processes)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    ThingSource_Base::Init(processes, 0x129A71C4);
}

// FUNCTION: PMR 0x00490DF0 // PSP: ThingSource_Critter::CreateNetInstance(Thing_Critter*, NewCritterData*)
NetInstance* ThingSource_Critter::CreateNetInstance(Thing_Critter* critter, NewCritterData* data)
{
    NetInstance* instance = 0;
    if (m_class && data->m_script->m_netCreate)
    {
        NetSourceBase* source = this;
        EngineProcesses_Network* processes = m_pEngineProcesses;
        instance = processes->m_pNetwork->CreateInstance(source);
        if (instance && critter)
        {
            NetCritterData d = NetCritterData::Default();
            d.m_key = instance->m_key;
            d.m_rot.Set(data->m_rot);
            d.m_pos.Set(data->m_pos);
            sbi::net::NetObject* object = m_class->CreateObject(0, 0, 0, 0, &d, 0);
            source->Link(instance, critter, object);
        }
    }
    return instance;
}

// FUNCTION: PMR 0x00490EB0 // PSP: ThingSource_Critter::OnMessage(int, int, sbi::net::MessageReader*)
void ThingSource_Critter::OnMessage(int type, int from, sbi::net::MessageReader* reader)
{
    NetCritterEvent::Event e;
    e.Receive(reader);
    NetInstance* instance = Network(m_pEngineProcesses)->GetInstance(e.m_key);
    if (e.m_type <= NetCritterEvent::CREATE_SLAVE)
    {
        if (instance || (instance = Network(m_pEngineProcesses)->CreateInstance(this, e.m_key, from)) != 0)
        {
            Thing_Base* thing = 0;
            DataPack_PTR script;
            script.m_pack = e.m_create.m_script.m_pack;
            script.m_file = e.m_create.m_script.m_file;
            script.m_index = e.m_create.m_script.m_index;
            Script_Critter* s = (Script_Critter*)script.GetPtr();
            NewCritterData d;
            if (s)
            {
                Player_Base* parent = 0;
                NetInstance* p;
                if (e.m_create.m_parent != -1 && (p = Network(m_pEngineProcesses)->GetInstance(e.m_create.m_parent)) != 0)
                    parent = p->m_source->GetPlayer(p);
                d.m_0 = e.m_create.m_4;
                d.m_master = 0;
                const Vector& pos = e.m_create.m_pos;
                d.m_pos = pos;
                const Quaternion& rot = e.m_create.m_rot;
                d.m_rot = rot;
                d.m_spin.Identity();
                d.m_script = s;
                d.m_parent = parent;
                d.m_remote = 1;
                thing = AllocateThing();
            }
            else
                NetTrace("Unable to find a script for the networked critter");
            if (thing)
            {
                NetInstantiable* local = thing;
                local->m_netInstance = instance;
                instance->SetLocal(local);
                NetInstance* c = Network(m_pEngineProcesses)->GetInstance(e.m_create.m_type);
                Thing_Base* critterType = c ? c->m_source->GetThing(c) : 0;
                if (e.m_type == NetCritterEvent::CREATE)
                {
                    NetTrace("Received critter create key %i\n", e.m_key);
                    InitThing(thing, critterType, &d);
                }
                else
                {
                    NetTrace("Received critter slave key %i\n", e.m_key);
                    NetInstance* mi = Network(m_pEngineProcesses)->GetInstance(e.m_slave.m_master);
                    Thing_Base* master;
                    if (!mi)
                        master = 0;
                    else
                        master = mi->m_source->GetThing(mi);
                    d.m_master = master;
                    const bool& hasMaster = master != 0;
                    if (hasMaster)
                    {
                        ThingList* list = master->GetThingList(e.m_slave.m_list);
                        const bool& hasList = list != 0;
                        if (hasList)
                        {
                            InitSlave(thing, critterType, master, list, &d, e.m_slave.m_slaveType, e.m_slave.m_node);
                            return;
                        }
                    }
                    else
                        NetTrace("Could not find master %i for the critter slave", e.m_slave.m_master);
                    DeallocateThing(thing);
                }
            }
        }
    }
    else
    {
        NetInstantiable* local;
        if (instance && (local = instance->m_local) != 0)
            local->OnNetEvent(from, &e);
        else
            DebugPrintf("Unable to dispatch critter event type %i to key %i\n", e.m_type, e.m_key);
    }
}

// FUNCTION: PMR 0x00491150 // PSP: ThingSource_Critter::NetInit()
void ThingSource_Critter::NetInit()
{
    EngineProcesses_Network* processes = m_pEngineProcesses;
    NetSource<NetMessageSource<1>, NetObjectSource<NetCritterData, 0> >::NetInit(processes->m_pNetwork);
}

// FUNCTION: PMR 0x00491180 // PSP: ThingSource_Critter::NetDestroy()
void ThingSource_Critter::NetDestroy()
{
    NetMessageSource<1>::Detach();
    NetObjectSource<NetCritterData, 0>::Detach();
}

// FUNCTION: PMR 0x004911C0 // PSP: ThingSource_Critter::Destroy()
void ThingSource_Critter::Destroy()
{
    NetMessageSource<1>::Detach();
    NetObjectSource<NetCritterData, 0>::Detach();
}

// FUNCTION: PMR 0x00491200 // PSP: ThingSource_Critter::Create(Thing_Base*, void*)
Thing_Base* ThingSource_Critter::Create(Thing_Base* owner, void* data)
{
    NewCritterData* d = (NewCritterData*)data;
    Thing_Base* thing = AllocateThing();
    NetInstance* instance = CreateNetInstance(static_cast<Thing_Critter*>(thing), d);
    if (thing)
    {
        if (instance)
        {
            NetTrace("Creating critter %s key %i\n");
            int parent;
            if (d->m_parent)
                parent = NetKey(d->m_parent->m_netInstance);
            else
                parent = -1;
            u32 v0 = d->m_0;
            DataPack_PTR pack(d->m_script);
            if (pack.m_index != -1)
            {
                NetScriptRef script;
                memset(&script, 0, sizeof(script));
                script.m_pack = pack.m_pack;
                script.m_file = pack.m_file;
                script.m_index = pack.m_index;
                int type = owner ? NetKey(owner->m_netInstance) : -1;
                NetCritterEvent::CreateHead head;
                head.m_type = type;
                head.m_4 = v0;
                NetCritterEvent::CreateData create;
                create.Set(head, d->m_pos, d->m_rot, script, parent);
                NetCritterEvent::Event e;
                e.m_type = NetCritterEvent::CREATE;
                e.m_key = instance->m_key;
                e.m_create = create;
                sbi::net::ClientSet all;
                all.m_0 = 0;
                all.m_4 = 0;
                e.Send(GetNetMessage(), all);
            }
            else
                NetTrace("Failed to serialize a critter script!!\n");
        }
        InitThing(thing, owner, data);
    }
    return thing;
}

// FUNCTION: PMR 0x00491340 // PSP: ThingSource_Critter::Create(Thing_Base*, Thing_Base*, ThingList*, void*, unsigned short, unsigned char)
Thing_Base* ThingSource_Critter::Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 id, u8 flags)
{
    NewCritterData* d = (NewCritterData*)data;
    bool ok = true;
    if (d->m_script->m_netCreate && master->m_netInstance && IsDetached(master))
        ok = false;
    Thing_Base* thing = 0;
    if (ok)
    {
        thing = AllocateThing();
        const bool& allocated = thing != 0;
        if (allocated)
        {
            NetInstance* instance = CreateNetInstance(static_cast<Thing_Critter*>(thing), d);
            if (instance)
            {
                NetTrace("Creating critter %s slave key %i\n");
                int parent;
                if (d->m_parent)
                    parent = NetKey(d->m_parent->m_netInstance);
                else
                    parent = -1;
                u32 v0 = d->m_0;
                DataPack_PTR pack(d->m_script);
                if (pack.m_index != -1)
                {
                    NetScriptRef script;
                    memset(&script, 0, sizeof(script));
                    script.m_pack = pack.m_pack;
                    script.m_file = pack.m_file;
                    script.m_index = pack.m_index;
                    int type = owner ? NetKey(owner->m_netInstance) : -1;
                    NetCritterEvent::CreateData create;
                    create.Set(NetCritterEvent::CreateHead(type, v0), d->m_pos, d->m_rot, script, parent);
                    NetCritterEvent::SlaveData slave;
                    slave.m_master = NetKey(master->m_netInstance);
                    slave.m_list = master->GetThingListID(list);
                    slave.m_slaveType = id;
                    slave.m_node = flags;
                    NetCritterEvent::Event e;
                    e.m_type = NetCritterEvent::CREATE_SLAVE;
                    e.m_key = instance->m_key;
                    e.m_create = create;
                    e.m_slave = slave;
                    sbi::net::ClientSet all;
                    all.m_0 = 0;
                    all.m_4 = 0;
                    e.Send(GetNetMessage(), all);
                }
                else
                    NetTrace("Failed to serialize a critter script!!\n");
            }
            InitSlave(thing, owner, master, list, data, id, flags);
        }
    }
    return thing;
}

// FUNCTION: PMR 0x00491530
NetVector3::operator Vector() const
{
    return Vector(x, y, z, 1.0f);
}

// FUNCTION: PMR 0x00491560
NetCritterData NetCritterData::Default()
{
    NetCritterData d = {0};
    GhostKartRotation rot = {0};
    rot.y = 1;
    d.m_rot = rot;
    NetVector24 pos = {0};
    d.m_pos = pos;
    NetVector16 vel = {0};
    d.m_vel = vel;
    return d;
}

// FUNCTION: PMR 0x00491620
void NetCritterEvent::SlaveData::Write(char*& p, sbi::net::MessageFormatter* f) const
{
    f->Write(m_master, p);
    f->Write(m_list, p);
    f->Write(m_slaveType, p);
    f->Write(m_node, p);
}

// FUNCTION: PMR 0x00491670
void NetCritterEvent::SlaveData::Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f)
{
    f->Read(r, m_master);
    f->Read(r, m_list);
    f->Read(r, m_slaveType);
    f->Read(r, m_node);
}

// FUNCTION: PMR 0x004916B0
void NetCritterEvent::CreateData::Set(const CreateHead& head, const Vector& pos, const Quaternion& rot,
                                      const NetScriptRef& script, int parent)
{
    m_type = head.m_type;
    m_4 = head.m_4;
    m_pos.x = pos.x;
    m_pos.y = pos.y;
    m_pos.z = pos.z;
    m_rot.Set(rot);
    m_script = script;
    m_parent = parent;
}

// FUNCTION: PMR 0x00491700
void NetCritterEvent::CreateData::Write(char*& p, sbi::net::MessageFormatter* f) const
{
    f->Write(m_type, p);
    f->Write(m_4, p);
    f->Write(m_pos.x, p);
    f->Write(m_pos.y, p);
    f->Write(m_pos.z, p);
    f->Write(m_rot.x, p);
    f->Write(m_rot.y, p);
    f->Write(m_rot.z, p);
    f->Write(m_rot.w, p);
    m_script.Write(p, f);
    f->Write(m_parent, p);
}

// FUNCTION: PMR 0x004917B0
void NetCritterEvent::CreateData::Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f)
{
    f->Read(r, m_type);
    f->Read(r, m_4);
    f->Read(r, m_pos.x);
    f->Read(r, m_pos.y);
    f->Read(r, m_pos.z);
    f->Read(r, m_rot.x);
    f->Read(r, m_rot.y);
    f->Read(r, m_rot.z);
    f->Read(r, m_rot.w);
    m_script.Read(r, f);
    f->Read(r, m_parent);
}

// FUNCTION: PMR 0x00491860
void NetCritterEvent::StateData::Write(char*& p, sbi::net::MessageFormatter* f) const
{
    f->Write(m_state, p);
    f->Write(m_flags, p);
    u8 mode = m_flags & 3;
    if (mode == 1)
    {
        f->Write(m_target, p);
        m_script.Write(p, f);
    }
    else if (mode == 2)
        f->Write(m_10, p);
    if (m_flags & 4)
        f->Write(m_14, p);
}

// FUNCTION: PMR 0x004918F0
void NetCritterEvent::StateData::Read(sbi::net::MessageReader* r, sbi::net::MessageFormatter* f)
{
    f->Read(r, m_state);
    f->Read(r, m_flags);
    u8 mode = m_flags & 3;
    if (mode == 1)
    {
        f->Read(r, m_target);
        m_script.Read(r, f);
    }
    else if (mode == 2)
        f->Read(r, m_10);
    if (m_flags & 4)
        f->Read(r, m_14);
}

// FUNCTION: PMR 0x00491980 // PSP: NetCritterEvent::Event::Send(sbi::net::Message*, sbi::net::ClientSet) (by analogy: NetPlayerEvent's)
void NetCritterEvent::Event::Send(sbi::net::Message* message, sbi::net::ClientSet to)
{
    char buffer[0x38];
    char* p = buffer;
    sbi::net::MessageFormatter* f = sbi::net::Message::GetFormatter();
    f->Write(m_type, p);
    f->Write(m_key, p);
    switch (m_type)
    {
    case STATE:
        m_state.Write(p, f);
        break;
    case CREATE_SLAVE:
        m_create.Write(p, f);
        m_slave.Write(p, f);
        break;
    case CREATE:
        m_create.Write(p, f);
        break;
    }
    message->Send(3, to, buffer, p - buffer, true);
}

// FUNCTION: PMR 0x00491A40 // PSP: NetCritterEvent::Event::Receive(sbi::net::MessageReader*) (by analogy: NetPlayerEvent's)
void NetCritterEvent::Event::Receive(sbi::net::MessageReader* reader)
{
    sbi::net::MessageFormatter* f = sbi::net::Message::GetFormatter();
    f->Read(reader, m_type);
    f->Read(reader, m_key);
    switch (m_type)
    {
    case STATE:
        m_state.Read(reader, f);
        break;
    case CREATE_SLAVE:
        m_create.Read(reader, f);
        m_slave.Read(reader, f);
        break;
    case CREATE:
        m_create.Read(reader, f);
        break;
    }
}

template <int N> inline void NetMessageSource<N>::NetInit(Network_Process* network)
{
    m_message = (sbi::net::Message*)network->m_messages.m_pairs[N].m_c;
    m_message->GetSignal()->Connect(&m_connection, this);
}

template <class T, int N> inline void NetObjectSource<T, N>::NetInit(Network_Process* network, NetSourceBase* source)
{
    this->m_network = network;
    this->m_source = source;
    this->m_class = (sbi::net::NetClass*)network->m_types.m_pairs[N].m_c;
    this->m_class->GetSignal()->Connect(&m_connection, this);
}

// FUNCTION: PMR 0x00491AC0 sym=?NetInit@?$NetSource@V?$NetMessageSource@$00@@V?$NetObjectSource@UNetCritterData@@$0A@@@@@QAEXPAVNetwork_Process@@@Z
template <class M, class O> void NetSource<M, O>::NetInit(Network_Process* network)
{
    M::NetInit(network);
    O::NetInit(network, this);
}
