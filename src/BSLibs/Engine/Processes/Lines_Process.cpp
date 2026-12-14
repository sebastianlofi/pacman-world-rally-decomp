#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"
#line 10 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Lines_Process.cpp"

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

struct LineColor { u32 v; LineColor& operator=(LineColor o) { v = o.v; return *this; } };
struct LineVec { float x, y, z; LineVec& operator=(const LineVec& o) { x = o.x; y = o.y; z = o.z; return *this; } };
struct LineRec
{
    LineVec m_from;
    u8 pad0c[4];
    LineVec m_to;
    u8 pad1c[0x50 - 0x1C];
    __w64 unsigned int m_enabled;
    u8 pad54[0x78 - 0x54];
    LineColor m_78;
    u8 pad7c[0xA8 - 0x7C];
    LineColor m_color;
    u8 padac[0xE0 - 0xAC];
    u8 m_e0;
    u8 pade1[sizeof(void*) == 8 ? 0x100 - 0xE5 : 0xF0 - 0xE1];
};
// Line queued for drawing by the renderer.
struct LinePoint { LineVec m_pos; LineColor m_color; };
struct LineDraw { LinePoint m_from; LinePoint m_to; u32 m_20; };
class LineRenderer { public: LineDraw* AddLine(); };

struct C464410_Keys { u32 m_count; u8 pad[PMR_VIEW_SIZE(4, 0xC)]; };
struct C464410_Info { u8 pad[PMR_VIEW_SIZE(8, 0x10)]; float m_speedMin, m_speedMax; C464410_Keys m_keys; u8 m_18, m_19, m_1a; };
struct C464410_Def
{
    u8 pad[4]; C464410_Info* m_info; int m_lifeMin; int m_lifeMax; u8 pad10[4]; u8 m_color[PMR_VIEW_SIZE(8, 0xC)]; u32 m_spawnCount; __w64 unsigned int* m_spawns;   // m_spawns: script pointers
#if !defined(_MSC_VER)
    struct Track { u32 m_count; const void* m_keys; };
    Track ColorTrack() const { Track t; t.m_count = *(const u32*)m_color; t.m_keys = *(const void* const*)(m_color + 4); return t; }
#endif
};
struct C464410_P
{
    Vector m_pos;
    Vector m_vel;
    Vector m_20;
    Vector m_dir;
    Vector m_40;
    C464410_Def* m_def;
    u8 m_colorState[0x2C];
    u8 m_80;
    u8 pad81[3];
    u8 m_infoState[0x2C];

    u8 m_b0;
    u8 padb1[3];
    float m_b4;
    u8 padb8[0xC4 - 0xB8];
    u8 m_c4;
    u8 padc5[0xD4 - 0xC5];
    float m_life;
    float m_speed;
    float m_rate;
    u8 m_e0, m_e1, m_e2;
    u8 pade3[sizeof(void*) == 8 ? 0x100 - 0xE7 : 0xF0 - 0xE3];
};
struct __declspec(align(16)) C464700_Spawn
{
    u32 m_0, m_4;
    u8 pad8[8];
    Vector m_pos;
    Vector m_rot;
    Vector m_vel;
    Quaternion m_40;
    __w64 unsigned int m_def;
    __w64 unsigned int m_54; u32 m_58, m_5c;
    u8 pad60[4];
    u8 m_64;
};
extern "C" int RandomAdd_s32(int lo, int hi);
extern "C" float RandomAdd(float lo, float hi);
extern "C" void ExtractColorKey(const void* keys, void* out, float t);
extern "C" void ExtractF32Key(const void* keys, void* out, float t);

class Lines_Process : public Process_Base
{
public:
    Lines_Process();
    virtual ~Lines_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    bool Create(u32 count);
    void Destroy();
    void AddLine(C464410_Def* def, const Vector* pos, const Vector* dir, const Vector* v);
    union { LineRec* m_1c; C464410_P* m_items; };
    union { Process_Base* m_thingManager; ThingManager_Process* m_world; };
    u32 m_count;
};
// FUNCTION: PMR 0x00464290 // PSP: Lines_Process::Lines_Process()
Lines_Process::Lines_Process() : Process_Base(0x128B2D7F, "Lines")
{
    m_1c = 0;
}

