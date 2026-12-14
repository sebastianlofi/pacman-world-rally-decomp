#include "pmr/types.h"
#include "pmr/ViewSize.h"
#include "pmr/Vector.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#line 11 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Flashes_Process.cpp"

class ProcessManager;

struct FlashLight { u32 m_count; const void* m_keys; u8 m_index; };
struct FlashDesc { u8 m_0; u8 m_enabled; u8 pad2[PMR_VIEW_SIZE(6, 0xE)]; u32 m_8; const FlashLight* m_light; u8 pad10[PMR_VIEW_SIZE(0x10, 0x20)]; u8 m_scroll[4]; };
#if !defined(_MSC_VER) && defined(__LP64__)
static_assert(__builtin_offsetof(FlashDesc, m_8) == 0x10 && __builtin_offsetof(FlashDesc, m_light) == 0x18 && __builtin_offsetof(FlashDesc, m_scroll) == 0x40, "Script_Blast natively");
static_assert(__builtin_offsetof(FlashLight, m_index) == 0x10, "Script_BlastLight natively");
#endif
struct FlashTime { u32 v; FlashTime& operator-=(u32 d) { v -= d; return *this; } };
struct Flash
{
    Vector m_local;
    u8 m_colorState[0x24];
    Color m_34;
    u8 pad38[4];
    u8 m_3c;
    u8 pad3d[0x40 - 0x3D];
    u8 m_scrollState[4];
    float m_44;
    u8 pad48[0x58 - 0x48];
    u8 m_58;
    u8 pad59[3];
    const FlashDesc* m_desc;
    const Vector* m_pos;
    u8 pad64[4];
    FlashTime m_68;
    u8 pad6c[0x74 - 0x6C];
    float m_scale;
    void Tick(u32 dt) { if (m_68.v) m_68 -= dt; }

    u8 pad78[0x80 - 0x78];
};

class Flashes_Process : public Process_Base
{
public:
    Flashes_Process();
    virtual ~Flashes_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    int AddFlash(const FlashDesc* desc, float scale, const Vector* pos, const Vector* external);
    bool Create(u32 count);
    void Destroy();
    void DeleteFlash(u32 i);

    Flash* m_1c;
    u32 m_count;
};
// FUNCTION: PMR 0x00466720
Flashes_Process::Flashes_Process() : Process_Base(0x128AB8F7, "Flashes")
{
    m_1c = 0;
}

// FUNCTION: PMR 0x00466750 // PSP: Flashes_Process::Destroy()
void Flashes_Process::Destroy()
{
    if (m_1c) {
        operator delete[](m_1c);
        m_1c = 0;
    }
}

// FUNCTION: PMR 0x00466770 // PSP: Flashes_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Flashes_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (u32 i = 0; i < m_count; i++)
            m_1c[i].m_desc = 0;
        m_active = 1;
    }
}

// FUNCTION: PMR 0x004667B0 // PSP: Flashes_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Flashes_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this && m_active)
        m_active = 0;
}

// FUNCTION: PMR 0x004667D0 // PSP: Flashes_Process::DeleteFlash(unsigned int)
void Flashes_Process::DeleteFlash(u32 i)
{
    if (i < m_count)
        m_1c[i].m_desc = 0;
}

// FUNCTION: PMR 0x004667F0 // PSP: Flashes_Process::Shutdown(ProcessManager*)
bool Flashes_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00466800 // PSP: Flashes_Process::Startup(ProcessManager*)
bool Flashes_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00466810
Flashes_Process::~Flashes_Process()
{
    Destroy();
}

void ExtractColorKey(const void* curve, void* state, float t);
void ExtractPointKey(const void* curve, void* state, float t);
// FUNCTION: PMR 0x00466840 // PSP: Flashes_Process::Heartbeat(ProcessManager*)
void Flashes_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        u32 dt = g_iDeltaTimeMS;
        for (u32 i = 0; i < m_count; i++) {
            if (m_1c[i].m_desc) {
                if (m_1c[i].m_68.v) {
                    if (m_1c[i].m_68.v <= dt) {
                        DeleteFlash(i);
                        continue;
                    }
                }
                if (m_1c[i].m_68.v)
                    *(u32*)&m_1c[i].m_68 -= dt;

                ExtractColorKey(m_1c[i].m_desc->m_light, m_1c[i].m_colorState, g_fDeltaTimeMS);
                ExtractPointKey(m_1c[i].m_desc->m_scroll, m_1c[i].m_scrollState, g_fDeltaTimeMS);
                if (m_1c[i].m_desc->m_light->m_index == 5) {
                    m_1c[i].m_34.a = (u8)(m_1c[i].m_34.a * m_1c[i].m_scale);
                } else {
                    m_1c[i].m_34.r = (u8)(m_1c[i].m_34.r * m_1c[i].m_scale);
                    m_1c[i].m_34.g = (u8)(m_1c[i].m_34.g * m_1c[i].m_scale);
                    m_1c[i].m_34.b = (u8)(m_1c[i].m_34.b * m_1c[i].m_scale);
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00466990 // PSP: Flashes_Process::Render(ProcessManager*)
void Flashes_Process::Render(ProcessManager* mgr)
{
    if (m_active) {
        Vector view;
        view = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
        for (u32 i = 0; i < m_count; i++) {
            if (m_1c[i].m_desc && m_1c[i].m_desc->m_enabled) {
                if (view.CompareDistances(*m_1c[i].m_pos, m_1c[i].m_44) == -1)
                    Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(m_1c[i].m_34, (Gfx::BlendMode)m_1c[i].m_desc->m_light->m_index, true);
            }
        }
    }
}

// FUNCTION: PMR 0x00466A30 // PSP: Flashes_Process::AddFlash(Script_Blast*, float, Vector*, Vector*)
int Flashes_Process::AddFlash(const FlashDesc* desc, float scale, const Vector* pos, const Vector* external)
{
    int r = -1;
    if (desc) {
        for (u32 i = 0; i < m_count; i++) {
            if (!m_1c[i].m_desc) {
                m_1c[i].m_desc = desc;
                if (external) {
                    m_1c[i].m_pos = external;
                } else {
                    m_1c[i].m_local = *pos;
                    m_1c[i].m_pos = &m_1c[i].m_local;
                }
                m_1c[i].m_68.v = desc->m_8;
                m_1c[i].m_3c = 1;
                m_1c[i].m_58 = 1;
                m_1c[i].m_scale = scale;
                r = i;
                break;
            }
        }
    }
    return r;
}

void* operator new(size_t size, const char* file, int line);
// FUNCTION: PMR 0x00466AE0 // PSP: Flashes_Process::Create(unsigned int)
bool Flashes_Process::Create(u32 count)
{
    bool r = false;
    Destroy();
    m_1c = (Flash*)operator new(count * sizeof(Flash), __FILE__, 0x51);
    if (m_1c) {
        m_count = count;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00466B30 sym=??_GFlashes_Process@@UAEPAXI@Z
