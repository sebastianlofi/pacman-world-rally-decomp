#ifndef PMR_THINGLIST_H
#define PMR_THINGLIST_H

#include "pmr/types.h"

class Thing_Base;
class ThingManager_Process;
class Matrix;
class Vector;
class Script_Slave_ARRAY;

class ThingList
{
public:
    ThingList();
    void Init();
    void Append(Thing_Base* thing);
    Thing_Base* Pop();
    int GetTotal();
    Thing_Base* GetByType(u32 type);
    bool IsInList(Thing_Base* thing);
    void ReleaseAll();
    void NotifyOfActorsBeingRemoved();
    void Remove_Internal(Thing_Base* thing);
    void RemoveReleasedThings();
    void ReleaseAndRemoveAll();
    void EmancipateSlavesByType(Matrix* m, u8 type, char keepParent);
    void EmancipateSlave(Matrix* m, Thing_Base* thing);
    void AttachSlave(Thing_Base* slave, Thing_Base* master, char setNode, u16 node, Vector* pos,
                     u16 slaveType);
    void Remove(Thing_Base* thing);
    void ReleaseSlavesBySlaveType(u16 type);
    void InitAllSlavesNow(ThingManager_Process* mgr, Thing_Base* master, Thing_Base* owner, Script_Slave_ARRAY* slaves,
                          u8 mode);

    ThingManager_Process* m_pThingManager;
    Thing_Base* m_pLast;
    Thing_Base* m_pFirst;
};

#endif