// FUNCTION: PMR 0x004642C0 // PSP: Lines_Process::Destroy()
void Lines_Process::Destroy()
{
    if (m_1c) {
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
}

// FUNCTION: PMR 0x004642E0 // PSP: Lines_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Lines_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (u32 i = 0; i < m_count; i++)
            m_1c[i].m_enabled = 0;
        m_thingManager = mgr->GetProcess(0x128ABB0F);
        m_active = 1;
    } else if (p->m_id == 0x128ABB0F) {
        m_thingManager = p;
    }
}

// FUNCTION: PMR 0x00464340 // PSP: Lines_Process::Render(ProcessManager*)
void Lines_Process::Render(ProcessManager*)
{
    if (m_active) {
        for (u32 i = 0; i < m_count; i++) {
            if (m_1c[i].m_enabled) {
                LineDraw* d = ((LineRenderer*&)Singleton<Gfx::GFX_Base>::pSingleton)->AddLine();
                d->m_from.m_pos = m_1c[i].m_from;
                d->m_to.m_pos = m_1c[i].m_to;
                d->m_from.m_color = m_1c[i].m_color;
                d->m_to.m_color = m_1c[i].m_78;
                d->m_20 = m_1c[i].m_e0;
            }
        }
    }
}

// FUNCTION: PMR 0x004643E0 // PSP: Lines_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Lines_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        if (m_active)
            m_active = 0;
    } else if (m_thingManager == p) {
        m_thingManager = 0;
    }
}

// FUNCTION: PMR 0x00464410 // PSP: Lines_Process::AddLine(Script_Particle*, Vector*, Vector*, Vector*)
void Lines_Process::AddLine(C464410_Def* def, const Vector* pos, const Vector* dir, const Vector* v)
{
    u32 i;
    for (i = 0; i < m_count; i++)
        if (!m_items[i].m_def)
            goto found;
    return;
found:
    C464410_Info* info
 = def->m_info;
    m_items[i].m_life = (float)RandomAdd_s32(def->m_lifeMin, def->m_lifeMax);
    m_items[i].m_rate = 1.0f;
    if (def->m_lifeMin && def->m_lifeMax)
        m_items[i].m_rate = 1.0f / (m_items[i].m_life / (float)def->m_lifeMin);
    m_items[i].m_pos = *pos;
    m_items[i].m_20 = *dir;
    m_items[i].m_dir = *dir;
    m_items[i].m_dir.Normalize();
    m_items[i].m_40 = *v;
    m_items[i].m_def = def;
    m_items[i].m_e0 = info->m_1a;
    m_items[i].m_80 = 1;
    m_items[i].m_b0 = 1;
    m_items[i].m_c4 = 1;
    m_items[i].m_e2 = 0;
    m_items[i].m_e1 = 0;
    m_items[i].m_speed = RandomAdd(info->m_speedMin, info->m_speedMax);
    if (info->m_keys.m_count > 1) {
        m_items[i].m_e1 = 1;
        m_items[i].m_e2 = 1;
    } else {
        ExtractF32Key(&info->m_keys, &m_items[i].m_b4, 0.0f);
        m_items[i].m_b4 = m_items[i].m_speed * m_items[i].m_b4;
        m_items[i].m_vel.Scale(m_items[i].m_dir, m_items[i].m_b4);
        m_items[i].m_vel += m_items[i].m_pos;
    }
    if (info->m_19 || info->m_18)
        m_items[i].m_e2 = 1;
}

// FUNCTION: PMR 0x00464600 // PSP: Lines_Process::Shutdown(ProcessManager*)
bool Lines_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00464610 // PSP: Lines_Process::Startup(ProcessManager*)
bool Lines_Process::Startup(ProcessManager* mgr)
{
    for (u32 i = 0; i < m_count; i++)
        m_1c[i].m_enabled = 0;
    return true;
}

