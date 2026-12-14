#ifndef W8_NET_SOURCES_H
#define W8_NET_SOURCES_H
#include "d3v_things.h"

class NetInstance;
class Player_Base;
class Network_Process;

struct NetCritterData;
struct NewCritterData;
struct EngineProcesses;
class Thing_Critter;

class ThingSource_Critter : public ThingSource_Base, public NetSource<NetMessageSource<1>, NetObjectSource<NetCritterData, 0> >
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
    virtual void OnMessage(int type, int from, sbi::net::MessageReader* reader);
    void Init(EngineProcesses* processes);
    NetInstance* CreateNetInstance(Thing_Critter* critter, NewCritterData* data);
    void NetInit();
    void NetDestroy();
};

#endif
