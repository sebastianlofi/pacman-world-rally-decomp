#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Memory.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/math_util.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/RandomNumberGenerator.h"
#include "pmr/Thing_Base.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/Players_Process.h"
#include <string.h>
#include <math.h>
#if !defined(_MSC_VER)
extern "C" bool Timer_Interrupt300();
#endif
#line 21 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\ThingManager_Process.cpp"

// The other classes as this file uses them (only the members it calls or reads).
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

class ThingSource_Base
{
public:
    virtual void Destroy();
    virtual char IsThingTypeIncludedInMoveThings();
    virtual char IsThingTypeRenderable();
#if defined(_MSC_VER)
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 slaveType, u8 flags);
#else
    virtual Thing_Base* Create(Thing_Base* owner, Thing_Base* master, ThingList* list, void* data, u16 slaveType, u8 flags);
    virtual Thing_Base* Create(Thing_Base* owner, void* data);
#endif
    virtual void OnProcessAdded(Process_Base* process);
    virtual void OnProcessRemoved(Process_Base* process);
};

class Script_Slave
{
public:
    u8 m_type;
    u8 m_1;
    u8 pad2[PMR_VIEW_SIZE(2, 0x6)];
    void* m_pData;
    u8 pad8[PMR_VIEW_SIZE(0x10 - 0x8, 0xC)];
    Vector m_offset;
    u8 pad20[PMR_VIEW_SIZE(0x40 - 0x20, 0x20)];
};
class Script_SlaveTrack { public: u32 m_count; Script_Slave* m_pSlaves; u32 m_8; };
class Script_Slave_ARRAY { public: u32 m_count; Script_Slave* m_data; u32 m_8; };
class Script_ActorDOMSelection { public: u32 m_includeCount; u32* m_include; u32 m_excludeCount; u32* m_exclude; };

class ThingTarget
{
public:
    u8 m_found;
    u8 pad1[PMR_VIEW_SIZE(3, 0x7)];
    Script_TargetSelection* m_pSelection;
    Thing_Base* m_pThing;
    Vector* m_pPos;
    float m_angle;
    float m_value;
};

class ThingTargetData
{
public:
    Thing_Base* m_pThing;
    Vector* m_pPos;
    float m_rangeOffset;
    float m_lead;
    u8 m_10;
    u8 pad11[3];
    Thing_Base* m_pIgnore;
};
class Script_TargetType { public: int m_type; u32* m_pRef; };   // 1 position, 2 players, 3 navpoints, 4 thing type
class Script_TargetSelection
{
public:
    u32 m_count;
    Script_TargetType* m_pTypes;
    float m_minRange;
    float m_maxRange;
    float m_angle;
    float m_angleRange;
    u8 m_18;
    u8 m_19;
    u8 m_cone;
    u8 m_side;
    u8 m_mode;
    u8 m_relation;
    u8 m_teamMode;
    u8 m_team;
    u8 pad20[2];
    u8 m_selectMode;
    u8 m_selectPercent;
};

class NavPoint { public: u8 pad0[0x20]; Vector m_pos; u8 pad30[PMR_VIEW_SIZE(0x44 - 0x30, 0x28)]; float m_radius; u8 m_flags; };
class Script_TileGroupNum_ARRAY;
class NavPoints_Process
{
public:
    int FindIndexOfNearestNavPoint(Vector* pos, int hint, char a, float maxDist, Script_TileGroupNum_ARRAY* groups);
    NavPoint* FindPath(int from, int to);
    short FillPointerArrayPath(NavPoint* head, NavPoint** out, u32 max);
    NavPoint* GetNavPoint(int index);
    u8 pad0[PMR_NAVPROC_BITMASK];
    u32 m_domMask;
};
class ThingNavPath
{
public:
    NavPoint* m_nodes[28];
    short m_cur;
    short m_last;
    float m_74;
    int m_goal;
    int m_start;
};

class Player_Base
{
public:
#if defined(_MSC_VER)
    virtual void v0();
#else
    virtual ~Player_Base();
#endif
    virtual void v1(); virtual void v2(); virtual void v3();
    virtual __w64 int IsActive();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 0x4, 0x30)];
    Player_Base* m_pNext;
    u8 pad20[PMR_VIEW_SIZE(0x44 - 0x20, 0x28)];
    Thing_Base* m_pThing;
};

struct DOMEntryData { u32 m_mask; Thing_Base* m_pThing; Vector* m_pVelocity; };
class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius);
    virtual void MoveObject(u32 id, const Vector* pos);
    virtual void SetRadius(u32 id, float radius);
    virtual void FreeObject(u32 id);
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max);
    virtual void v16(); virtual void v17();
    virtual u32 GetObjectsFrustum(u32 mask, DOMEntryData* out, u32 max);
    int RegisterNewType();
};
class Collisions_Process
{
public:
    void CollisionPairCache_Clear();
    void CollisionTriCache_Clear();
    bool IsTargetInLineOfSight(Vector* from, Vector* to, u8 useFilter, u32 mask);
};
class World_Process { public: u8 pad0[PMR_WORLD_DOMMASK]; u32 m_domMask; };
#include "pmr/SoundManager.h"
#if defined(__LP64__) || defined(_WIN64)
#include "pmr/PackOwnership.h"
#endif

void MatrixCache_Init();
bool Timer_Interrupt300();
void Dprintf(const char* fmt, ...);

static inline bool TM_IsReleased(const Thing_Base* t) { return (t->m_thingFlags & 1) != 0; }
static inline bool TM_TestFlag(const Thing_Base* t, int bit) { return ((t->m_thingFlags >> bit) & 1) != 0; }

static inline float TM_Dot(const Vector& a, const Vector* b) { return DotProduct(a, *b); }
static inline NavPoints_Process* TM_NavPoints(ThingManager_Process* tm) { return tm->m_pNavPoints; }
static inline u8 TM_FlagByte3(const Thing_Base* t) { return ((const u8*)&t->m_thingFlags)[3]; }
static __forceinline Thing_Base* TM_GetRoot(Thing_Base* t)
{
    Thing_Base* r = 0;
    if (t->m_pParent)
    {
        r = t->m_pParent;
        while (r->m_pParent)
            r = r->m_pParent;
    }
    return r;
}

// FUNCTION: PMR 0x0043F590 // PSP: ThingManager_Process::Destroy()
void ThingManager_Process::Destroy()
{
    if (m_pSharedSlaveHolders) {
        sbi::Memory::Deallocate(m_pSharedSlaveHolders);
        m_pSharedSlaveHolders = 0;
    }
    if (m_pThingTypes) {
        sbi::Memory::Deallocate(m_pThingTypes);
        m_pThingTypes = 0;
    }
}

// FUNCTION: PMR 0x0043F5D0 // PSP: ThingManager_Process::Render(ProcessManager*)
void ThingManager_Process::Render(ProcessManager* mgr)
{
    if (!m_pDynamicObjectManager)
        return;
    u32 mask = 0;
    for (u32 i = 0; i < m_numThingTypes; i++)
    {
        if (!m_pThingTypes[i].m_pSource || m_pThingTypes[i].m_pSource->IsThingTypeRenderable())
            mask |= m_pThingTypes[i].m_domMask;
    }
    if (mask > 0)
    {
        DOMEntryData entries[0x400];
        u32 n = m_pDynamicObjectManager->GetObjectsFrustum(mask, entries, 0x400);
        for (u32 i = 0; i < n; i++)
        {
            Thing_Base* t = entries[i].m_pThing;
            if (t && !(t->m_thingFlags & 0xD) && t->Draw())
            {
                m_pDrawThing = t;
                t->DrawSlaves();
            }
        }
    }
}

// FUNCTION: PMR 0x0043F6A0 // PSP: ThingManager_Process::GetThingTypeData(unsigned int) const
ThingTypeData* ThingManager_Process::GetThingTypeData(u32 type) const
{
    ThingTypeData* found = 0;
    for (u32 i = 0; i < m_numThingTypes; i++) {
        if (found)
            break;
        if (m_pThingTypes[i].m_type == type)
            found = &m_pThingTypes[i];
    }
    return found;
}

// FUNCTION: PMR 0x0043F6F0 // PSP: ThingManager_Process::InitThingType(unsigned int)
void ThingManager_Process::InitThingType(u32 type)
{
    u16 i;
    for (i = 0; i < m_numThingTypes; i++)
        if (m_pThingTypes[i].m_type == type)
            break;
    if (i < m_numThingTypes) {
        m_pThingTypes[i].m_freeList.Init();
        for (u16 k = 0; k < m_pThingTypes[i].m_thingCount; k++) {
            Thing_Base* t = (Thing_Base*)(m_pThingTypes[i].m_pThings + m_pThingTypes[i].m_thingSize * k);
            t->Create(m_pEngineProcesses, &m_pThingTypes[i]);
            m_pThingTypes[i].m_freeList.Append(t);
        }
    }
}

// FUNCTION: PMR 0x0043F7A0 // PSP: ThingManager_Process::RegisterThingType(ThingTypeData*)
bool ThingManager_Process::RegisterThingType(ThingTypeData* data)
{
    bool ok = false;
    if (m_pThingTypes && m_numThingTypes < m_maxThingTypes) {
        m_pThingTypes[m_numThingTypes] = *data;
        ok = true;
        m_numThingTypes++;
    }
    return ok;
}

