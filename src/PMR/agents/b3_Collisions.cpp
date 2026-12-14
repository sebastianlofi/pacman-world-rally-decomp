#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Process_Base.h"
#include "pmr/Collisions_Process.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/ThingManager_Process.h"

class Vector;
class Matrix;
struct BoundingBox;
struct Sphere;
struct Script_ActorDOMSelection;
namespace CollisionLib { class OBox; class CollisionInfo; class CollisionActor_Base; }

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

struct Script_SurfaceScript { int m_id; u8 pad4[PMR_VIEW_SIZE(0x80, 0xA0) - 4]; };
struct SurfaceScriptTable { u8 pad0[PMR_VIEW_SIZE(0x1C, 0x38)]; u32 m_count; Script_SurfaceScript** m_scripts; };
class World_Process : public Process_Base
{
public:
    u8 pad1c[PMR_VIEW_SIZE(0x2C - 0x1C, 0x20)];
    SurfaceScriptTable* m_surfaces;
    u8 pad30[PMR_VIEW_SIZE(0xD4 - 0x30, 0xB4)];
    u32 m_staticMeshDOMMask;
};
class DynamicObjectManager_Process;

namespace Gfx { class GFX_Base { public: void DrawSphere(const Vector& pos, float radius, const Color color, char solid); }; }

#if !defined(_MSC_VER)
extern "C"
#endif
void BuildOOB_(const Collisions_Process* self, const BoundingBox* box, const Matrix* m, CollisionLib::OBox* out);
void Ray_Vs_BoundingBox(const Vector* from, const Vector* dir, const BoundingBox* box, float* t,
                        CollisionLib::CollisionInfo* info);

// FUNCTION: PMR 0x0043F560 // STANDIN: emitted through a dead if (0) reference in Startup
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}

// FUNCTION: PMR 0x0043D590 // PSP: Collisions_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Collisions_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        m_thingManager = (ThingManager_Process*)mgr->GetProcess(0x128ABB0F);
        m_world = (World_Process*)mgr->GetProcess(0x128C8D77);
        m_dynamicObjects = (DynamicObjectManager_Process*)mgr->GetProcess(0x128B2EBC);
    }
    else
    {
        switch (p->m_id)
        {
        case 0x128C8D77:
            m_world = (World_Process*)p;
            break;
        case 0x128B2EBC:
            m_dynamicObjects = (DynamicObjectManager_Process*)p;
            break;
        case 0x128ABB0F:
            m_thingManager = (ThingManager_Process*)p;
            break;
        }
    }
    if (m_world && m_dynamicObjects && m_thingManager)
        m_active = 1;
}

// FUNCTION: PMR 0x0043D620 // PSP: Collisions_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Collisions_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
    {
        m_world = 0;
        m_dynamicObjects = 0;
        m_thingManager = 0;
        m_active = 0;
    }
    else
    {
        switch (p->m_id)
        {
        case 0x128C8D77:
            m_world = 0;
            m_active = 0;
            break;
        case 0x128B2EBC:
            m_dynamicObjects = 0;
            m_active = 0;
            break;
        case 0x128ABB0F:
            m_thingManager = 0;
            m_active = 0;
            break;
        }
    }
}

// FUNCTION: PMR 0x0043D8B0 // PSP: Collisions_Process::RayBoxTest(Vector*, Vector*, BoundingBox*, float, CollisionLib::CollisionInfo*)
float Collisions_Process::RayBoxTest(Vector* from, Vector* dir, BoundingBox* box, float maxDist, CollisionLib::CollisionInfo* info)
{
    Ray_Vs_BoundingBox(from, dir, box, &maxDist, info);
    return maxDist;
}

// FUNCTION: PMR 0x0043DEA0 // PSP: Collisions_Process::ResolveSurfaceScript(int)
Script_SurfaceScript* Collisions_Process::ResolveSurfaceScript(int id)
{
    SurfaceScriptTable* table = m_world->m_surfaces;
    if (table && table->m_count > 0)
    {
        for (u32 i = 0; i < table->m_count; i++)
        {
            if (table->m_scripts[i]->m_id == id)
                return table->m_scripts[i];
        }
        return table->m_scripts[0];
    }
    static bool bInitted;
    static Script_SurfaceScript s_default;
    if (!bInitted)
    {
        bInitted = true;
        memset(&s_default, 0, sizeof(s_default));
    }
    return &s_default;
}

// FUNCTION: PMR 0x0043E220 // PSP: Collisions_Process::BuildOOB(const BoundingBox&, const Matrix&, CollisionLib::OBox&)
void Collisions_Process::BuildOOB(const BoundingBox& box, const Matrix& m, CollisionLib::OBox& out)
{
    BuildOOB_(this, &box, &m, &out);
}

// FUNCTION: PMR 0x0043E4F0 // PSP: Collisions_Process::GetStaticMeshDOMMask()
u32 Collisions_Process::GetStaticMeshDOMMask()
{
    return m_world->m_staticMeshDOMMask;
}

// FUNCTION: PMR 0x0043E500 // PSP: Collisions_Process::GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection*)
u32 Collisions_Process::GetDOMMaskFromScript_ActorsWeCollideWith(const Script_ActorDOMSelection* sel)
{
    return m_thingManager->GetDOMMaskFromScript(sel, 1);
}

// FUNCTION: PMR 0x0043E520 // PSP: Collisions_Process::GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection*)
u32 Collisions_Process::GetDOMMaskFromScript_ActorsThatCollideWithUs(const Script_ActorDOMSelection* sel)
{
    return m_thingManager->GetDOMMaskFromScript(sel, 2);
}

// FUNCTION: PMR 0x0043E540 // PSP: Collisions_Process::GetDOMMaskDefault_ActorsWeCollideWith()
u32 Collisions_Process::GetDOMMaskDefault_ActorsWeCollideWith()
{
    return m_thingManager->GetDOMMaskDefault(1);
}

// FUNCTION: PMR 0x0043EBA0 // PSP: Collisions_Process::DrawSphere(const Vector&, float, Color)
void Collisions_Process::DrawSphere(const Vector& pos, float radius, Color color)
{
    Singleton<Gfx::GFX_Base>::pSingleton->DrawSphere(pos, radius, color, 0);
}

// FUNCTION: PMR 0x0043EF40 // PSP: Collisions_Process::Shutdown(ProcessManager*)
bool Collisions_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0043EF50 // PSP: Collisions_Process::Startup(ProcessManager*)
bool Collisions_Process::Startup(ProcessManager* mgr)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    return true;
}

// FUNCTION: PMR 0x0043F510 // PSP: Collisions_Process::DrawBoundingBox(const BoundingBox&, const Matrix&, Color)
void Collisions_Process::DrawBoundingBox(const BoundingBox& box, const Matrix& m, Color color)
{
    DrawBoundingBox(&box, &m, &color);
}
