#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/ParticlesView.h"
#line 6 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Particles_Process.cpp"

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

struct ParticleGroup { void* m_items; u32 m_count; u32 m_8, m_c, m_10; };
struct SpriteFlags { u8 m_v; SpriteFlags& operator|=(u8 f) { m_v |= f; return *this; } };
struct ParticleSprite { u8 pad[0x75]; SpriteFlags m_flags; u8 pad76[PMR_SIZEOF_ParticleHeat - 0x76]; };
struct SpriteGroup { ParticleSprite* m_items; u32 m_count; u32 m_8, m_c, m_10; };
#if defined(_MSC_VER)
typedef u32 PmrPartArg;
typedef u32 PmrPartRot;
#define PMR_PART_ARG_BITS(a) (a)
#else
typedef float PmrPartArg;
typedef const void* PmrPartRot;
static inline u32 PMR_PART_ARG_BITS(float a) { u32 v; __builtin_memcpy(&v, &a, 4); return v; }
#endif
class Particles_Process : public Process_Base
{
public:
    Particles_Process();
    virtual ~Particles_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    __declspec(noinline) void Destroy();
    bool Create(u32 emitters, u32 systems, u32 sprites);
    void InitParticleGXSubManager(u32 g);
    void InitParticleSpriteSubManager(u32 g);
    void InitParticleHeatSubManager(u32 g);
    void MoveParticleGXSubManager(u32 g);
    void MoveParticleSpriteSubManager(u32 g);
    void MoveParticleHeatSubManager(u32 g);
    void RenderParticleGXSubManager(u32 g);
    void RenderParticleSpriteSubManager(u32 g);
    void RenderParticleHeatSubManager(u32 g);
    u32 GetTotalActive();
    void AddParticle(const void* pos, const void* vel, const void* acc, PmrPartRot d, struct ParticleDef* def, PmrPartArg arg, float age);
    void EmitSystem(const void* pos, const void* vel, const void* acc, PmrPartRot d, struct ParticleDef* def, PmrPartArg arg, float age);
    void EmitAnimated(const void* pos, const void* vel, const void* acc, PmrPartRot d, struct ParticleDef* def, PmrPartArg arg, float age);
    void CreateParticleHeat(const void* pos, const void* vel, const void* acc, struct ParticleDef* def, PmrPartArg arg, float age);
    ParticleGroup* m_1c;
    ParticleGroup* m_20;
    SpriteGroup* m_24;
    Process_Base* m_28;
    Process_Base* m_2c;
    Process_Base* m_30;
    Process_Base* m_34;
    u32 m_38;
    u32 m_3c;
    u32 m_40;
    u32 m_44;
    u8 m_48, m_49;
    u8 m_4a;
};
// FUNCTION: PMR 0x00461830 // PSP: Particles_Process::Particles_Process()
Particles_Process::Particles_Process() : Process_Base(0x128AB90A, "Particles")
{
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
}

// FUNCTION: PMR 0x00461860 // PSP: Particles_Process::Destroy()
void Particles_Process::Destroy()
{
    if (m_1c) {
        if (m_1c->m_items) {
            sbi::Memory::Deallocate(m_1c->m_items);
            m_1c->m_items = 0;
        }
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
    if (m_20) {
        for (u32 i = 0; i < 2; i++) {
            if (m_20[i].m_items) {
                sbi::Memory::Deallocate(m_20[i].m_items);
                m_20[i].m_items = 0;
            }
        }
        sbi::Memory::Deallocate(m_20);
        m_20 = 0;
    }
    if (m_24) {
        if (m_24->m_items) {
            sbi::Memory::Deallocate(m_24->m_items);
            m_24->m_items = 0;
        }
        sbi::Memory::Deallocate(m_24);
        m_24 = 0;
    }
}

// FUNCTION: PMR 0x00461910 // PSP: Particles_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Particles_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_2c = 0;
        m_28 = 0;
        m_30 = 0;
        m_34 = 0;
        m_active = 0;
    } else {
        switch (p->m_id) {
        case 0x128ABB0F:
            m_28 = 0;
            break;
        case 0x128AB965:
            m_2c = 0;
            break;
        case 0x128B2D7F:
            m_30 = 0;
            break;
        case 0x129936DD:
            m_34 = 0;
            break;
        }
    }
}

