#ifndef PMR_COLLISIONS_PROCESS_H
#define PMR_COLLISIONS_PROCESS_H

#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Process_Base.h"
#include "pmr/ViewSize.h"

class Vector;
class Matrix;
class ProcessManager;
class ThingManager_Process;
class World_Process;
class DynamicObjectManager_Process;
struct BoundingBox;
struct Sphere;
struct Script_ActorDOMSelection;
struct Script_SurfaceScript;
namespace CollisionLib { class OBox; class CollisionInfo; class CollisionActor_Base; class CollisionQuery; class CollisionGrid; }

namespace CollisionLib
{
class CollisionProcess_Base
{
public:
    virtual u32 GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection* sel) = 0;
    virtual u32 GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection* sel) = 0;
    virtual u32 GetDOMMaskDefault_ActorsWeCollideWith() = 0;
    virtual u32 GetStaticMeshDOMMask() = 0;
    virtual Script_SurfaceScript* ResolveSurfaceScript(int id) = 0;
    virtual void BuildOOB(const BoundingBox& box, const Matrix& m, OBox& out) = 0;
    virtual u32 GetCollisionActors(const Sphere& s, u32 mask, CollisionActor_Base** out, u32 max) = 0;
    virtual void DrawBoundingBox(const BoundingBox& box, const Matrix& m, Color color) {}
    virtual void DrawSphere(const Vector& pos, float radius, Color color) {}
    virtual void DrawTriList(u32 count, const u32* indices, const Vector* verts, const Matrix& m, Color color) {}
};

}
struct CollisionHit { u8 pad[PMR_COLLISIONINFO_TIME]; float m_time; };
namespace CollisionLib
{
class CollisionManager
{
public:
    CollisionManager();
    void Release();
    void Attach(void* client);
    bool RayCollides(const Vector& from, const Vector& dir, float len, CollisionInfo* info, u32 flags, u32 mask);
    bool AddActorToExclusionList(CollisionActor_Base* actor, char a, char b);
    bool ActorCollides(CollisionQuery& query, CollisionInfo* info, u32 flags);
#if defined(__LP64__) || defined(_WIN64)
    alignas(16) void* m_vptr;
    CollisionProcess_Base* m_owner;
    CollisionGrid* m_14;
    void* m_actors;
    CollisionGrid* m_grid;
    u8 m_rest[PMR_SIZEOF_CollisionManager - 0x28];
#else
    u32 m_0;
#endif
};
}

class Collisions_Process : public Process_Base, public CollisionLib::CollisionProcess_Base
{
public:
    Collisions_Process();
    virtual ~Collisions_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual u32 GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection* sel);
    virtual u32 GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection* sel);
    virtual u32 GetDOMMaskDefault_ActorsWeCollideWith();
    virtual u32 GetStaticMeshDOMMask();
    virtual Script_SurfaceScript* ResolveSurfaceScript(int id);
    virtual void BuildOOB(const BoundingBox& box, const Matrix& m, CollisionLib::OBox& out);
    virtual u32 GetCollisionActors(const Sphere& s, u32 mask, CollisionLib::CollisionActor_Base** out, u32 max);
    virtual void DrawBoundingBox(const BoundingBox& box, const Matrix& m, Color color);
    virtual void DrawSphere(const Vector& pos, float radius, Color color);
    virtual void DrawTriList(u32 count, const u32* indices, const Vector* verts, const Matrix& m, Color color);

    void CollisionPairCache_Heartbeat();
    void CollisionTriCache_Heartbeat();
    bool Init(u32 unused, u32 nPairs, u32 nTriPairs);
    void DrawBoundingBox(const BoundingBox* box, const Matrix* m, Color* color);
    float RayBoxTest(Vector* from, Vector* dir, BoundingBox* box, float maxDist, CollisionLib::CollisionInfo* info);
    bool RayHitsObjects_Aux(u32 mask, Vector* a, Vector* b, float* t, CollisionHit* hit);
    bool RayHitsTerrain_Aux3(Vector* a, Vector* b, float* t, CollisionHit* hit)
    {
        bool r = m_collisionManager.RayCollides(*a, *b, *t, (CollisionLib::CollisionInfo*)hit, 0, GetStaticMeshDOMMask());
        if (r && hit)
            *t = hit->m_time;
        return r;
    }
    bool RayHitsTerrain(Vector* from, Vector* to, float* t, CollisionLib::CollisionInfo* info);
    bool RayHitsTerrainAndObjects(u32 mask, Vector* a, Vector* b, float* t, CollisionHit* hit, u32 flags, bool fast);

    ThingManager_Process* m_thingManager;
    World_Process* m_world;
    DynamicObjectManager_Process* m_dynamicObjects;
    u32 m_2c, m_30;
    u8 pad34[PMR_VIEW_SIZE(0x40 - 0x34, 0x50 - 0x48)];
    CollisionLib::CollisionManager m_collisionManager;
};
#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(Collisions_Process, m_collisionManager) == PMR_COLLISIONS_MANAGER
              && sizeof(Collisions_Process) == PMR_SIZEOF_Collisions_Process, "Collisions_Process differs from pmr/ViewSize.h");
#pragma clang diagnostic pop
#endif

#endif
