#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Thing_Base.h"
#include "pmr/ThingManager_Process.h"

class Script_Slave { public: u8 pad0[sizeof(void*) == 8 ? 0x20 : 0x10]; Vector m_offset; u8 pad20[0x20]; };
class Script_Slave_ARRAY { public: u32 m_count; Script_Slave* m_data; u32 m_8; };

static inline bool ThingList_IsReleased(const Thing_Base* t) { return (t->m_thingFlags & 1) != 0; }
static inline bool ThingList_TestFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

// FUNCTION: PMR 0x0044CC90 // PSP: ThingList::ThingList()
ThingList::ThingList()
{
    m_pLast = 0;
    m_pFirst = 0;
    m_pThingManager = 0;
}

// FUNCTION: PMR 0x0044CCA0 // PSP: ThingList::Init()
void ThingList::Init()
{
    m_pLast = 0;
    m_pFirst = 0;
    m_pThingManager = 0;
}

// FUNCTION: PMR 0x0044CCB0 // PSP: ThingList::Append(Thing_Base*)
void ThingList::Append(Thing_Base* thing)
{
    Thing_Base* last = m_pLast;
    if (last) {
        last->m_pNext = thing;
        thing->m_pPrev = last;
    } else {
        m_pThingManager = thing->m_pThingManager;
        m_pFirst = thing;
    }
    m_pLast = thing;
}

