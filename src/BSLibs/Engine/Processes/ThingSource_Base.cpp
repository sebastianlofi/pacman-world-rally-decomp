#include "pmr/types.h"
#include "pmr/Thing_Base.h"
#include "pmr/ThingList.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/ThingSource_Base.h"

void Dprintf(const char* fmt, ...);

struct EngineProcesses_Head { void* pad0[0x78 / 4]; };
struct EngineProcesses_Things
{
    ThingManager_Process* GetThingManager() { return m_pThingManager; }
    ThingManager_Process* m_pThingManager;
};
struct EngineProcesses : public EngineProcesses_Head, public EngineProcesses_Things {};
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(EngineProcesses, m_pThingManager) == 2 * 0x78, "the thing manager slot (pointer-sized slots)");
#endif

static inline ThingManager_Process* GetThingManager(EngineProcesses* processes)
{
    EngineProcesses_Things* things = processes;
    return things->m_pThingManager;
}

// FUNCTION: PMR 0x0044F5C0 // PSP: ThingSource_Base::Init(EngineProcesses*, unsigned int)
void ThingSource_Base::Init(EngineProcesses* processes, u32 type)
{
    m_pEngineProcesses = processes;
    m_type = type;
}

// FUNCTION: PMR 0x0044F5E0 // PSP: ThingSource_Base::AllocateThing()
Thing_Base* ThingSource_Base::AllocateThing()
{
    Thing_Base* thing = GetThingManager(m_pEngineProcesses)->GetThingTypeData(m_type)->m_freeList.Pop();
    if (!thing)
        Dprintf("ThingSource_Base::AllocateThing - thing overflow - increase max things for this thing type!\n");
    return thing;
}

// FUNCTION: PMR 0x0044F620 // PSP: ThingSource_Base::DeallocateThing(Thing_Base*)
void ThingSource_Base::DeallocateThing(Thing_Base* thing)
{
    EngineProcesses_Things* things = m_pEngineProcesses;
    ThingTypeData* type = things->GetThingManager()->GetThingTypeData(m_type);
    type->m_freeList.Append(thing);
}

// FUNCTION: PMR 0x0044F660 // PSP: ThingSource_Base::InitThing(Thing_Base*, Thing_Base*, void*)
Thing_Base* ThingSource_Base::InitThing(Thing_Base* thing, Thing_Base* parent, void* data)
{
    if (thing) {
        if (!GetThingManager(m_pEngineProcesses)->m_releasing) {
            GetThingManager(m_pEngineProcesses)->m_activeList.Append(thing);
            if (thing->Init(parent, data)) {
                thing->SetMaxHitPoints(thing->GetHitPoints());
            } else {
                thing->Release();
                GetThingManager(m_pEngineProcesses)->m_activeList.RemoveReleasedThings();
                return 0;
            }
        }
    }
    return thing;
}

// FUNCTION: PMR 0x0044F710 // PSP: ThingSource_Base::InitSlave(Thing_Base*, Thing_Base*, Thing_Base*, ThingList*, void*, unsigned short, unsigned char)
Thing_Base* ThingSource_Base::InitSlave(Thing_Base* thing, Thing_Base* parent, Thing_Base* master, ThingList* list,
                                        void* data, u16 slaveType, u8 node)
{
    ThingTypeData* type = GetThingManager(m_pEngineProcesses)->GetThingTypeData(m_type);
    if (thing)
    {
        if (list)
        {
            if (thing->Init(parent, data))
            {
                thing->SetMaxHitPoints(thing->GetHitPoints());
                thing->SetNode(node);
                thing->m_thingFlags |= 4;
                thing->m_slaveType = slaveType;
                list->Append(thing);
            }
            else
            {
                thing->Release();
                type->m_freeList.Append(thing);
                thing = 0;
            }
        }
    }
    return thing;
}
