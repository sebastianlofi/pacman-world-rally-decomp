#include "pmr/types.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include <string.h>
#line 6 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\DynamicObjectManager_Process.cpp"

void* operator new(size_t size, const char* file, int line);

struct DynamicObjectSlot
{
    u32 m_0;
    __w64 unsigned int m_4;
    __w64 unsigned int m_8;
};

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };
class World_Process;

class Vector;
class Sphere;
struct DOMEntryData;

class DynamicObjectManager_Process : public Process_Base, public Singleton<DynamicObjectManager_Process>
{
public:
    DynamicObjectManager_Process(const char* name);
    virtual ~DynamicObjectManager_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual u32 AddObjectRadius(u32 type, void* data, const Vector* pos, const Vector* center, float radius) = 0;
    virtual void MoveObject(u32 id, const Vector* pos) = 0;
    virtual void SetRadius(u32 id, float radius) = 0;
    virtual void FreeObject(u32 id) = 0;
    virtual u32 GetObjectsWithinRadius(const Sphere& sphere, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsRadius(const Vector* from, const Vector* to, float radius, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsSegment(const Vector& from, const Vector& to, u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual u32 GetObjectsFrustum(u32 mask, DOMEntryData* out, u32 max) = 0;
    virtual void SetWorldBounds(const Vector& min, const Vector& max) {}
    int RegisterNewType();
    u32 m_count;
    DynamicObjectSlot* m_slots;
    u32 m_24;
    int m_nextBit;
    bool Create(u32 n);
    bool AttemptInit(World_Process* world);
};

// FUNCTION: PMR 0x00474A70 // PSP: DynamicObjectManager_Process::Create(unsigned int)
bool DynamicObjectManager_Process::Create(u32 n)
{
    m_count = n;
    m_slots = (DynamicObjectSlot*)operator new(n * sizeof(DynamicObjectSlot), __FILE__, 0x35);
    memset(m_slots, 0, m_count * sizeof(DynamicObjectSlot));
    return true;
}

// FUNCTION: PMR 0x00474B70 // PSP: DynamicObjectManager_Process::Render(ProcessManager*)
void DynamicObjectManager_Process::Render(ProcessManager* mgr)
{
}

// FUNCTION: PMR 0x00474B80 // PSP: DynamicObjectManager_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void DynamicObjectManager_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this)
        m_active = 0;
    else if (p->m_id == 0x128C8D77)
        m_active = 0;
}

// FUNCTION: PMR 0x00474BA0 // PSP: DynamicObjectManager_Process::RegisterNewType()
int DynamicObjectManager_Process::RegisterNewType()
{
    return 1 << m_nextBit++;
}

// FUNCTION: PMR 0x00474BC0 // PSP: DynamicObjectManager_Process::Shutdown(ProcessManager*)
bool DynamicObjectManager_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00474BD0 // PSP: DynamicObjectManager_Process::Startup(ProcessManager*)
bool DynamicObjectManager_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00474BE0 // PSP: DynamicObjectManager_Process::DynamicObjectManager_Process(const char*)
DynamicObjectManager_Process::DynamicObjectManager_Process(const char* name) : Process_Base(0x128B2EBC, name)
{
    m_count = 0;
    m_slots = 0;
    m_24 = 0;
    m_nextBit = 0;
}

// FUNCTION: PMR 0x00474D00 sym=??_GDynamicObjectManager_Process@@UAEPAXI@Z
// FUNCTION: PMR 0x00474C20 // PSP: DynamicObjectManager_Process::~DynamicObjectManager_Process()
DynamicObjectManager_Process::~DynamicObjectManager_Process()
{
}

// FUNCTION: PMR 0x00474C90 // PSP: DynamicObjectManager_Process::ProcessAdded(ProcessManager*, Process_Base*)
void DynamicObjectManager_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        World_Process* world = (World_Process*)mgr->GetProcess(0x128C8D77);
        if (world)
            AttemptInit(world);
    } else if (p->m_id == 0x128C8D77) {
        AttemptInit((World_Process*)p);
    }
}

// FUNCTION: PMR 0x00474CD0 // PSP: DynamicObjectManager_Process::Heartbeat(ProcessManager*)
void DynamicObjectManager_Process::Heartbeat(ProcessManager* mgr)
{
    if (!m_active)
    {
        World_Process* world = (World_Process*)mgr->GetProcess(0x128C8D77);
        if (world)
            AttemptInit(world);
    }
}