struct ParticleGX { u8 pad[0xD4]; SpriteFlags m_flags; u8 padd5[PMR_SIZEOF_ParticleGX - 0xD5]; };
struct ParticleSprite2 { u8 pad[0xB4]; SpriteFlags m_flags; u8 padb5[PMR_SIZEOF_ParticleSprite - 0xB5]; };
// FUNCTION: PMR 0x00461980 // PSP: Particles_Process::InitParticleGXSubManager(unsigned int)
void Particles_Process::InitParticleGXSubManager(u32 g)
{
    ParticleGroup* grp = &m_1c[g];
    for (u32 i = 0; i < grp->m_count; i++)
        ((ParticleGX*)grp->m_items)[i].m_flags |= 0xC;
    grp->m_c = 0;
    grp->m_8 = 0;
    m_3c = 0;
    m_48 = 0;
}

// FUNCTION: PMR 0x004619E0 // PSP: Particles_Process::InitParticleSpriteSubManager(unsigned int)
void Particles_Process::InitParticleSpriteSubManager(u32 g)
{
    ParticleGroup* grp = &m_20[g];
    for (u32 i = 0; i < grp->m_count; i++)
        ((ParticleSprite2*)grp->m_items)[i].m_flags |= 0xC;
    grp->m_8 = 0;
    m_40 = 0;
    m_49 = 0;
}

// FUNCTION: PMR 0x00461A40 // PSP: Particles_Process::InitParticleHeatSubManager(unsigned int)
void Particles_Process::InitParticleHeatSubManager(u32 g)
{
    SpriteGroup* grp = &m_24[g];
    for (u32 i = 0; i < grp->m_count; i++)
        grp->m_items[i].m_flags |= 0xC;
    grp->m_8 = 0;
    grp->m_c = 0;
    m_4a = 0;
}

// FUNCTION: PMR 0x00461A90 // PSP: Particles_Process::GetTotalActive()
u32 Particles_Process::GetTotalActive()
{
    return m_3c + m_40 + m_44;
}

// FUNCTION: PMR 0x00463320 // PSP: Particles_Process::Shutdown(ProcessManager*)
bool Particles_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00463330 // PSP: Particles_Process::Startup(ProcessManager*)
bool Particles_Process::Startup(ProcessManager* mgr)
{
    u32 i;
    for (i = 0; i < 1; i++)
        InitParticleGXSubManager(i);
    for (i = 0; i < 2; i++)
        InitParticleSpriteSubManager(i);
    for (i = 0; i < 1; i++)
        InitParticleHeatSubManager(i);
    return true;
}

// FUNCTION: PMR 0x004633A0
Particles_Process::~Particles_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x004633F0 // PSP: Particles_Process::Create(unsigned int, unsigned int, unsigned int)
bool Particles_Process::Create(u32 emitters, u32 systems, u32 sprites)
{
    bool ok = false;
    Destroy();
    m_1c = (ParticleGroup*)sbi::Memory::Allocate(sizeof(ParticleGroup), __FILE__, 0xDF, 0x20);
    m_20 = (ParticleGroup*)sbi::Memory::Allocate(2 * sizeof(ParticleGroup), __FILE__, 0xE0, 0x20);
    m_24 = (SpriteGroup*)sbi::Memory::Allocate(sizeof(SpriteGroup), __FILE__, 0xE1, 0x20);
    if (m_1c && m_20 && m_24) {
        ok = true;
        u32 i;
        for (i = 0; ok == true && i < 1; i++) {
            m_1c[i].m_count = systems;
            m_1c[i].m_items = sbi::Memory::Allocate(systems * PMR_SIZEOF_ParticleGX, __FILE__, 0xE9, 0x20);
            if (!m_1c[i].m_items)
                ok = false;
        }
        for (i = 0; ok == true && i < 2; i++) {
            m_20[i].m_count = emitters;
            m_20[i].m_items = sbi::Memory::Allocate(emitters * PMR_SIZEOF_ParticleSprite, __FILE__, 0xF4, 0x20);
            if (!m_20[i].m_items)
                ok = false;
        }
        for (i = 0; ok == true && i < 1; i++) {
            m_24[i].m_count = sprites;
            m_24[i].m_items = (ParticleSprite*)sbi::Memory::Allocate(sprites * PMR_SIZEOF_ParticleHeat, __FILE__, 0x100, 0x20);
            if (!m_24[i].m_items)
                ok = false;
        }
    }
    return ok;
}