// FUNCTION: PMR 0x0043F7F0 // PSP: ThingManager_Process::GetThingByIndex(unsigned int, unsigned int)
Thing_Base* ThingManager_Process::GetThingByIndex(u32 type, u32 index)
{
    Thing_Base* t = 0;
    if (type < m_numThingTypes && index < m_pThingTypes[type].m_thingCount)
        t = (Thing_Base*)(m_pThingTypes[type].m_pThings + m_pThingTypes[type].m_thingSize * index);
    return t;
}

// FUNCTION: PMR 0x0043F840 // PSP: ThingManager_Process::CreateThing(Thing_Base*, unsigned int, void*)
Thing_Base* ThingManager_Process::CreateThing(Thing_Base* owner, u32 type, void* data)
{
    ThingTypeData* t = GetThingTypeData(type);
    if (t)
        return t->m_pSource->Create(owner, data);
    return 0;
}

#pragma auto_inline(off)
// FUNCTION: PMR 0x0043F870 // PSP: ThingManager_Process::CreateSlave(Thing_Base*, Thing_Base*, ThingList*, unsigned int, void*, unsigned short, unsigned char)
Thing_Base* ThingManager_Process::CreateSlave(Thing_Base* owner, Thing_Base* master, ThingList* list, u32 type, void* data,
                                              u16 slaveType, u8 flags)
{
    ThingTypeData* t = GetThingTypeData(type);
    if (t)
        return t->m_pSource->Create(owner, master, list, data, slaveType, flags);
    return 0;
}

// FUNCTION: PMR 0x0043F8B0 // PSP: ThingManager_Process::SharedSlaveHolder_Release()
void ThingManager_Process::SharedSlaveHolder_Release()
{
    for (u32 i = 0; i < m_numSharedSlaveHolders; i++) {
        if (m_pSharedSlaveHolders[i].m_pSlaveTrack) {
            for (u32 j = 0; j < m_pSharedSlaveHolders[i].m_pSlaveTrack->m_count; j++)
                m_pSharedSlaveHolders[i].m_pSlaveTrack->m_pSlaves[j].m_1 = 0;
            m_pSharedSlaveHolders[i].m_pSlaveTrack->m_8 = 0;
            m_pSharedSlaveHolders[i].m_slaves.ReleaseAll();
            m_pSharedSlaveHolders[i].m_slaves.RemoveReleasedThings();
            m_pSharedSlaveHolders[i].m_pSlaveTrack = 0;
        }
    }
}

// FUNCTION: PMR 0x0043F950 // PSP: ThingManager_Process::SharedSlaveHolder_Get(Script_SlaveTrack*)
u32 ThingManager_Process::SharedSlaveHolder_Get(Script_SlaveTrack* track)
{
    u32 n = m_numSharedSlaveHolders;
    u32 i;
    for (i = 0; i < n; i++)
        if (m_pSharedSlaveHolders[i].m_pSlaveTrack == track)
            return i;
    for (i = 0; i < n; i++) {
        if (m_pSharedSlaveHolders[i].m_pSlaveTrack == 0) {
            m_pSharedSlaveHolders[i].m_pSlaveTrack = track;
            m_pSharedSlaveHolders[i].m_slaves.InitAllSlavesNow(this, 0, 0, (Script_Slave_ARRAY*)track, 0xFF);
            return i;
        }
    }
    return n;
}

// Moves the slaves of every shared slave track.
#pragma auto_inline(on)

// FUNCTION: PMR 0x0043F9E0 // PSP: ThingManager_Process::SharedSlaveHolder_Heartbeat()
void ThingManager_Process::SharedSlaveHolder_Heartbeat()
{
    for (u32 i = 0; i < m_numSharedSlaveHolders; i++) {
        if (m_pSharedSlaveHolders[i].m_pSlaveTrack) {
            Thing_Base* t = m_pSharedSlaveHolders[i].m_slaves.m_pLast;
            while (t) {
                Thing_Base* next = t->m_pPrev;
                t->PreMove(m_paused);
                t->Move(m_paused);
                if (Timer_Interrupt300())
                    t->m_rotation.Normalize();
                t = next;
            }
        }
    }
}

static inline void TM_Transform(Vector* dst, const Vector& v, const Matrix* m) { dst->Transform(v, *m); }

