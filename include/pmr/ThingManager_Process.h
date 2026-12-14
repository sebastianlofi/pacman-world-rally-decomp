#ifndef PMR_THINGMANAGER_PROCESS_H
#define PMR_THINGMANAGER_PROCESS_H

#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/ThingList.h"
#include "pmr/OShapeHolders.h"

class ProcessManager;
struct EngineProcesses;
class Thing_Base;
class Vector;
class Matrix;
class Quaternion;
class ThingSource_Base;
struct DOMEntryData;
class ThingTargetData;
class ThingTarget;
class Script_TargetSelection;
class ThingNavPath;
class Script_SlaveTrack;
class Script_Slave;
class Script_Slave_ARRAY;
class Script_ActorDOMSelection;
class Script_Skeleton_Node_And_Offset_ARRAY;
class DynamicObjectManager_Process;
class Players_Process;
class Collisions_Process;
class ViewManager_Process;
class ThingLights_Process;
class NavPoints_Process;
class Particles_Process;
class Motions_Process;
class Triggers_Process;
class LensFlare_Process;
class Lights_Process;
class BulletHoles_Process;
class World_Process;
class Volumes_Process;
class SoundManager_Process;
class ForceFeedback_Process;
class Tiles_Process;
class Flashes_Process;
class GameSettings_Process;
class Trails_Process;
class Player_Base;
class Network_Process;

struct ThingTypeData
{
    ThingTypeData() {}
    ThingList m_freeList;
    ThingSource_Base* m_pSource;
    u32 m_type;
    u32 m_domMask;
    u8* m_pThings;
    u16 m_thingSize;
    u16 m_thingCount;
    u32 m_flags;
};

struct SharedSlaveHolder
{
    Script_SlaveTrack* m_pSlaveTrack;
    ThingList m_slaves;
};

struct CollisionInfoThing
{
    u32 m_invalid;
    Thing_Base* m_pThing;
    Thing_Base* Get() { return !m_invalid ? m_pThing : 0; }
};
struct CollisionInfoCacheEntry
{
    CollisionInfoThing m_a;
    u8 pad8[0x14 - 0x8];
    CollisionInfoThing m_b;
    u8 pad1c[0x90 - 0x1C];
};

class ThingManager_Process : public Process_Base, public Singleton<ThingManager_Process>, public Process_Serializer
{
public:
    ThingManager_Process();
    virtual ~ThingManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual Process_Serializer* GetSerializeInterface() { return this; }
    virtual int GetRestorePriority() { return 3; }
    virtual bool SaveProcess();
    virtual bool RestoreProcess();