// FUNCTION: PMR 0x00463570 // PSP: Particles_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Particles_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        u32 i;
        for (i = 0; i < 1; i++)
            InitParticleGXSubManager(i);
        for (i = 0; i < 2; i++)
            InitParticleSpriteSubManager(i);
        for (i = 0; i < 1; i++)
            InitParticleHeatSubManager(i);
        m_38 = 0;
        m_2c = mgr->GetProcess(0x128AB965);
        m_28 = mgr->GetProcess(0x128ABB0F);
        m_30 = mgr->GetProcess(0x128B2D7F);
        m_34 = mgr->GetProcess(0x129936DD);
        m_active = 1;
    } else {
        switch (p->m_id) {
        case 0x128ABB0F:
            m_28 = p;
            break;
        case 0x128AB965:
            m_2c = p;
            break;
        case 0x128B2D7F:
            m_30 = p;
            break;
        case 0x129936DD:
            m_34 = p;
            break;
        }
    }
}

struct ParticleDef { u8 m_kind; };
class Lines_Process { public: void AddLine(ParticleDef* def, const void* pos, const void* dir, const void* v); };
// FUNCTION: PMR 0x00463660 // PSP: Particles_Process::AddParticle(Vector*, Vector*, Vector*, Quaternion*, Script_Particle*, float, float)
void Particles_Process::AddParticle(const void* pos, const void* vel, const void* acc, PmrPartRot d, ParticleDef* def, PmrPartArg arg, float age)
{
    switch (def->m_kind) {
    case 0:
        EmitSystem(pos, vel, acc, d, def, arg, age);
        break;
    case 1:
        EmitAnimated(pos, vel, acc, d, def, arg, age);
        break;
    case 2:
        if (m_30)
            ((Lines_Process*)m_30)->AddLine(def, pos, vel, acc);
        break;
    case 3:
        CreateParticleHeat(pos, vel, acc, def, arg, age);
        break;
    }
}

// FUNCTION: PMR 0x004641E0 // PSP: Particles_Process::Heartbeat(ProcessManager*)
void Particles_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active && (!m_28 || !((u8*)m_28)[PMR_THINGMANAGER_PAUSED])) {
        u32 i;
        for (i = 0; i < 1; i++)
            MoveParticleGXSubManager(i);
        for (i = 0; i < 2; i++)
            MoveParticleSpriteSubManager(i);
        for (i = 0; i < 1; i++)
            MoveParticleHeatSubManager(i);
    }
}

// FUNCTION: PMR 0x00464230 // PSP: Particles_Process::Render(ProcessManager*)
void Particles_Process::Render(ProcessManager* mgr)
{
    if (m_active) {
        u32 i;
        for (i = 0; i < 1; i++)
            RenderParticleGXSubManager(i);
        for (i = 0; i < 2; i++)
            RenderParticleSpriteSubManager(i);
        for (i = 0; i < 1; i++)
            RenderParticleHeatSubManager(i);
        m_38 = 0;
    }
}

#if !defined(_MSC_VER)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(sizeof(ParticleGroup) == 0x18 && sizeof(SpriteGroup) == 0x18, "Particles_Process: group size");
static_assert(sizeof(ParticleGX) == PMR_SIZEOF_ParticleGX && sizeof(ParticleSprite2) == PMR_SIZEOF_ParticleSprite
              && sizeof(ParticleSprite) == PMR_SIZEOF_ParticleHeat, "Particles_Process: element sizes differ from pmr/ParticlesView.h");
static_assert(offsetof(Particles_Process, m_1c) == PMR_PARTICLES_GX && offsetof(Particles_Process, m_20) == PMR_PARTICLES_SPRITE
              && offsetof(Particles_Process, m_24) == PMR_PARTICLES_HEAT && offsetof(Particles_Process, m_28) == PMR_PARTICLES_THINGS
              && offsetof(Particles_Process, m_2c) == PMR_PARTICLES_VIEWS && offsetof(Particles_Process, m_30) == PMR_PARTICLES_LINES
              && offsetof(Particles_Process, m_34) == PMR_PARTICLES_COLLISIONS && offsetof(Particles_Process, m_3c) == PMR_PARTICLES_ACTIVE_GX
              && offsetof(Particles_Process, m_40) == PMR_PARTICLES_ACTIVE_SPRITE && offsetof(Particles_Process, m_44) == PMR_PARTICLES_ACTIVE_HEAT
              && offsetof(Particles_Process, m_48) == PMR_PARTICLES_48, "Particles_Process: offsets differ from pmr/ParticlesView.h");
#pragma clang diagnostic pop
#endif
