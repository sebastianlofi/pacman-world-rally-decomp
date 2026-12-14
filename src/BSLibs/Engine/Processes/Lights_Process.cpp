#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Vector.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#line 9 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Lights_Process.cpp"

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };
struct Script_ColorKey_ARRAY { u32 m_count; void* m_keys; };
struct Script_F32Key_ARRAY { u32 m_count; void* m_keys; };
struct ColorFrame { u8 pad0[0x24]; Color m_color; u8 pad28[0x2C - 0x28]; u8 m_dirty; u8 pad2d[0x30 - 0x2D]; };
struct F32Frame { u8 m_data[0x10]; };
void ExtractColorKey(Script_ColorKey_ARRAY* keys, ColorFrame* frame, float dt);
extern "C" void ExtractF32Key(Script_F32Key_ARRAY* keys, F32Frame* frame, float dt);
extern u32 g_iDeltaTimeMS;
extern float g_fDeltaTimeMS;

struct LightDef
{
    u8 m_flags[4];
    u32 m_minTime;
    u32 m_maxTime;
    Script_F32Key_ARRAY m_radius;
    Script_ColorKey_ARRAY m_color;
};
extern "C" u32 RandomAdd_s32(u32 lo, u32 hi);
struct LightRec
{
    Vector m_local;
    ColorFrame m_colorFrame;
    union {
        F32Frame m_radiusFrame;
        float m_radius;
    };
    u8 m_50;
    u8 pad51[0x60 - 0x51];
    union { const u8* m_name; const LightDef* m_def; };
    const Vector* m_pos;
    u8 pad68[4];
    u32 m_period;
    u8 pad70[8];
    float m_rate;
    u8 pad7c[4];
};

class Lights_Process : public Process_Base
{
public:
    Lights_Process();
    virtual ~Lights_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void DeleteLight(int i);
    void SetTexture(u16 texture);
    void Submit(const Vector* culler);
    int AddLight(const LightDef* def, const Vector* pos, const Vector* external);
    bool Create(u32 count);
    void Destroy();
    LightRec* m_1c;
    Process_Base* m_world;
    int m_count;
    u16 m_28;
};
// FUNCTION: PMR 0x00464A00 // PSP: Lights_Process::Lights_Process()
Lights_Process::Lights_Process() : Process_Base(0x128AB8F9, "Lights")
{
    m_1c = 0;
    m_28 = 0;
}

// FUNCTION: PMR 0x00464A30 // PSP: Lights_Process::Destroy()
void Lights_Process::Destroy()
{
    if (m_1c) {
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
}

// FUNCTION: PMR 0x00464A50 // PSP: Lights_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Lights_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (int i = 0; i < m_count; i++)
            m_1c[i].m_def = 0;
        m_world = mgr->GetProcess(0x128C8D77);
        m_active = 1;
    } else if (p->m_id == 0x128C8D77) {
        m_world = p;
    }
}

// FUNCTION: PMR 0x00464AB0 // PSP: Lights_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Lights_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_world = 0;
        m_active = 0;
    } else if (p->m_id == 0x128C8D77) {
        m_world = 0;
    }
}

// FUNCTION: PMR 0x00464AE0 // PSP: Lights_Process::SetTexture(unsigned short)
void Lights_Process::SetTexture(u16 texture)
{
    m_28 = texture;
}

// FUNCTION: PMR 0x00464AF0 // PSP: Lights_Process::DeleteLight(int)
void Lights_Process::DeleteLight(int i)
{
    if (i >= 0 && i < m_count)
        m_1c[i].m_def = 0;
}

// FUNCTION: PMR 0x00464B10 // PSP: Lights_Process::Shutdown(ProcessManager*)
bool Lights_Process::Shutdown(ProcessManager* mgr)
{
    for (int i = 0; i < m_count; i++)
        m_1c[i].m_def = 0;
    return true;
}

// FUNCTION: PMR 0x00464B40 // PSP: Lights_Process::Startup(ProcessManager*)
bool Lights_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00464B50
Lights_Process::~Lights_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x00464BB0 // PSP: Lights_Process::Create(unsigned int)
bool Lights_Process::Create(u32 count)
{
    bool r = false;
    Destroy();
    m_1c = (LightRec*)sbi::Memory::Allocate(count * sizeof(LightRec), __FILE__, 0x52, 0x20);
    if (m_1c) {
        m_count = count;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x00464C00 // PSP: Lights_Process::Heartbeat(ProcessManager*)
void Lights_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        u32 dt = g_iDeltaTimeMS;
        for (int i = 0; i < m_count; i++) {
            if (m_1c[i].m_def) {
                if (m_1c[i].m_period && m_1c[i].m_period <= dt) {
                    DeleteLight(i);
                } else {
                    if (m_1c[i].m_period)
                        m_1c[i].m_period -= dt;
                    ExtractColorKey((Script_ColorKey_ARRAY*)&m_1c[i].m_def->m_color, &m_1c[i].m_colorFrame, g_fDeltaTimeMS * m_1c[i].m_rate);
                    ExtractF32Key((Script_F32Key_ARRAY*)&m_1c[i].m_def->m_radius, &m_1c[i].m_radiusFrame, g_fDeltaTimeMS * m_1c[i].m_rate);
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00464CD0 // PSP: Lights_Process::Render(ProcessManager*)
void Lights_Process::Render(ProcessManager*)
{
    if (m_active) {
        Vector view;
        view = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
        for (int i = 0; i < m_count; i++) {
            if (m_1c[i].m_name && m_1c[i].m_name[3]) {
                if (view.Distance(*m_1c[i].m_pos) <= m_1c[i].m_radius)
                    Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(m_1c[i].m_colorFrame.m_color, (Gfx::BlendMode)m_1c[i].m_name[2], true);
            }
        }
    }
}

// FUNCTION: PMR 0x00464D70
void Lights_Process::Submit(const Vector* culler)
{
    for (int i = 0; i < m_count; i++) {
        if (m_1c[i].m_name && m_1c[i].m_name[0]) {
            if (culler->CompareDistances(*m_1c[i].m_pos, m_1c[i].m_radius) != 1)
                Singleton<Gfx::GFX_Base>::pSingleton->AddPointLight(m_1c[i].m_colorFrame.m_color, *m_1c[i].m_pos, m_1c[i].m_radius);
        }
    }
}

// FUNCTION: PMR 0x00464DF0 // PSP: Lights_Process::AddLight(Script_Light*, Vector*, Vector*)
int Lights_Process::AddLight(const LightDef* def, const Vector* pos, const Vector* external)
{
    int r = -1;
    for (int i = 0; i < m_count; i++) {
        if (!m_1c[i].m_def) {
            m_1c[i].m_def = def;
            if (external) {
                m_1c[i].m_pos = external;
            } else {
                m_1c[i].m_local = *pos;
                m_1c[i].m_pos = &m_1c[i].m_local;
            }
            m_1c[i].m_period = RandomAdd_s32(def->m_minTime, def->m_maxTime);
            m_1c[i].m_rate = 1.0f;
            if (def->m_minTime && def->m_maxTime)
                m_1c[i].m_rate = 1.0f / ((float)m_1c[i].m_period / (float)def->m_minTime);
            m_1c[i].m_50 = 1;
            m_1c[i].m_colorFrame.m_dirty = 1;
            r = i;
            break;
        }
    }
    return r;
}

// FUNCTION: PMR 0x00464ED0 sym=??_GLights_Process@@UAEPAXI@Z