// FUNCTION: PMR 0x00464640
Lines_Process::~Lines_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x004646A0 // PSP: Lines_Process::Create(unsigned int)
bool Lines_Process::Create(u32 count)
{
    bool r = false;
    Destroy();
    m_1c = (LineRec*)sbi::Memory::Allocate(count * sizeof(LineRec), __FILE__, 0x5F, 0x20);
    if (m_1c) {
        m_count = count;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00464700 // PSP: Lines_Process::Heartbeat(ProcessManager*)
void Lines_Process::Heartbeat(ProcessManager*)
{
    if (!m_active)
        return;
    if (m_world && m_world->m_paused)
        return;
    for (u32 i = 0; i < m_count; i++) {
        C464410_Def** def = &m_items[i].m_def;
        if (!m_items[i].m_def)
            continue;
        C464410_Info* info = m_items[i].m_def->m_info;
        float dt = g_fDeltaTimeMS;
        if (m_items[i].m_life < dt) {
            if ((*def)->m_spawnCount) {
                int k = RandomAdd_s32(0, (*def)->m_spawnCount);
                if (m_items[i].m_def->m_spawns[k] && m_world) {
                    C464700_Spawn s;
                    s.m_def = m_items[i].m_def->m_spawns[k];
                    s.m_pos = m_items[i].m_pos;
                    s.m_vel = m_items[i].m_20;
                    s.m_rot.w = 1.0f;
                    s.m_rot.x = 0;
                    s.m_rot.y = 0;
                    s.m_rot.z = 0;
                    s.m_54 = 0;
                    s.m_58 = 0;
                    s.m_5c = 0;
                    s.m_40.Identity();
                    s.m_64 = 0;
                    s.m_0 = 0;
                    s.m_4 = 0;
                    m_world->CreateThing(0, 0x129960A0, &s);
                }
            }
            m_items[i].m_def = 0;
        } else {
            m_items[i].m_life -= dt;
            Vector step;
            step.Scale(m_items[i].m_20, dt);
            m_items[i].m_20.ScaleAdd(m_items[i].m_40, dt);
            m_items[i].m_pos += step;
#if defined(_MSC_VER)
            ExtractColorKey(m_items[i].m_def->m_color, m_items[i].m_colorState, dt * m_items[i].m_rate);
#else
            C464410_Def::Track colors = m_items[i].m_def->ColorTrack();
            ExtractColorKey(&colors, m_items[i].m_colorState, dt * m_items[i].m_rate);
#endif
            ExtractColorKey(info, m_items[i].m_infoState, dt * m_items[i].m_rate);
            if (m_items[i].m_e2) {
                if (info->m_18) {
                    m_items[i].m_dir = m_items[i].m_20;
                    if (info->m_19)
                        m_items[i].m_dir.Normalize();
                }
                if (m_items[i].m_e1) {
                    ExtractF32Key(&info->m_keys, &m_items[i].m_b4, dt * m_items[i].m_rate);
                    m_items[i].m_b4 = m_items[i].m_speed * m_items[i].m_b4;
                }
                m_items[i].m_vel.Scale(m_items[i].m_dir, m_items[i].m_b4);
                m_items[i].m_vel += m_items[i].m_pos;
            }
            m_items[i].m_vel += step;
        }
    }
}

// FUNCTION: PMR 0x004649E0 sym=??_GLines_Process@@UAEPAXI@Z

#if !defined(_MSC_VER)
#include <stddef.h>
#include "pmr/PackRecords_Thing.h"
static_assert(offsetof(C464410_Info, m_speedMin) == offsetof(Script_ParticleLineInfo, m_speedMin)
              && offsetof(C464410_Info, m_keys) == offsetof(Script_ParticleLineInfo, m_keyCount1)
              && offsetof(C464410_Info, m_18) == offsetof(Script_ParticleLineInfo, m_18)
              && offsetof(C464410_Def, m_info) == offsetof(Script_Particle, m_info)
              && offsetof(C464410_Def, m_color) == offsetof(Script_Particle, m_colorCount)
              && offsetof(C464410_Def, m_spawnCount) == offsetof(Script_Particle, m_spawnCount)
              && offsetof(C464410_Def, m_spawns) == offsetof(Script_Particle, m_spawns), "the translated particle records");
#endif
