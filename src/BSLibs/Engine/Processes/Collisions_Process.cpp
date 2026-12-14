#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Collisions_Process.h"
#include "pmr/Vector.h"
#include "pmr/GFX_Base.h"
#include "pmr/Singleton.h"
#line 9 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Collisions_Process.cpp"
void UpdateSweepFlag();

namespace CollisionLib { struct CollisionPair; struct CollisionTriPair; }
// GLOBAL: PMR 0x0081D030
CollisionLib::CollisionPair* m_pCollisionPairCache;
// GLOBAL: PMR 0x0081D034
int m_iMaxCollisionPairs;
// GLOBAL: PMR 0x0081D03C
CollisionLib::CollisionTriPair* m_pCollisionTriPairCache;
// GLOBAL: PMR 0x0081D040
int m_iMaxCollisionTriPairs;
void* operator new(size_t size, const char* file, int line);

struct DOMEntryData { u32 m_mask; CollisionLib::CollisionActor_Base* m_pThing; Vector* m_pVelocity; };
class DynamicObjectManager_Process : public Process_Base
{
public:
    virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual u32 GetObjectsWithinRadius(const Vector& sphere, u32 mask, DOMEntryData* out, u32 max);
};

// FUNCTION: PMR 0x0043EE20 // PSP: Collisions_Process::DrawTriList(unsigned int, const unsigned int*, const Vector*, const Matrix&, Color)
void Collisions_Process::DrawTriList(u32 count, const u32* indices, const Vector* verts, const Matrix& m, Color color)
{
    for (u32 i = 0; i < count * 3; i += 3) {
        Vector b;
        Vector a;
        a.Transform(verts[indices[i]], m);
        b.Transform(verts[indices[i + 1]], m);
        Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(a, b, color);
        a.Transform(verts[indices[i + 1]], m);
        b.Transform(verts[indices[i + 2]], m);
        Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(a, b, color);
        a.Transform(verts[indices[i + 2]], m);
        b.Transform(verts[indices[i]], m);
        Singleton<Gfx::GFX_Base>::pSingleton->Add3DLine(a, b, color);
    }
}

// FUNCTION: PMR 0x0043EF60 // PSP: Collisions_Process::GetCollisionActors(const Sphere&, unsigned int, CollisionLib::CollisionActor_Base**, unsigned int)
u32 Collisions_Process::GetCollisionActors(const Sphere& s, u32 mask, CollisionLib::CollisionActor_Base** out, u32 max)
{
    DOMEntryData hits[512];
    u32 n = m_dynamicObjects->GetObjectsWithinRadius((const Vector&)s, mask, hits, 512);
    u32 i;
    for (i = 0; i < n; i++) {
        if (i >= max)
            break;
        out[i] = hits[i].m_pThing;
    }
    return i;
}

// FUNCTION: PMR 0x0043EFD0 // PSP: Collisions_Process::Collisions_Process()
Collisions_Process::Collisions_Process() : Process_Base(0x129936DD, "Collisions")
{
    ((void*&)m_pCollisionPairCache) = 0;
    ((void*&)m_pCollisionTriPairCache) = 0;
}

// FUNCTION: PMR 0x0043F050
Collisions_Process::~Collisions_Process()
{
    if (((void*&)m_pCollisionTriPairCache)) {
        operator delete[](((void*&)m_pCollisionTriPairCache));
        ((void*&)m_pCollisionTriPairCache) = 0;
    }
    if (((void*&)m_pCollisionPairCache)) {
        operator delete[](((void*&)m_pCollisionPairCache));
        ((void*&)m_pCollisionPairCache) = 0;
    }
    m_collisionManager.Release();
}

// FUNCTION: PMR 0x0043F0E0
bool Collisions_Process::Init(u32, u32 nShapes, u32 nHits)
{
    bool r = false;
    if (((void*&)m_pCollisionTriPairCache)) {
        operator delete[](((void*&)m_pCollisionTriPairCache));
        ((void*&)m_pCollisionTriPairCache) = 0;
    }
    if (((void*&)m_pCollisionPairCache)) {
        operator delete[](((void*&)m_pCollisionPairCache));
        ((void*&)m_pCollisionPairCache) = 0;
    }
    ((void*&)m_pCollisionPairCache) = operator new(nShapes * 0x30, __FILE__, 0x4C);
    ((void*&)m_pCollisionTriPairCache) = operator new(nHits * 0x30, __FILE__, 0x4D);
    m_2c = 0;
    m_30 = 0;
    if (((void*&)m_pCollisionTriPairCache) && ((void*&)m_pCollisionPairCache)) {
        ((u32&)m_iMaxCollisionPairs) = nShapes;
        ((u32&)m_iMaxCollisionTriPairs) = nHits;
        r = true;
    }
    m_collisionManager.Attach((CollisionLib::CollisionProcess_Base*)this);
    return r;
}

// FUNCTION: PMR 0x0043F1A0 // PSP: Collisions_Process::Heartbeat(ProcessManager*)
void Collisions_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        CollisionPairCache_Heartbeat();
        CollisionTriCache_Heartbeat();
    }
}

// FUNCTION: PMR 0x0043F1C0 // PSP: Collisions_Process::RayHitsTerrainAndObjects(unsigned int, Vector*, Vector*, float*, CollisionLib::CollisionInfo*, unsigned int, char)
bool Collisions_Process::RayHitsTerrainAndObjects(u32 mask, Vector* a, Vector* b, float* t, CollisionHit* hit, u32 flags, bool fast)
{
    if (fast) {
        mask |= GetStaticMeshDOMMask();
        bool r = m_collisionManager.RayCollides(*a, *b, *t, (CollisionLib::CollisionInfo*)hit, flags, mask);
        if (r && hit) {
            *t = hit->m_time;
            return r;
        }
        return r;
    }
    UpdateSweepFlag();
    bool r = RayHitsTerrain_Aux3(a, b, t, hit);
    if (r && (flags & 4))
        return r;
    if (RayHitsObjects_Aux(mask, a, b, t, hit))
        r = true;
    return r;
}