    void Destroy();
    bool Create(EngineProcesses* processes, u16 numThingTypes, u16 numSharedSlaveHolders);
    ThingTypeData* GetThingTypeData(u32 type) const;
    void InitThingType(u32 type);
    bool RegisterThingType(ThingTypeData* data);
    Thing_Base* GetThingByIndex(u32 type, u32 index);
    Thing_Base* CreateThing(Thing_Base* owner, u32 type, void* data);
    Thing_Base* CreateSlave(Thing_Base* owner, Thing_Base* master, ThingList* list, u32 type, void* data,
                            u16 slaveType, u8 flags);
#if !defined(_MSC_VER)
    Thing_Base* CreateSlave(Thing_Base* owner, Thing_Base* master, ThingList* list, u32 type, struct EvMsg* msg,
                            u16 slaveType, u8 flags);
#endif
    void SharedSlaveHolder_Release();
    u32 SharedSlaveHolder_Get(Script_SlaveTrack* track);
    void SharedSlaveHolder_Heartbeat();
    void SharedSlaveHolder_DrawSharedSlaves(Thing_Base* master, Script_Slave_ARRAY* slaves);
    void PurgeInactiveFromActiveList();
    void CollisionInfoCache_Clear();
    void CollisionInfoCache_Set(Thing_Base* a, Thing_Base* b);
    int CollisionInfoCache_Get(Thing_Base* a, Thing_Base* b);
    void AddToDOM(Thing_Base* thing);
    bool VerifyTargetSelection(ThingTargetData* data, ThingTarget* target, u8 mode, u8 percent, Vector* pos,
                               Thing_Base* thing, float value, float angle);
    u32 GetDOMMaskDefault(u32 flags);
    u32 GetObjectsWithinRadius(const Vector& pos, float radius, ThingTypeData* type, DOMEntryData* out,
                               u32 max);
    u32 GetActiveThingsOfType(u32 type, Thing_Base** out, u32 max);
#if defined(_WIN64)
    void InvalidateRange(long long begin, long long end);
#else
    void InvalidateRange(long begin, long end);
#endif
    void MoveThings();
    bool VerifyTargetRangeAndAngle(ThingTargetData* data, Vector* pos, Matrix* m, Script_TargetSelection* sel,
                                   float* dist, float* angle);
    void TriggerSlaves(Thing_Base* master, Thing_Base* owner, ThingList* list, Script_Slave* slave, Vector* offset,
                       Quaternion* rotation, const Vector* pos, u8 slaveType,
                       Script_Skeleton_Node_And_Offset_ARRAY* nodes);
    u32 GetDOMMaskFromScript(const Script_ActorDOMSelection* sel, u32 flags);
    char AcquireTarget(ThingTargetData* data, Script_TargetSelection* sel, ThingTarget* target);
    void UpdateNavPath(ThingTargetData* data, Vector* pos, ThingNavPath* path, char replan, char smooth);
    Network_Process* GetNetwork();

    OConvexHullHolder m_convexHulls;
    OBoxHolder m_oBoxes;
    int m_30;
    float m_34, m_38;
    u8 pad3c[0x41 - 0x3C];
    u8 m_41;
    u16 m_42;
    u8 pad44[0x4C - 0x44];
    u32 m_4c;
    float m_50;
    u32 m_54;
    float m_58;
    u32 m_5c;
    float m_60;
    u8 pad64[0x6C - 0x64];
    u32 m_6c, m_70, m_74;
    float m_78;
    u32 m_7c;
    u8 pad80[0x94 - 0x80];
    u32 m_94;
    u8 m_98, m_99, pad9a, m_9b;
    u32 m_9c, m_a0, m_a4, m_a8, m_ac;
    ProcessManager* m_pProcessManager;
    EngineProcesses* m_pEngineProcesses;
    DynamicObjectManager_Process* m_pDynamicObjectManager;
    Players_Process* m_pPlayers;
    Collisions_Process* m_pCollisions;
    ViewManager_Process* m_pViewManager;
    ThingLights_Process* m_pThingLights;
    NavPoints_Process* m_pNavPoints;
    Particles_Process* m_pParticles;
    Motions_Process* m_pMotions;
    Triggers_Process* m_pTriggers;
    LensFlare_Process* m_pLensFlare;
    Lights_Process* m_pLights;
    BulletHoles_Process* m_pBulletHoles;
    World_Process* m_pWorld;
    Volumes_Process* m_pVolumes;
    SoundManager_Process* m_pSoundManager;
    ForceFeedback_Process* m_pForceFeedback;
    Tiles_Process* m_pTiles;
    Flashes_Process* m_pFlashes;
    GameSettings_Process* m_pGameSettings;
    Trails_Process* m_pTrails;
    ThingTypeData* m_pThingTypes;
    SharedSlaveHolder* m_pSharedSlaveHolders;
    ThingList m_activeList;
    Thing_Base* m_pDrawThing;
    Player_Base* m_pSlaveOwner;
    u8 pad124[0x130 - 0x124];
    CollisionInfoCacheEntry m_collisionInfoCache[8];
    u16 m_numSharedSlaveHolders;
    u16 m_maxThingTypes;
    u16 m_numThingTypes;
    u8 m_paused;
    u8 m_releasing;
    u8 m_domTypesRegistered;
    u8 pad5b9[0x5C0 - 0x5B9];
};

#endif