// FUNCTION: PMR 0x0043FA70 // PSP: ThingManager_Process::SharedSlaveHolder_DrawSharedSlaves(Thing_Base*, Script_Slave_ARRAY*)
void ThingManager_Process::SharedSlaveHolder_DrawSharedSlaves(Thing_Base* master, Script_Slave_ARRAY* slaves)
{
    for (u32 i = 0; i < slaves->m_count; i++) {
        const Script_Slave* s = &slaves->m_data[i];
        if (s->m_type == 10) {
            Script_SlaveTrack* track = (Script_SlaveTrack*)s->m_pData;
            Thing_Base* t = m_pSharedSlaveHolders[track->m_pSlaves->m_1].m_slaves.m_pLast;
            if (track->m_8 && t) {
                for (; t; t = t->m_pPrev) {
                    Quaternion rot;
                    rot = t->m_rotation;
                    Vector pos;
                    pos = *(Vector*)t->GetMatrix()->m[3];
                    t->m_rotation.Multiply(master->m_rotation, rot);
                    TM_Transform((Vector*)t->GetMatrix()->m[3], pos, master->GetMatrix());
                    t->Draw();
                    t->m_rotation = rot;
                    *(Vector*)t->GetMatrix()->m[3] = pos;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x0043FB90 // PSP: ThingManager_Process::PurgeInactiveFromActiveList()
void ThingManager_Process::PurgeInactiveFromActiveList()
{
    m_activeList.RemoveReleasedThings();
}

// FUNCTION: PMR 0x0043FBA0 // PSP: ThingManager_Process::CollisionInfoCache_Clear()
void ThingManager_Process::CollisionInfoCache_Clear()
{
    memset(m_collisionInfoCache, 0, sizeof(m_collisionInfoCache));
}

// FUNCTION: PMR 0x0043FBC0 // PSP: ThingManager_Process::CollisionInfoCache_Set(Thing_Base*, Thing_Base*)
void ThingManager_Process::CollisionInfoCache_Set(Thing_Base* a, Thing_Base* b)
{
    for (u32 i = 0; i < 8; i++)
    {
        if (!m_collisionInfoCache[i].m_a.Get())
        {
            m_collisionInfoCache[i].m_a.m_pThing = a;
            m_collisionInfoCache[i].m_b.m_pThing = b;
            return;
        }
    }
    Dprintf("out of Collision Info slots\n");
}

// FUNCTION: PMR 0x0043FC10 // PSP: ThingManager_Process::CollisionInfoCache_Get(Thing_Base*, Thing_Base*)
int ThingManager_Process::CollisionInfoCache_Get(Thing_Base* a, Thing_Base* b)
{
    for (u32 i = 0; i < 8; i++)
    {
        if (m_collisionInfoCache[i].m_a.Get() == a && m_collisionInfoCache[i].m_b.Get() == b)
            return 1;
        if (m_collisionInfoCache[i].m_b.Get() == a && m_collisionInfoCache[i].m_a.Get() == b)
            return 1;
    }
    return 0;
}

// FUNCTION: PMR 0x0043FC90 // PSP: ThingManager_Process::AddToDOM(Thing_Base*)
void ThingManager_Process::AddToDOM(Thing_Base* thing)
{
    if (m_pDynamicObjectManager) {
        Vector* vel = 0;
        if (thing->AccountForVelocityInDOM() == true)
            vel = thing->GetVelocity();
        u32 mask = thing->m_pThingTypeData->m_domMask;
        if (mask) {
            DynamicObjectManager_Process* dom = m_pDynamicObjectManager;
            thing->m_domId = dom->AddObjectRadius(mask, thing, vel, (Vector*)thing->GetMatrix()->m[3], thing->GetRadius());
        }
    }
}

#pragma auto_inline(off)
// FUNCTION: PMR 0x0043FD10 // PSP: ThingManager_Process::VerifyTargetSelection(ThingTargetData*, ThingTarget*, unsigned char, unsigned char, Vector*, Thing_Base*, float, float)
bool ThingManager_Process::VerifyTargetSelection(ThingTargetData* data, ThingTarget* target, u8 mode, u8 percent,
                                                 Vector* pos, Thing_Base* thing, float value, float angle)
{
    bool ok = false;
    if (target->m_found) {
        Thing_Base* prev = target->m_pThing;
        switch (mode) {
        case 0:
            ok = value < target->m_value;
            break;
        case 1:
            ok = value > target->m_value;
            break;
        case 2:
            ok = RandomAdd(0.0f, 100.0f) < 25.0f;
            break;
        case 3:
            ok = fabs(angle) < fabs(target->m_angle);
            break;
        case 4: {
            int ph;
            if (thing && thing->GetHitPoints() * 100 / thing->GetMaxHitPoints() <= percent)
                ok = !prev || (ph = prev->GetHitPoints(), thing->GetHitPoints() < ph);
            break;
        }
        case 5: {
            int ph;
            if (thing && thing->GetHitPoints() * 100 / thing->GetMaxHitPoints() >= percent)
                ok = !prev || (ph = prev->GetHitPoints(), thing->GetHitPoints() > ph);
            break;
        }
        case 6:
        case 7:
            if (prev && thing) {
                float d, d2;
                if (!percent) {
                    d = prev->GetVelocity()->MagnitudeSquared();
                    d2 = thing->GetVelocity()->MagnitudeSquared();
                } else {
                    Vector t;
                    t.Add(*thing->GetVelocity(), *prev->GetVelocity());
                    d = t.MagnitudeSquared();
                    t.Add(*thing->GetVelocity(), *thing->GetVelocity());
                    d2 = t.MagnitudeSquared();
                }
                if (mode == 6)
                    ok = d2 < d;
                else
                    ok = d2 > d;
            }
            break;
        }
    } else {
        ok = true;
    }
    if (ok) {
        target->m_found = 1;
        target->m_angle = angle;
        target->m_value = value;
        target->m_pPos = pos;
        target->m_pThing = 0;
        if (thing)
            target->m_pThing = thing;
    }
    return ok;
}
#pragma auto_inline(on)

// FUNCTION: PMR 0x0043FF70 // PSP: ThingManager_Process::SaveProcess()
bool ThingManager_Process::SaveProcess()
{
    return true;
}

// FUNCTION: PMR 0x0043FF80 // PSP: ThingManager_Process::RestoreProcess()
bool ThingManager_Process::RestoreProcess()
{
    return true;
}

// FUNCTION: PMR 0x0043FF90 // PSP: ThingManager_Process::Shutdown(ProcessManager*)
bool ThingManager_Process::Shutdown(ProcessManager* mgr)
{
    SharedSlaveHolder_Release();
    m_releasing = 1;
    m_activeList.ReleaseAndRemoveAll();
    m_activeList.ReleaseAndRemoveAll();
    m_releasing = 0;
    MatrixCache_Init();
    for (u32 i = 0; i < m_numThingTypes; i++)
        InitThingType(m_pThingTypes[i].m_type);
    m_pDrawThing = 0;
    m_convexHulls.Init();
    m_oBoxes.Init();
    return true;
}

// FUNCTION: PMR 0x00440020 // PSP: ThingManager_Process::Startup(ProcessManager*)
bool ThingManager_Process::Startup(ProcessManager* mgr)
{
    if (m_pCollisions) {
        m_pCollisions->CollisionPairCache_Clear();
        m_pCollisions->CollisionTriCache_Clear();
    }
    return true;
}

// FUNCTION: PMR 0x00440050 // PSP: ThingManager_Process::GetDOMMaskDefault(unsigned int)
u32 ThingManager_Process::GetDOMMaskDefault(u32 flags)
{
    u32 mask = 0;
    for (u32 i = 0; i < m_numThingTypes; i++) {
        if (m_pThingTypes[i].m_flags & flags)
            mask |= m_pThingTypes[i].m_domMask;
    }
    if (flags & 3)
        mask |= m_pWorld->m_domMask;
    return mask;
}

// FUNCTION: PMR 0x004400A0 // PSP: ThingManager_Process::GetObjectsWithinRadius(const Vector&, float, ThingTypeData*, DOMEntryData*, unsigned int)
u32 ThingManager_Process::GetObjectsWithinRadius(const Vector& pos, float radius, ThingTypeData* type, DOMEntryData* out, u32 max)
{
    u32 n = 0;
    if (type)
    {
        for (u32 i = 0; i < type->m_thingCount; i++)
        {
            Thing_Base* t = (Thing_Base*)(type->m_pThings + type->m_thingSize * i);
            float d = ((Vector*)t->GetMatrix()->m[3])->DistanceSquared(pos);
            if (d < (t->GetRadius() + radius) * (t->GetRadius() + radius))
            {
                out[n].m_pThing = 0;
                out[n].m_pVelocity = t->GetVelocity();
                out[n].m_mask = type->m_domMask;
                out[n].m_pThing = t;
                n++;
            }
        }
    }
    return n;
}

// FUNCTION: PMR 0x00440160 // PSP: ThingManager_Process::ThingManager_Process()
ThingManager_Process::ThingManager_Process() : Process_Base(0x128ABB0F, "ThingManager")
{
    m_pSharedSlaveHolders = 0;
    m_pThingTypes = 0;
    m_pSlaveOwner = 0;
    m_paused = 0;
}

// FUNCTION: PMR 0x00440210 // PSP: ThingManager_Process::~ThingManager_Process()
ThingManager_Process::~ThingManager_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x004402C0 // PSP: ThingManager_Process::Create(EngineProcesses*, unsigned short, unsigned short)
bool ThingManager_Process::Create(EngineProcesses* processes, u16 numThingTypes, u16 numSharedSlaveHolders)
{
    Destroy();
    m_domTypesRegistered = 0;
    m_pEngineProcesses = processes;
    u16 n = numThingTypes + 1;
    m_pSharedSlaveHolders = (SharedSlaveHolder*)sbi::Memory::Allocate(numSharedSlaveHolders * sizeof(SharedSlaveHolder), __FILE__, 0x87, 0x20);
    u32 typeCount = n;
    m_pThingTypes = (ThingTypeData*)sbi::Memory::Allocate(typeCount * sizeof(ThingTypeData), __FILE__, 0x88, 0x20);
    if (!m_pSharedSlaveHolders || !m_pThingTypes)
        return false;
    m_convexHulls.Create(8);
    m_oBoxes.Create(0x200);
    m_maxThingTypes = n;

    m_numSharedSlaveHolders = numSharedSlaveHolders;
    m_numThingTypes = 0;
    m_pDynamicObjectManager = 0;
    m_pPlayers = 0;
    short i;
    for (i = 0; i < (int)numSharedSlaveHolders; i++) {
        m_pSharedSlaveHolders[i].m_pSlaveTrack = 0;
        m_pSharedSlaveHolders[i].m_slaves.Init();
    }
    for (i = 0; i < (int)typeCount; i++)
        m_pThingTypes[i].m_freeList.Init();
    m_34 = 1.0f;
    m_4c = 0;
    m_54 = 0;
    m_58 = 1.0f;
    m_5c = 0;
    m_60 = 1.0f;
    m_7c = 0;
    m_6c = 0;
    m_70 = 0;
    m_74 = 0;
    m_78 = 1.0f;
    m_41 = 0;
    m_98 = 0;
    m_42 = 0;
    m_94 = 0;
    m_9c = 0;
    m_9b = 0;
    m_a0 = 0;
    m_a4 = 0;
    m_a8 = 0;
    m_ac = 0;
    m_30 = 0x7FFFFFFF;
    m_38 = 0.6f;
    m_50 = 70.0f;
    m_99 = 1;
    return true;
}

// FUNCTION: PMR 0x004404A0 // PSP: ThingManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void ThingManager_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_pProcessManager = mgr;
        m_pDynamicObjectManager = (DynamicObjectManager_Process*)mgr->GetProcess(0x128B2EBC);
        m_pPlayers = (Players_Process*)mgr->GetProcess(0x128ABB0E);
        m_pCollisions = (Collisions_Process*)mgr->GetProcess(0x129936DD);
        m_pViewManager = (ViewManager_Process*)mgr->GetProcess(0x128AB965);
        m_pThingLights = (ThingLights_Process*)mgr->GetProcess(0x128BA4B0);
        m_pNavPoints = (NavPoints_Process*)mgr->GetProcess(0x128BA3DA);
        m_pParticles = (Particles_Process*)mgr->GetProcess(0x128AB90A);
        m_pMotions = (Motions_Process*)mgr->GetProcess(0x128C65F0);
        m_pTriggers = (Triggers_Process*)mgr->GetProcess(0x128C3ECC);
        m_pLensFlare = (LensFlare_Process*)mgr->GetProcess(0x128AB8F4);
        m_pLights = (Lights_Process*)mgr->GetProcess(0x128AB8F9);
        m_pBulletHoles = (BulletHoles_Process*)mgr->GetProcess(0x128AB8F1);
        m_pWorld = (World_Process*)mgr->GetProcess(0x128C8D77);
        m_pVolumes = (Volumes_Process*)mgr->GetProcess(0x128B7E56);
        m_pSoundManager = static_cast<SoundManager_Process*>(mgr->GetProcess(0x128AB8F6));
        m_pForceFeedback = (ForceFeedback_Process*)mgr->GetProcess(0x128AB8F3);
        m_pTiles = (Tiles_Process*)mgr->GetProcess(0x128C19D9);
        m_pFlashes = (Flashes_Process*)mgr->GetProcess(0x128AB8F7);
        m_pGameSettings = (GameSettings_Process*)mgr->GetProcess(0x17E8EF0B);
        m_pTrails = (Trails_Process*)mgr->GetProcess(0x128B5550);
        m_pDrawThing = 0;
        m_releasing = 0;
        m_convexHulls.Init();
        m_oBoxes.Init();
        if (m_pCollisions) {
            m_pCollisions->CollisionPairCache_Clear();
            m_pCollisions->CollisionTriCache_Clear();
        }
        MatrixCache_Init();
        for (u32 i = 0; i < m_numThingTypes; i++) {
            InitThingType(m_pThingTypes[i].m_type);
            if (m_pDynamicObjectManager && m_pThingTypes[i].m_domMask && !m_domTypesRegistered)
                m_pThingTypes[i].m_domMask = m_pDynamicObjectManager->RegisterNewType();
        }
        if (m_pDynamicObjectManager)
            m_domTypesRegistered = 1;
        m_active = 1;
    } else {
        switch (p->m_id) {
        case 0x128B2EBC:
            m_pDynamicObjectManager = (DynamicObjectManager_Process*)p;
            for (u32 i = 0; i < m_numThingTypes; i++) {
                if (m_pThingTypes[i].m_domMask && !m_domTypesRegistered)
                    m_pThingTypes[i].m_domMask = m_pDynamicObjectManager->RegisterNewType();
            }
            m_domTypesRegistered = 1;
            break;
        case 0x128ABB0E: m_pPlayers = (Players_Process*)p; break;
        case 0x129936DD:
            m_pCollisions = (Collisions_Process*)p;
            m_pCollisions->CollisionPairCache_Clear();
            m_pCollisions->CollisionTriCache_Clear();
            break;
        case 0x128AB965: m_pViewManager = (ViewManager_Process*)p; break;
        case 0x128BA4B0: m_pThingLights = (ThingLights_Process*)p; break;
        case 0x128BA3DA: m_pNavPoints = (NavPoints_Process*)p; break;
        case 0x128AB90A: m_pParticles = (Particles_Process*)p; break;
        case 0x128C65F0: m_pMotions = (Motions_Process*)p; break;
        case 0x128C3ECC: m_pTriggers = (Triggers_Process*)p; break;
        case 0x128AB8F4: m_pLensFlare = (LensFlare_Process*)p; break;
        case 0x128AB8F9: m_pLights = (Lights_Process*)p; break;
        case 0x128AB8F1: m_pBulletHoles = (BulletHoles_Process*)p; break;
        case 0x128C8D77: m_pWorld = (World_Process*)p; break;
        case 0x128B7E56: m_pVolumes = (Volumes_Process*)p; break;
        case 0x128AB8F6: m_pSoundManager = static_cast<SoundManager_Process*>(p); break;
        case 0x128AB8F3: m_pForceFeedback = (ForceFeedback_Process*)p; break;
        case 0x128C19D9: m_pTiles = (Tiles_Process*)p; break;
        case 0x128AB8F7: m_pFlashes = (Flashes_Process*)p; break;
        case 0x17E8EF0B: m_pGameSettings = (GameSettings_Process*)p; break;
        case 0x128B5550: m_pTrails = (Trails_Process*)p; break;
        }
    }
    for (int i = 0; i < m_numThingTypes; i++)
        m_pThingTypes[i].m_pSource->OnProcessAdded(p);
}

// FUNCTION: PMR 0x00440910 // PSP: ThingManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void ThingManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        SharedSlaveHolder_Release();
        m_releasing = 1;
        m_activeList.ReleaseAndRemoveAll();
        m_activeList.ReleaseAndRemoveAll();
        m_releasing = 0;
        m_pProcessManager = 0;
        m_pDynamicObjectManager = 0;
        m_pPlayers = 0;
        m_pViewManager = 0;
        m_pThingLights = 0;
        m_pNavPoints = 0;
        m_pParticles = 0;
        m_pMotions = 0;
        m_pTriggers = 0;
        m_pLensFlare = 0;
        m_pLights = 0;
        m_pBulletHoles = 0;
        m_pWorld = 0;
        m_pVolumes = 0;
        m_pSoundManager = 0;
        m_pForceFeedback = 0;
        m_pTiles = 0;
        m_pFlashes = 0;
        m_pGameSettings = 0;
        m_pTrails = 0;
        m_active = 0;
        m_pCollisions = 0;
    } else {
        switch (p->m_id) {
        case 0x128B2EBC: m_pDynamicObjectManager = 0; break;
        case 0x128ABB0E: m_pPlayers = 0; break;
        case 0x129936DD: m_pCollisions = 0; break;
        case 0x128AB965: m_pViewManager = 0; break;
        case 0x128BA4B0: m_pThingLights = 0; break;
        case 0x128BA3DA: m_pNavPoints = 0; break;
        case 0x128AB90A: m_pParticles = 0; break;
        case 0x128C65F0: m_pMotions = 0; break;
        case 0x128C3ECC: m_pTriggers = 0; break;
        case 0x128AB8F4: m_pLensFlare = 0; break;
        case 0x128AB8F9: m_pLights = 0; break;
        case 0x128AB8F1: m_pBulletHoles = 0; break;
        case 0x128C8D77: m_pWorld = 0; break;
        case 0x128B7E56: m_pVolumes = 0; break;
        case 0x128AB8F6: m_pSoundManager = 0; break;
        case 0x128AB8F3: m_pForceFeedback = 0; break;
        case 0x128C19D9: m_pTiles = 0; break;
        case 0x128AB8F7: m_pFlashes = 0; break;
        case 0x17E8EF0B: m_pGameSettings = 0; break;
        case 0x128B5550: m_pTrails = 0; break;
        }
    }
    for (int i = 0; i < m_numThingTypes; i++)
        m_pThingTypes[i].m_pSource->OnProcessRemoved(p);
}

// FUNCTION: PMR 0x00440B90 // PSP: ThingManager_Process::GetActiveThingsOfType(unsigned int, Thing_Base**, unsigned int)
u32 ThingManager_Process::GetActiveThingsOfType(u32 type, Thing_Base** out, u32 max)
{
    u32 n = 0;
    u32 i;
    for (i = 0; i < m_numThingTypes; i++) {
        if (m_pThingTypes[i].m_type == type)
            break;
    }
    if (i < m_numThingTypes) {
        for (u32 j = 0; j < m_pThingTypes[i].m_thingCount && n < max; j++) {
            Thing_Base* t = GetThingByIndex(i, j);
            if (t && (t->m_thingFlags & 3) == 0)
                out[n++] = t;
        }
    }
    return n;
}

// A data range was unloaded: every live thing drops its references into [begin, end), and the shared slave tracks
// inside the range are released.
#if defined(_WIN64)
void ThingManager_Process::InvalidateRange(long long begin, long long end)
#else
// FUNCTION: PMR 0x00440C40 // PSP: ThingManager_Process::InvalidateRange(long, long)
void ThingManager_Process::InvalidateRange(long begin, long end)
#endif
{
    if (m_activeList.m_pLast) {
        for (u16 t = 0; t < m_numThingTypes; t++) {
            for (u16 k = 0; k < m_pThingTypes[t].m_thingCount; k++) {
                Thing_Base* th = GetThingByIndex(t, k);
                if (th && !TM_TestFlag(th, 1))

                    th->InvalidateRange(begin, end);
            }
        }
        m_activeList.RemoveReleasedThings();
    }
    for (u32 i = 0; i < m_numSharedSlaveHolders; i++) {
        Script_SlaveTrack* p = m_pSharedSlaveHolders[i].m_pSlaveTrack;
#if defined(__LP64__) || defined(_WIN64)
        if (p && DataPack_RangeHas64(begin, end, p)) {
#else
        if (p && (long)p >= begin && (long)p < end) {
#endif
            for (u32 j = 0; j < m_pSharedSlaveHolders[i].m_pSlaveTrack->m_count; j++)
                m_pSharedSlaveHolders[i].m_pSlaveTrack->m_pSlaves[j].m_1 = 0;
            m_pSharedSlaveHolders[i].m_pSlaveTrack->m_8 = 0;
            m_pSharedSlaveHolders[i].m_slaves.ReleaseAll();
            m_pSharedSlaveHolders[i].m_slaves.RemoveReleasedThings();
            m_pSharedSlaveHolders[i].m_pSlaveTrack = 0;
        }
    }
}

// FUNCTION: PMR 0x00440DB0 // PSP: ThingManager_Process::MoveThings()
void ThingManager_Process::MoveThings()
{
    if (!m_paused) {
        u32 n = 0;
        u32 mask = m_pWorld->m_domMask;
        for (u32 i = 0; i < m_numThingTypes; i++) {
            if (!m_pThingTypes[i].m_pSource || m_pThingTypes[i].m_pSource->IsThingTypeIncludedInMoveThings())
                mask |= m_pThingTypes[i].m_domMask;
        }
        memset(m_collisionInfoCache, 0, sizeof(m_collisionInfoCache));
        Thing_Base* list[512];
        Thing_Base* t;
        for (t = m_activeList.m_pLast; t; t = t->m_pPrev) {
            if (!TM_IsReleased(t)) {
                if (!(t->m_thingFlags & 0x30))
                    t->PreMove(m_paused);
                t->m_thingFlags &= ~0x380;
                if (TM_TestFlag(t, 10) && !TM_TestFlag(t, 4)) {
                    list[n++] = t;
                    if (!(t->m_thingFlags & 0x1010))
                        t->DOM_DynamicMove();
                }
            }
        }
        char first = 1;
        bool done;
        do {
            done = true;
            for (u32 i = 0; i < n; i++)
                if (!list[i]->DynamicMove(g_fDeltaTimeSec, mask, first))
                    done = false;
            first = 0;
        } while (!done);
        for (t = m_activeList.m_pLast; t; t = t->m_pPrev) {
            if (!TM_IsReleased(t)) {
                if (!TM_TestFlag(t, 4))
                    t->DOM_RotationalMove();
                t->Move(m_paused);
                if (!TM_TestFlag(t, 4))
                    t->DOM_StaticMove();
                t->MoveSlaves();
            }
        }
        SharedSlaveHolder_Heartbeat();
    } else {
        for (Thing_Base* t = m_activeList.m_pLast; t; t = t->m_pPrev) {
            if (!(t->m_thingFlags & 0x11)) {
                if (!TM_TestFlag(t, 5))
                    t->PreMove(m_paused);
                t->Move(m_paused);
            }
        }
    }
    m_activeList.RemoveReleasedThings();
}

// FUNCTION: PMR 0x00440FC0 // PSP: ThingManager_Process::VerifyTargetRangeAndAngle(ThingTargetData*, Vector*, Matrix*, Script_TargetSelection*, float*, float*)
bool ThingManager_Process::VerifyTargetRangeAndAngle(ThingTargetData* data, Vector* pos, Matrix* m, Script_TargetSelection* sel,
                                                     float* dist, float* angle)
{
    Thing_Base* obj = data->m_pThing;
    bool r = 0;
    if (!obj)
        goto done;
    {
        Vector v;
        v.Sub(*(Vector*)obj->GetMatrix()->m[3], *pos);
        float l = v.MagnitudeSquared();
        *dist = l;
        if (data->m_rangeOffset > 0.0f) {
            *dist = l - data->m_rangeOffset * data->m_rangeOffset;
            if (*dist < 0.0f)
                *dist = 0.0f;
        } else if (data->m_rangeOffset < 0.0f) {
            *dist = data->m_rangeOffset * data->m_rangeOffset + l;
        }
        if (sel) {
            if (!(sel->m_maxRange < 0.0f)) {
                if (!(*dist >= sel->m_minRange * sel->m_minRange))
                    goto done;
                if (!(*dist <= sel->m_maxRange * sel->m_maxRange))
                    goto done;
            }
            if (m && sel->m_side) {
                switch (sel->m_side) {
                case 1:
                    if (!(DotProduct(v, *(Vector*)m->m[2]) <= 0.0f))
                        goto done;
                    break;
                case 2:
                    if (DotProduct(v, *(Vector*)m->m[2]) > 0.0f)
                        break;
                    goto done;
                    break;
                default:
                    goto done;
                }
            }
        }
        v.Sub(*pos, *(Vector*)obj->GetMatrix()->m[3]);
        if (v == Vector_Base::m_zero)
            v.x = 0.001f;
        Vector dir;
        dir = v;
        if (data->m_10) {
            Vector u;
            u = v;
            if (v.MagnitudeSquared() > 0.0f)
                v.Normalize();
            float d = TM_Dot(*(Vector*)obj->GetMatrix()->m[1], &u);
            if (d > 0.5f)
                v.y -= 500.0f;
            else if (d < -0.5f)
                v.y += 500.0f;
        }
        v.Flatten(*(Vector*)obj->GetMatrix()->m[1]);
        if (v == Vector_Base::m_zero)
            v.x = 0.001f;
        v.Normalize();
        float c = TM_Dot(*(Vector*)obj->GetMatrix()->m[2], &v);
        if (c > 1.0f)
            c = 1.0f;
        else if (c < -1.0f)
            c = -1.0f;
        *angle = SafeAcos(c) * 57.295776f;
        Vector n;
        n.Cross(*(Vector*)obj->GetMatrix()->m[2], v);
        if (n.Distance(*(const Plane*)obj->GetMatrix()->m[1]) < 0.0f)
            *angle = -*angle;
        if (!sel || (sel->m_angleRange == 0.0f && sel->m_angle == 0.0f) || sel->m_angleRange == 180.0f) {
            r = 1;
        } else {
            float a = *angle;
            if (sel->m_cone) {
                a = sel->m_angle * 0.017453292f;
                dir.Normalize();
                if (TM_Dot(*(Vector*)obj->GetMatrix()->m[2], &dir) > cosf(a))
                    r = 1;
            } else {
                while (sel->m_angle > 180.0f)
                    sel->m_angle -= 360.0f;
                while (sel->m_angle < -180.0f)
                    sel->m_angle += 360.0f;
                a -= sel->m_angle;
                while (a > 180.0f)
                    a -= 360.0f;
                while (a < -180.0f)
                    a += 360.0f;
                if (a <= sel->m_angleRange && a >= -sel->m_angleRange)
                    r = 1;
            }
        }
    }
    if (sel && r && (sel->m_18 || (sel->m_count > 0 && sel->m_19))) {
        u32 mask = 0;
        Vector p;
        p = *(Vector*)obj->GetMatrix()->m[3];
        p.x += obj->GetMatrix()->m[1][0] * data->m_lead;
        p.y += obj->GetMatrix()->m[1][1] * data->m_lead;
        p.z += obj->GetMatrix()->m[1][2] * data->m_lead;
        if (sel->m_19 && sel->m_count > 0) {
            for (u32 i = 0; i < sel->m_count; i++) {
                if (sel->m_pTypes[i].m_type == 4)
                    mask |= GetThingTypeData(*sel->m_pTypes[i].m_pRef)->m_domMask;
            }
        }
        if (m_pCollisions)
            r = m_pCollisions->IsTargetInLineOfSight(&p, pos, sel->m_18, mask);
    }
done:
    return r;
}

class CVec4
{
public:
    float x, y, z, w;
    void Set(const CVec4& o);
    void Copy(const CVec4& o) { Set(o); }
    void Identity();
};

struct __declspec(align(16)) EvMsg
{
    CVec4& V10() { return m_v10; } CVec4& V20() { return m_v20; } CVec4& V30() { return m_v30; } CVec4& V40() { return m_v40; }
    u32 m_0;
    union { __w64 unsigned int m_4; u8 pad4[sizeof(void*) == 8 ? 8 : 0xC]; };
    union
    {
        CVec4 m_v10;
        struct { const CVec4* m_p10; __w64 unsigned int m_14; u8 m_18; u8 m_19; };
        struct { __w64 unsigned int m_10; };
    };
    union { PMR_VIEW_ALIGN16 CVec4 m_v20; u32 m_20; };
    PMR_VIEW_ALIGN16 CVec4 m_v30;
    union
    {
        PMR_VIEW_ALIGN16 CVec4 m_v40;
        struct { __w64 unsigned int m_40; u32 m_44; __w64 unsigned int m_48; u32 m_4c; };
        struct { u8 pad40[PMR_VIEW_SIZE(8, 0x10)]; u8 m_48b; };
    };
    __w64 unsigned int m_50;
    __w64 unsigned int m_54;
    u32 m_58;
    u32 m_5c;
    u32 m_60;
    u8 m_64;
    u8 pad65[7];
    u32 m_6c;
    char m_tail[0x10];
};

#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(EvMsg, m_v20) == 0x30 && __builtin_offsetof(EvMsg, m_v30) == 0x40 && __builtin_offsetof(EvMsg, m_v40) == 0x50
              && __builtin_offsetof(EvMsg, m_50) == 0x70 && __builtin_offsetof(EvMsg, m_p10) == 0x10 && __builtin_offsetof(EvMsg, m_19) == 0x21, "EvMsg natively");
#endif
struct EvPoint { u8 m_id; u8 pad1[0xF]; CVec4 m_pos; u8 Id() const { return m_id; } const CVec4& Pos() const { return m_pos; } };
struct EvPoints { u32 m_count; EvPoint* m_items; u32 Count() const { return m_count; } EvPoint& At(u32 i) { return m_items[i]; } };
struct EvFx { u32 m_0; };
struct EvDecal { u8 pad0[PMR_VIEW_SIZE(0x1A, 0x26)]; u8 m_1a; };
struct EvLight { u8 pad0[2]; u8 m_2; };
struct EvPair { u32 m_0; u32 m_4; };
struct EvTrig { u32 m_0; u8* m_4; u32 m_8; };
struct EvDef
{
    u8 m_type;
    u8 m_1;
    u8 m_2;
    u8 pad3;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
    u8 padc[PMR_VIEW_SIZE(4, 8)];
    CVec4 m_10;
    CVec4 m_20;
    __w64 unsigned int Data() const { return m_4; } u8 Sub() const { return m_2; } __w64 unsigned int Extra() const { return m_8; } const CVec4& V10() const { return m_10; } const CVec4& V20() const { return m_20; }
};
struct EvSource { u8 pad0[PMR_VIEW_SIZE(0x24, 0x48)]; __w64 unsigned int m_24; u8 pad28[PMR_VIEW_SIZE(0x34 - 0x28, 0x10)]; u32 m_34; };   // Thing_Base m_pMaster / m_team
class EvThing { public: u8 pad0[PMR_THING_FLAGS]; u32 m_30; bool Flag27() { return (m_30 >> 27) & 1; } };
class EvSound
{
public:
    virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0C(); virtual void V10();
    virtual void V14(); virtual void V18(); virtual void V1C(); virtual void V20(); PMR_THING_DTOR_SLOTS virtual void V24();
    virtual void V28(); virtual void V2C(); virtual void V30(); virtual void V34(); virtual void V38();
    virtual void V3C(); virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4C();
    virtual void V50(); virtual void V54(); virtual void V58(); virtual void V5C(); virtual void V60();
    virtual void V64(); virtual void V68(); virtual void V6C();
    virtual u32 GetId();
    u8 pad4[PMR_VIEW_SIZE(0x1C - 4, 0x38 - 8)];
    EvSound* m_next;
    u8 pad20[PMR_VIEW_SIZE(0x48 - 0x20, 0x74 - 0x40)];
    u16 m_48;
    void Release();
};
struct EvOwner { u8 pad0[PMR_VIEW_SIZE(4, 8)]; EvSound* m_sounds; };   // ThingList::m_pLast
#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(EvSound, m_next) == __builtin_offsetof(Thing_Base, m_pPrev) && __builtin_offsetof(EvSound, m_48) == __builtin_offsetof(Thing_Base, m_slaveType)
              && __builtin_offsetof(EvOwner, m_sounds) == __builtin_offsetof(ThingList, m_pLast), "EvSound / EvOwner natively");
