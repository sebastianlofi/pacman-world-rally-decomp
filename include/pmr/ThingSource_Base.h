#ifndef PMR_THINGSOURCE_BASE_H
#define PMR_THINGSOURCE_BASE_H
#include "pmr/types.h"

class Thing_Base;
class ThingList;
class Process_Base;
struct EngineProcesses;

class ThingSource_Base
{
public:
    ThingSource_Base() {}
    virtual void Destroy() {}
    virtual char IsThingTypeIncludedInMoveThings() { return true; }
    virtual char IsThingTypeRenderable() { return true; }
#if defined(_MSC_VER)
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 id, u8 flags);
#else
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 id, u8 flags);
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
#endif
    virtual void OnProcessAdded(Process_Base* process) {}
    virtual void OnProcessRemoved(Process_Base* process) {}
    void Init(EngineProcesses* processes, u32 type);
    Thing_Base* AllocateThing();
    void DeallocateThing(Thing_Base* thing);
    Thing_Base* InitThing(Thing_Base* thing, Thing_Base* parent, void* data);
    Thing_Base* InitSlave(Thing_Base* thing, Thing_Base* parent, Thing_Base* master, ThingList* list, void* data,
                          u16 slaveType, u8 node);
    EngineProcesses* m_pEngineProcesses;
    u32 m_type;
};

#endif