// FUNCTION: PMR 0x0044CCE0 // PSP: ThingList::Pop()
Thing_Base* ThingList::Pop()
{
    Thing_Base* r = 0;
    if (m_pThingManager) {
        Thing_Base* thing = m_pFirst;
        if (thing) {
            Thing_Base* next = thing->m_pNext;
            if (next) {
                m_pFirst = next;
                next->m_pPrev = 0;
            } else {
                m_pLast = 0;
                m_pFirst = 0;
            }
            thing->m_pPrev = 0;
            thing->m_pNext = 0;
            r = thing;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0044CD20 // PSP: ThingList::GetTotal()
int ThingList::GetTotal()
{
    int n = 0;
    if (m_pThingManager)
        for (Thing_Base* t = m_pLast; t; t = t->m_pPrev)
            n++;
    return n;
}

// FUNCTION: PMR 0x0044CD40 // PSP: ThingList::GetByType(unsigned int)
Thing_Base* ThingList::GetByType(u32 type)
{
    Thing_Base* r = 0;
    if (m_pThingManager)
        for (Thing_Base* t = m_pLast; t && !r; t = t->m_pPrev) {
            if (type == t->m_pThingTypeData->m_type)
                r = t;
            else
                r = t->ParseSlaveListOnThingListGetByType(type);
        }
    return r;
}

// FUNCTION: PMR 0x0044CD80 // PSP: ThingList::IsInList(Thing_Base*)
bool ThingList::IsInList(Thing_Base* thing)
{
    bool found = false;
    if (m_pThingManager) {
        for (Thing_Base* t = m_pLast; t && !found; t = t->m_pPrev)
            found = thing == t;
    }
    return found;
}

#pragma auto_inline(off)
// FUNCTION: PMR 0x0044CDB0 // PSP: ThingList::ReleaseAll()
void ThingList::ReleaseAll()
{
    if (m_pThingManager) {
        Thing_Base* next;
        for (Thing_Base* t = m_pLast; t; t = next) {
            next = t->m_pPrev;
            if (!ThingList_IsReleased(t) && !ThingList_TestFlag(t, 1))
                t->Release();
        }
    }
}

#pragma auto_inline(on)

// FUNCTION: PMR 0x0044CDE0 // PSP: ThingList::NotifyOfActorsBeingRemoved()
void ThingList::NotifyOfActorsBeingRemoved()
{
    for (Thing_Base* t = m_pLast; t; t = t->m_pPrev)
        if (!ThingList_IsReleased(t) && ThingList_TestFlag(t, 6))
            t->ActorsBeingReleased();
}

static inline void ThingList_Unlink(ThingList* list, Thing_Base* thing)
{
    if (list->m_pThingManager && thing) {
        if (list->m_pFirst == thing)
            list->m_pFirst = thing->m_pNext;
        if (thing->m_pNext == 0)
            list->m_pLast = thing->m_pPrev;
        else
            thing->m_pNext->m_pPrev = thing->m_pPrev;
        if (thing->m_pPrev)
            thing->m_pPrev->m_pNext = thing->m_pNext;
        thing->m_pPrev = 0;
        thing->m_pNext = 0;
    }
}

#pragma auto_inline(off)
// FUNCTION: PMR 0x0044CE10 // PSP: ThingList::Remove_Internal(Thing_Base*)
void ThingList::Remove_Internal(Thing_Base* thing)
{
    ThingList_Unlink(this, thing);
}
#pragma auto_inline(on)

// FUNCTION: PMR 0x0044CE60 // PSP: ThingList::RemoveReleasedThings()
void ThingList::RemoveReleasedThings()
{
    if (m_pThingManager) {
        NotifyOfActorsBeingRemoved();
        Thing_Base* t = m_pLast;
        while (t) {
            Thing_Base* next = t->m_pPrev;
            if (t->m_thingFlags & 1) {
                t->m_slaves.ReleaseAll();
                t->m_slaves.RemoveReleasedThings();
                ThingList_Unlink(this, t);
                t->m_pThingTypeData->m_freeList.Append(t);
                t->m_thingFlags = (t->m_thingFlags & ~1) | 2;
            }
            t = next;
        }
    }
}

// FUNCTION: PMR 0x0044CF10 // PSP: ThingList::ReleaseAndRemoveAll()
void ThingList::ReleaseAndRemoveAll()
{
    ReleaseAll();
    RemoveReleasedThings();
}

// FUNCTION: PMR 0x0044CF20 // PSP: ThingList::EmancipateSlavesByType(Matrix*, unsigned char, char)
void ThingList::EmancipateSlavesByType(Matrix* m, u8 type, char keepParent)
{
    if (m_pThingManager) {
        Thing_Base* next;
        for (Thing_Base* t = m_pLast; t; t = next) {
            next = t->m_pPrev;
            if (t->m_slaveType == type) {
                ThingList_Unlink(this, t);
                *t->GetMatrix() *= *m;
                if (!keepParent)
                    t->SetParent(0);
                m_pThingManager->m_activeList.Append(t);
                t->EmancipateSlave();
            }
        }
    }
}

// FUNCTION: PMR 0x0044CFF0 // PSP: ThingList::EmancipateSlave(Matrix*, Thing_Base*)
void ThingList::EmancipateSlave(Matrix* m, Thing_Base* thing)
{
    if (m_pThingManager) {
        bool found = false;
        for (Thing_Base* t = m_pLast; t; t = t->m_pPrev) {
            if (found)
                break;
            found = thing == t;
        }
        if (found) {
            Remove_Internal(thing);
            thing->SlaveTransform(m);
            thing->SetParent(0);
            m_pThingManager->m_activeList.Append(thing);
            thing->EmancipateSlave();
        }
    }
}

// FUNCTION: PMR 0x0044D090 // PSP: ThingList::AttachSlave(Thing_Base*, Thing_Base*, char, unsigned short, Vector*, unsigned short)
void ThingList::AttachSlave(Thing_Base* slave, Thing_Base* master, char setNode, u16 node, Vector* pos, u16 slaveType)
{
    if (ThingList_TestFlag(slave, 2)) {
        Thing_Base* old = slave->m_pMaster;
        if (old)
            old->m_slaves.EmancipateSlave(old->GetMatrix(), slave);
    }
    ThingList_Unlink(&m_pThingManager->m_activeList, slave);
    if (setNode)
        slave->SetNode(node);
    *(Vector*)slave->GetMatrix()->m[3] = *pos;
    slave->GetMatrix()->m[3][3] = 1.0f;
    slave->m_thingFlags |= 4;
    slave->m_slaveType = slaveType;
    slave->SetParent(master);
    slave->m_pMaster = master;
    Append(slave);
}

// FUNCTION: PMR 0x0044D180 // PSP: ThingList::Remove(Thing_Base*)
void ThingList::Remove(Thing_Base* thing)
{
    if (thing) {
        thing->m_thingFlags |= 1;
        NotifyOfActorsBeingRemoved();
        Remove_Internal(thing);
    }
}

// FUNCTION: PMR 0x0044D1B0 // PSP: ThingList::ReleaseSlavesBySlaveType(unsigned short)
void ThingList::ReleaseSlavesBySlaveType(u16 type)
{
    if (m_pThingManager) {
        Thing_Base* next;
        for (Thing_Base* t = m_pLast; t; t = next) {
            next = t->m_pPrev;
            if (t->m_slaveType == type) {
                t->Release();
                t->m_thingFlags |= 1;
                NotifyOfActorsBeingRemoved();
                ThingList_Unlink(this, t);
                t->m_thingFlags = (t->m_thingFlags & ~1) | 2;
                t->m_pThingTypeData->m_freeList.Append(t);
            }
        }
    }
}

// FUNCTION: PMR 0x0044D290 // PSP: ThingList::InitAllSlavesNow(ThingManager_Process*, Thing_Base*, Thing_Base*, Script_Slave_ARRAY*, unsigned char)
void ThingList::InitAllSlavesNow(ThingManager_Process* tm, Thing_Base* master, Thing_Base* owner, Script_Slave_ARRAY* slaves, u8 type)
{
    if (!m_pThingManager) {
        m_pThingManager = tm;
        if (!tm)
            return;
    }
    ReleaseSlavesBySlaveType(type);
    for (u32 i = 0; i < slaves->m_count; i++) {
        Quaternion q;
        q = Quaternion_Base::m_identity;
        Script_Slave* s = &slaves->m_data[i];
        m_pThingManager->TriggerSlaves(master, owner, this, s, &s->m_offset, &q, &Vector_Base::m_zero, type, 0);
    }
}