#endif
struct EvSpawned { u8 pad0[PMR_WILDCARD_ALTBUTTONS]; u8 m_ef5; };   // (Thing_WildCard::m_altButtons)

template <class T, class U> inline void Put(T& d, U v) { d = (T)v; }
// FUNCTION: PMR 0x00441510 // PSP: ThingManager_Process::TriggerSlaves(Thing_Base*, Thing_Base*, ThingList*, Script_Slave*, Vector*, Quaternion*, const Vector*, unsigned char, Script_Skeleton_Node_And_Offset_ARRAY*)
void ThingManager_Process::TriggerSlaves(Thing_Base* master, Thing_Base* source, ThingList* list, Script_Slave* slave,
                                         Vector* offset, Quaternion* rotation, const Vector* position, u8 slaveType,
                                         Script_Skeleton_Node_And_Offset_ARRAY* nodes)
{
#define t ((EvThing*)master)
#define from ((EvSource*)source)
#define owner ((EvOwner*)list)
#define ev ((EvDef*)slave)
#define pos ((const CVec4*)offset)
#define rot ((const CVec4*)position)
#define tag slaveType
#define points ((EvPoints*)nodes)
    __w64 unsigned int id24 = 0;
    u32 id34 = 0;
    __w64 unsigned int player = (__w64 unsigned int)m_pSlaveOwner;
    u32 i;
    bool many;
    if (from)
    {
        id24 = from->m_24;
        id34 = from->m_34;
    }
    EvMsg msg;
    switch (ev->m_type)
    {
    case 1:
        Put(msg.m_50, ev->Data());
        if (!msg.m_50)
            return;
        if (!((EvFx*)msg.m_50)->m_0)
            return;
        msg.V30().Copy(*rot);
        msg.V40().Identity();
        Put(msg.m_54, player);
        Put(msg.m_58, 0);
        msg.V20().Copy(ev->V20());
        if (t && t->Flag27())
            Put(msg.m_64, 1);
        else
            Put(msg.m_64, 0);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        many = points != 0;
        if (many)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129960A0, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V10().Copy(*pos);
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129960A0, &msg, tag, ev->m_2);
        return;
    case 2:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_40, d);
        Put(msg.m_48, 0);
        msg.V30().Copy(*rot);
        Put(msg.m_44, player);
        msg.V20().Copy(ev->V20());
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                msg.V10().w = 1.0f;
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A491C, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V10().Copy(*pos);
        msg.V10().w = 1.0f;
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A491C, &msg, tag, ev->m_2);
        return;
    }
    case 0xF:
    {
        EvLight* l = (EvLight*)ev->Data();
        if (!l)
            return;
        Put(msg.m_6c, 0);
        if (l->m_2)
            return;
        Put(msg.m_5c, 0);
        Put(msg.m_60, 0);
        Put(msg.m_58, 0);
        Put(msg.m_50, (__w64 unsigned int)l);
        msg.V40().Copy(ev->V20());
        msg.V20().Copy(*rot);
        Put(msg.m_6c, 0);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                msg.V10().w = 1.0f;
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A4A7E, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V10().Copy(*pos);
        msg.V10().w = 1.0f;
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A4A7E, &msg, tag, ev->m_2);
        return;
    }
    case 3:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_18, 0);
        Put(msg.m_14, d);
        Put(msg.m_19, 1);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                Put(msg.m_p10, &points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129960A8, &msg, tag, points->At(i).Id());
            }
            return;
        }
        Put(msg.m_p10, pos);
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129960A8, &msg, tag, ev->m_2);
        return;
    }
    case 4:
        Put(msg.m_20, player);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                msg.V10().w = 1.0f;
                EvSpawned* s = (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A97D6, &msg, tag, points->At(i).m_id);
                if (s)
                    s->m_ef5 = 1;
            }
            return;
        }
        {
            msg.V10().Copy(ev->V10());
            msg.V10().w = 1.0f;
            EvSpawned* s = (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A97D6, &msg, tag, ev->m_2);
            if (s)
                s->m_ef5 = 1;
        }
        return;
    case 5:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_10, d);
        msg.V30().Copy(ev->V20());
        Put(msg.m_40, 1);
        Put(msg.m_44, 0);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2E, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V20().Copy(ev->V10());
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2E, &msg, tag, ev->m_2);
        return;
    }
    case 6:
    {
        EvDecal* d = (EvDecal*)ev->Data();
        if (!d)
            return;
        Put(msg.m_44, 0);
        Put(msg.m_10, (__w64 unsigned int)d);
        if (d->m_1a)
            return;
        Put(msg.m_40, 0);
        msg.V30().Copy(ev->V20());
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2E, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V20().Copy(ev->V10());
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2E, &msg, tag, ev->m_2);
        return;
    }
    case 7:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_40, d);
        Put(msg.m_4c, 0);
        Put(msg.m_44, 0x14);
        msg.V30().Copy(*rot);
        Put(msg.m_48, player);
        msg.V20().Copy(ev->V20());
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                msg.V10().w = 1.0f;
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2D, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V10().Copy(*pos);
        msg.V10().w = 1.0f;
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129BAA2D, &msg, tag, ev->m_2);
        return;
    }
    case 8:
        if (!ev->Data())
            return;
        msg.V30().Copy(ev->V20());
        Put(msg.m_40, ev->Data());
        Put(msg.m_48, ev->Extra());
        Put(msg.m_44, 0);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x1299609F, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V20().Copy(*pos);
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x1299609F, &msg, tag, ev->m_2);
        return;
    case 9:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_10, d);
        Put(msg.m_14, player);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V30().Copy(points->At(i).Pos());
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A4AB6, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V30().Copy(ev->V10());
        msg.V20().Copy(*pos);
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A4AB6, &msg, tag, ev->m_2);
        return;
    }
    case 10:
    {
        EvTrig* trig = (EvTrig*)ev->Data();
        if (!trig)
            return;
        if (trig->m_8)
            return;
        trig->m_8 = 1;
        trig->m_4[1] = SharedSlaveHolder_Get((Script_SlaveTrack*)trig);
        return;
    }
    case 0xB:
        msg.V20().Copy(ev->V20());
        Put(msg.m_44, player);
        Put(msg.m_40, ev->Data());
        msg.V30().Copy(*rot);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (t && t->Flag27())
            Put(msg.m_48b, 1);
        else
            Put(msg.m_48b, 0);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V10().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A71C4, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V10().Copy(ev->V10());
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129A71C4, &msg, tag, ev->m_2);
        return;
    case 0xD:
    {
        EvPair* q = (EvPair*)ev->Extra();
        if (q)
        {
            Put(msg.m_4c, q->m_0);
            Put(msg.m_50, q->m_4);
        }
        else
        {
            Put(msg.m_4c, 0);
            Put(msg.m_50, 0);
        }
        Put(msg.m_48b, 1);
        Put(msg.m_44, 0);
        msg.V10().Copy(ev->V20());
        Put(msg.m_40, ev->Data());
        msg.V30().Copy(*rot);
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129B0D7B, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V20().Copy(ev->V10());
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x129B0D7B, &msg, tag, ev->m_2);
        return;
    }
    case 0x10:
    {
        __w64 unsigned int d = ev->Data();
        if (!d)
            return;
        Put(msg.m_10, d);
        msg.V30().Copy(ev->V20());
        Put(msg.m_0, id34);
        Put(msg.m_4, id24);
        if (points)
        {
            for (i = 0; i < points->Count(); i++)
            {
                msg.V20().Copy(points->At(i).Pos());
                (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x23E3064E, &msg, tag, points->At(i).Id());
            }
            return;
        }
        msg.V20().Copy(ev->V10());
        (EvSpawned*)CreateSlave((Thing_Base*)t, (Thing_Base*)from, (ThingList*)owner, 0x23E3064E, &msg, tag, ev->m_2);
        return;
    }
    case 99:
    {
        u8 id = ev->m_2;
        EvSound* s = owner->m_sounds;
        while (s)
        {
            EvSound* next = s->m_next;
            if (s->GetId() == id && s->m_48 == tag)
                s->Release();
            s = next;
        }
        return;
    }
    }
}
#undef t
#undef from
#undef owner
#undef ev
#undef pos
#undef rot
#undef tag
#undef points

// FUNCTION: PMR 0x00442390 // PSP: ThingManager_Process::GetDOMMaskFromScript(const Script_ActorDOMSelection*, unsigned int)
u32 ThingManager_Process::GetDOMMaskFromScript(const Script_ActorDOMSelection* sel, u32 flags)
{
    u32 mask = 0;
    u32 i;
    for (i = 0; sel && i < sel->m_includeCount; i++) {
        switch (sel->m_include[i]) {
        case 0: mask |= GetDOMMaskDefault(flags); break;
        case 1: mask |= m_pWorld->m_domMask; break;
        default: mask |= GetThingTypeData(sel->m_include[i])->m_domMask; break;
        }
    }
    for (i = 0; sel && i < sel->m_excludeCount; i++) {
        switch (sel->m_exclude[i]) {
        case 0: mask &= ~GetDOMMaskDefault(flags); break;
        case 1: mask &= ~m_pWorld->m_domMask; break;
        default: mask &= ~GetThingTypeData(sel->m_exclude[i])->m_domMask; break;
        }
    }
    return mask;
}

// FUNCTION: PMR 0x00442520 // PSP: ThingManager_Process::Heartbeat(ProcessManager*)
void ThingManager_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active)
        MoveThings();
}

// FUNCTION: PMR 0x00442530 // PSP: ThingManager_Process::AcquireTarget(ThingTargetData*, Script_TargetSelection*, ThingTarget*)
char ThingManager_Process::AcquireTarget(ThingTargetData* data, Script_TargetSelection* sel, ThingTarget* target)
{
    Thing_Base* owner = 0;
    Thing_Base* root = 0;
    Thing_Base* self = data->m_pThing;
    u8 mode = sel->m_mode;
    float e, f;
    DOMEntryData hits[500];
    if (self)
    {
        Player_Base* p = self->m_pPlayer;
        target->m_found = 0;
        target->m_pSelection = sel;
        if (!p || p->m_pThing == self)
        {
            if (mode == 2)
                return 0;
            mode = 0;
        }
        if (p)
            owner = p->m_pThing;
        Thing_Base* r = self->m_pParent;
        if (r)
        {
            root = r;
            for (r = r->m_pParent; r; r = r->m_pParent)
                root = r;
        }
        if (mode == 2)
        {
            if (owner && (!sel->m_teamMode || self->VerifyTeamMode(owner, (Thing_Base::TeamMode)sel->m_teamMode, sel->m_team)))
            {
                if (VerifyTargetRangeAndAngle(data, (Vector*)owner->GetMatrix()->m[3], owner->GetMatrix(), sel, &f, &e))
                {
                    VerifyTargetSelection(data, target, sel->m_selectMode, sel->m_selectPercent, (Vector*)owner->GetMatrix()->m[3], owner, f, e);
                }
            }
        }
        else
        {
            float radius = sel->m_maxRange;
            if (radius < 0.0f)
                radius = 999999.0f;
            for (u32 i = 0; i < sel->m_count; i++)
            {
                switch (sel->m_pTypes[i].m_type)
                {
                case 1:
                    if (data->m_pPos && VerifyTargetRangeAndAngle(data, data->m_pPos, 0, sel, &f, &e))
                        VerifyTargetSelection(data, target, sel->m_selectMode, sel->m_selectPercent, data->m_pPos, 0, f, e);
                    break;
                case 2:
                    if (sel->m_relation != 2)
                    {
                        for (Player_Base* h = m_pPlayers->m_players.m_head; h; h = h->m_pNext)
                        {
                            if (h->IsActive())
                            {
                                Thing_Base* o = h->m_pThing;
                                if (o && data->m_pThing != o && data->m_pIgnore != o && (owner != o || mode == 1) &&
                                    (!sel->m_teamMode || self->VerifyTeamMode(o, (Thing_Base::TeamMode)sel->m_teamMode, sel->m_team)))
                                {
                                    if (VerifyTargetRangeAndAngle(data, (Vector*)o->GetMatrix()->m[3], o->GetMatrix(), sel, &f, &e))
                                        VerifyTargetSelection(data, target, sel->m_selectMode, sel->m_selectPercent, (Vector*)o->GetMatrix()->m[3], o, f, e);
                                }
                            }
                        }
                    }
                    break;
                case 3:
                    if (m_pNavPoints)
                    {
                        u32 mask = m_pNavPoints->m_domMask;
                        Vector s;
                        s = *(Vector*)self->GetMatrix()->m[3];
                        s.w = radius;
                        u32 n = m_pDynamicObjectManager->GetObjectsWithinRadius(s, mask, hits, 500);
                        for (i = 0; i < n; i++)
                        {
#if defined(_MSC_VER)
                            NavPoint* it = TM_NavPoints(this)->GetNavPoint((int)hits[i].m_pThing);
#else
                            // a nav point's DOM object holds the point's index where a thing pointer would be
                            NavPoint* it = TM_NavPoints(this)->GetNavPoint((int)(sptr)hits[i].m_pThing);
#endif
                            if (VerifyTargetRangeAndAngle(data, &it->m_pos, 0, sel, &f, &e))
                                VerifyTargetSelection(data, target, sel->m_selectMode, sel->m_selectPercent, &it->m_pos, 0, f, e);
                        }
                    }
                    break;
                case 4:
                {
                    u32* ref = sel->m_pTypes[i].m_pRef;
                    if (ref)
                    {
                        ThingTypeData* type = GetThingTypeData(*ref);
                        Vector s;
                        s = *(Vector*)self->GetMatrix()->m[3];
                        s.w = radius;
                        if (type)
                        {
                                u32 n = m_pDynamicObjectManager->GetObjectsWithinRadius(s, type->m_domMask, hits, 500);
                            while (n > 0)
                            {
                                n--;
                                Thing_Base* o = hits[n].m_pThing;
                                if (o && !(TM_FlagByte3(o) & 1) && data->m_pThing != o && o->GetHitPoints() > 0 &&
                                    data->m_pIgnore != o && (mode == 1 || owner != o))
                                {
                                    Thing_Base* r = TM_GetRoot(o);
                                    if (r != self)
                                    {
                                        if ((sel->m_relation == 1 || (sel->m_relation == 0 && (!r || r != root)) || (sel->m_relation == 2 && r && r == root)) &&
                                            (!sel->m_teamMode || self->VerifyTeamMode(o, (Thing_Base::TeamMode)sel->m_teamMode, sel->m_team)))
                                            o->ValidateTarget(&sel->m_pTypes[i], data, sel, target, &f, &e);
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
                }
            }
        }
    }
    return target->m_found;
}

// FUNCTION: PMR 0x00442A70 // PSP: ThingManager_Process::UpdateNavPath(ThingTargetData*, Vector*, ThingNavPath*, char, char)
void ThingManager_Process::UpdateNavPath(ThingTargetData* data, Vector* pos, ThingNavPath* path, char replan, char smooth)
{
    Thing_Base* o = data->m_pThing;
    if (!o)
        return;
    bool done = false;
    if (replan && m_pNavPoints) {
        pos->y += 2.0f;
        NavPoints_Process* nav = m_pNavPoints;
        int start = nav->FindIndexOfNearestNavPoint(pos, path->m_last, 1, 1.0e10f, 0);
        pos->y -= 2.0f;
        if (path->m_start != start)
            path->m_last = -1;
        if (path->m_cur > path->m_last) {
            path->m_last = -1;
            path->m_goal = -1;
            o->GetMatrix()->m[3][1] += 2.0f;
            path->m_goal = TM_NavPoints(this)->FindIndexOfNearestNavPoint((Vector*)o->GetMatrix()->m[3], path->m_goal, 1, 1.0e10f, 0);
            o->GetMatrix()->m[3][1] -= 2.0f;
            NavPoint* n = TM_NavPoints(this)->FindPath(path->m_goal, start);
            if (n)
                path->m_last = m_pNavPoints->FillPointerArrayPath(n, path->m_nodes, 28) - 1;
            path->m_cur = 0;
            path->m_start = start;
        }
    }
    {
        float dist;
        while (!done && path->m_cur <= path->m_last) {
            NavPoint* nd = path->m_nodes[path->m_cur];
            float r2 = nd->m_radius * nd->m_radius;
            dist = ((Vector*)o->GetMatrix()->m[3])->DistanceSquared(nd->m_pos);
            if (dist < r2) {
                path->m_cur++;
            } else {
                done = true;
                if (smooth && !(path->m_nodes[path->m_cur]->m_flags & 4) && path->m_cur < path->m_last) {
                    Vector ahead;
                    Matrix* xf = o->GetMatrix();
                    ahead = *(Vector*)xf->m[3];
                    xf = o->GetMatrix();
                    ahead.x += xf->m[1][0] * data->m_lead;
                    xf = o->GetMatrix();
                    ahead.y += xf->m[1][1] * data->m_lead;
                    xf = o->GetMatrix();
                    ahead.z += xf->m[1][2] * data->m_lead;
                    if (m_pCollisions && m_pCollisions->IsTargetInLineOfSight(&ahead, &path->m_nodes[path->m_cur + 1]->m_pos, true, GetDOMMaskDefault(1))) {
                        path->m_cur++;
                        done = false;
                    }
                }
            }
        }
        if (path->m_cur <= path->m_last)
            VerifyTargetRangeAndAngle(data, &path->m_nodes[path->m_cur]->m_pos, 0, 0, &dist, &path->m_74);
    }
}

// FUNCTION: PMR 0x00442D00 sym=?GetSerializeInterface@ThingManager_Process@@ // PSP: ThingManager_Process::GetSerializeInterface()

#if !defined(_MSC_VER)
namespace {
struct EvHdrN { int m_team; __w64 unsigned int m_master; };
struct __declspec(align(16)) EvEventSequenceN
{
    EvHdrN h; CVec4 m_pos, m_rotation, m_velocity, m_spin;
    __w64 unsigned int m_script; __w64 unsigned int m_player; u32 m_speedScale, m_5c, m_60; u8 m_flag27;
};
static_assert(__builtin_offsetof(EvEventSequenceN, m_script) == 0x50 && __builtin_offsetof(EvEventSequenceN, m_flag27) == 0x6C, "EventSequence_InitData natively");
struct __declspec(align(16)) EvEmitterN
{
    EvHdrN h; CVec4 m_pos, m_rotation, m_30; __w64 unsigned int m_script; __w64 unsigned int m_player; u32 m_range;
};
static_assert(__builtin_offsetof(EvEmitterN, m_script) == 0x40 && __builtin_offsetof(EvEmitterN, m_range) == 0x50, "Emitter_InitData natively");
struct __declspec(align(16)) EvAttachN
{
    EvHdrN h; __w64 unsigned int m_script; u8 pad18[8]; CVec4 m_pos, m_rotation; u32 m_attached; __w64 unsigned int m_player;
};
static_assert(__builtin_offsetof(EvAttachN, m_pos) == 0x20 && __builtin_offsetof(EvAttachN, m_player) == 0x48, "Attach_InitData natively");
struct __declspec(align(16)) EvTracerN { EvHdrN h; CVec4 m_pos; u8 pad20[0x20]; __w64 unsigned int m_script; };
static_assert(__builtin_offsetof(EvTracerN, m_script) == 0x40, "Tracer_InitData natively");
struct __declspec(align(16)) EvDestructibleN
{
    EvHdrN h; CVec4 m_position, m_velocity, m_angularVelocity, m_rotation; __w64 unsigned int m_script; u32 m_54;
    u32 m_drawDistance, m_5c, m_collides, m_trackSpeed; __w64 unsigned int m_track; u32 m_animationIndex; u8 m_70[0x10];
};
static_assert(__builtin_offsetof(EvDestructibleN, m_script) == 0x50 && __builtin_offsetof(EvDestructibleN, m_track) == 0x70
    && __builtin_offsetof(EvDestructibleN, m_70) == 0x7C, "Thing_Destructible_InitData natively");
struct __declspec(align(16)) EvWildCardN { EvHdrN h; CVec4 m_pos; __w64 unsigned int m_player; };
static_assert(__builtin_offsetof(EvWildCardN, m_player) == 0x20, "WildCard_InitData natively");
struct __declspec(align(16)) EvMotionN
{
    EvHdrN h; u8 pad10[0x10]; CVec4 m_position, m_rotation; __w64 unsigned int m_motion, m_slaves, m_script;
};
static_assert(__builtin_offsetof(EvMotionN, m_position) == 0x20 && __builtin_offsetof(EvMotionN, m_script) == 0x50, "ThingMotionInit natively");
struct __declspec(align(16)) EvRadarBlipN { EvHdrN h; __w64 unsigned int m_script, m_player; u8 pad20[0x10]; CVec4 m_pos; };
static_assert(__builtin_offsetof(EvRadarBlipN, m_pos) == 0x30, "RadarBlip_InitData natively (its pad18 keeps 8 bytes)");
struct __declspec(align(16)) EvItemN
{
    EvHdrN h; CVec4 m_rotation, m_pos, m_velocity; __w64 unsigned int m_script; u32 m_viewDistance; u8 m_48; u8 pad49[3];
    u32 m_respawn, m_respawnRange;
};
static_assert(__builtin_offsetof(EvItemN, m_script) == 0x40 && __builtin_offsetof(EvItemN, m_respawnRange) == 0x54, "Item_InitData natively");
struct __declspec(align(16)) EvLightningN { EvHdrN h; __w64 unsigned int m_script; u8 pad18[0x18]; CVec4 m_position, m_rotation; };
static_assert(__builtin_offsetof(EvLightningN, m_position) == 0x30, "Init_Lightning natively (its pad14 keeps 12 bytes)");
struct __declspec(align(16)) EvCritterN
{
    EvHdrN h; u8 pad10[0x10]; CVec4 m_pos, m_rot, m_vel; __w64 unsigned int m_script, m_parent; u8 m_remote;
};
static_assert(__builtin_offsetof(EvCritterN, m_pos) == 0x20 && __builtin_offsetof(EvCritterN, m_script) == 0x50
              && __builtin_offsetof(EvCritterN, m_remote) == 0x60, "NewCritterData natively");
}
Thing_Base* ThingManager_Process::CreateSlave(Thing_Base* owner, Thing_Base* master, ThingList* list, u32 type, EvMsg* m,
                                              u16 slaveType, u8 flags)
{
    void* data = m;
    EvEventSequenceN es;
    EvEmitterN em;
    EvAttachN at;
    EvTracerN tr;
    EvDestructibleN de;
    EvWildCardN wc;
    EvMotionN mo;
    EvRadarBlipN rb;
    EvItemN it;
    EvLightningN li;
    EvCritterN cr;
    switch (type) {
    case 0x129960A0:   // Thing_EventSequence (case 1)
        memset(&es, 0, sizeof(es));
        es.h.m_team = (int)m->m_0; es.h.m_master = m->m_4;
        es.m_pos = m->m_v10; es.m_rotation = m->m_v20; es.m_velocity = m->m_v30; es.m_spin = m->m_v40;
        es.m_script = m->m_50; es.m_player = m->m_54; es.m_speedScale = m->m_58; es.m_5c = m->m_5c; es.m_60 = m->m_60;
        es.m_flag27 = m->m_64;
        data = &es;
        break;
    case 0x129A491C:
        memset(&em, 0, sizeof(em));
        em.h.m_team = (int)m->m_0; em.h.m_master = m->m_4;
        em.m_pos = m->m_v10; em.m_rotation = m->m_v20; em.m_30 = m->m_v30;
        em.m_script = m->m_40; em.m_player = (__w64 unsigned int)m_pSlaveOwner; em.m_range = (u32)m->m_48;
        data = &em;
        break;
    case 0x129BAA2E:   // Thing_Attach (cases 5 / 6)
        memset(&at, 0, sizeof(at));
        at.h.m_team = (int)m->m_0; at.h.m_master = m->m_4;
        at.m_script = m->m_10; at.m_pos = m->m_v20; at.m_rotation = m->m_v30; at.m_attached = (u32)m->m_40;
        at.m_player = m->m_44;
        data = &at;
        break;
    case 0x129BAA2D:   // Thing_Tracer (case 7)
        memset(&tr, 0, sizeof(tr));
        tr.h.m_team = (int)m->m_0; tr.h.m_master = m->m_4;
        tr.m_pos = m->m_v10; tr.m_script = m->m_40;
        data = &tr;
        break;
    case 0x129A4A7E:
        memset(&de, 0, sizeof(de));
        de.h.m_team = (int)m->m_0; de.h.m_master = m->m_4;
        de.m_position = m->m_v10; de.m_velocity = m->m_v20; de.m_angularVelocity = m->m_v30; de.m_rotation = m->m_v40;
        de.m_script = m->m_50; de.m_54 = (u32)m->m_54; de.m_drawDistance = m->m_58; de.m_5c = m->m_5c;
        de.m_collides = m->m_60; de.m_animationIndex = m->m_6c;
        data = &de;
        break;
    case 0x129A97D6:   // Thing_WildCard (case 4)
        memset(&wc, 0, sizeof(wc));
        wc.h.m_team = (int)m->m_0; wc.h.m_master = m->m_4;
        wc.m_pos = m->m_v10; wc.m_player = (__w64 unsigned int)m_pSlaveOwner;
        data = &wc;
        break;
    case 0x1299609F:   // Thing_Motion (case 8; no slave list: m_44 is 0)
        memset(&mo, 0, sizeof(mo));
        mo.h.m_team = (int)m->m_0; mo.h.m_master = m->m_4;
        mo.m_position = m->m_v20; mo.m_rotation = m->m_v30; mo.m_motion = m->m_40; mo.m_slaves = m->m_44;
        mo.m_script = m->m_48;
        data = &mo;
        break;
    case 0x129A4AB6:   // Thing_RadarBlip (case 9)
        memset(&rb, 0, sizeof(rb));
        rb.h.m_team = (int)m->m_0; rb.h.m_master = m->m_4;
        rb.m_script = m->m_10; rb.m_player = m->m_14; rb.m_pos = m->m_v20;
        data = &rb;
        break;
    case 0x129B0D7B:
        memset(&it, 0, sizeof(it));
        it.h.m_team = (int)m->m_0; it.h.m_master = m->m_4;
        it.m_rotation = m->m_v10; it.m_pos = m->m_v20; it.m_velocity = m->m_v30; it.m_script = m->m_40;
        it.m_viewDistance = m->m_44; it.m_48 = m->m_48b; it.m_respawn = m->m_4c; it.m_respawnRange = m->m_50;
        data = &it;
        break;
    case 0x23E3064E:
        memset(&li, 0, sizeof(li));
        li.h.m_team = (int)m->m_0; li.h.m_master = m->m_4;
        li.m_script = m->m_10; li.m_position = m->m_v20; li.m_rotation = m->m_v30;
        data = &li;
        break;
    case 0x129A71C4:
        memset(&cr, 0, sizeof(cr));
        cr.h.m_team = (int)m->m_0; cr.h.m_master = m->m_4;
        cr.m_pos = m->m_v10; cr.m_rot = m->m_v20; cr.m_vel = m->m_v30; cr.m_script = m->m_40;
        cr.m_parent = (__w64 unsigned int)m_pSlaveOwner; cr.m_remote = m->m_48b;
        data = &cr;
        break;
    default:
        break;
    }
    return CreateSlave(owner, master, list, type, data, slaveType, flags);
}
#endif

#if !defined(_MSC_VER)
static_assert(__builtin_offsetof(ThingTypeData, m_pThings) == PMR_THINGTYPE_THINGS && __builtin_offsetof(ThingTypeData, m_thingCount) == PMR_THINGTYPE_THINGS + 10, "ThingTypeData differs from pmr/ViewSize.h");
#endif
