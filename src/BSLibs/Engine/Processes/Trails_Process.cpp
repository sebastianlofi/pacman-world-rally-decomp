#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#line 9 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Trails_Process.cpp"

class ProcessManager;

struct TrailVec { float x, y, z; float Distance(const TrailVec* o) const;
    TrailVec& operator=(const TrailVec& o) { x = o.x; y = o.y; z = o.z; return *this; } };
struct TrailQuad { u32 m_data[16]; };
struct TrailRec
{
    TrailVec m_a1;
    float m_c;
    TrailVec m_b1;
    float m_1c;
    TrailVec m_a2;
    float m_2c;
    TrailVec m_b2;
    Color m_color;
    int m_life;
    u32 m_44, m_48;
    u16 m_texture;
    u16 m_state;
};

class Trails_Process : public Process_Base
{
public:
    Trails_Process();
    void Destroy();
    virtual ~Trails_Process();
    bool Create(u32 count, u32 fadeTime);
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    void Trail_AddSegment(int* handle, const TrailVec* pos, const TrailVec* side, float w0, float w1, u16 texture, Color color, int life);

    __forceinline void FindFree(int& n)
    {
        n = m_count;
        while (n-- > 0) {
            if (m_next == m_count)
                m_next = 0;
            if (!m_1c[m_next++].m_life) {
                n = m_next - 1;
                return;
            }
        }
    }

    TrailRec* m_1c;
    u32 m_count;
    int m_next;
    int m_fadeTime;
    float m_timer;
};
extern float g_fDeltaTimeSec;

static float Clamp_f32(float v, float lo, float hi);

// FUNCTION: PMR 0x0045ED40 // PSP: Trails_Process::Trails_Process()
Trails_Process::Trails_Process() : Process_Base(0x128B5550, "Trails")
{
    m_1c = 0;
}

// FUNCTION: PMR 0x0045ED70 // PSP: Trails_Process::Destroy()
void Trails_Process::Destroy()
{
    if (m_1c) {
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
}

// FUNCTION: PMR 0x0045ED90 // PSP: Trails_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Trails_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (u32 i = 0; i < m_count; i++)
            m_1c[i].m_life = 0;
        m_timer = 0.0f;
        m_next = 0;
        m_active = 1;
    }
}

// FUNCTION: PMR 0x0045EDD0 // PSP: Trails_Process::Heartbeat(ProcessManager*)
void Trails_Process::Heartbeat(ProcessManager* mgr)
{
    if (m_active) {
        int dt = g_iDeltaTimeMS ;
        for (u32 i = 0; i < m_count; i++) {
            int life = m_1c[i].m_life;
            if (life > 0) {
                m_1c[i].m_life = life - dt;
                if (m_1c[i].m_life <= 0) {
                    m_1c[i].m_life = 0;
                } else if (m_1c[i].m_life < m_fadeTime) {
                    u8 alpha = (m_1c[i].m_life << 7) / m_fadeTime;
                    if (alpha < m_1c[i].m_color.a)
                        m_1c[i].m_color.a = alpha;
                }
            }
        }
        if (m_timer > 0.06666667f)
            m_timer -= 0.06666667f;
        m_timer += g_fDeltaTimeSec;
    }
}

// FUNCTION: PMR 0x0045EE70 // PSP: Trails_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Trails_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this && m_active)
        m_active = 0;
}

// FUNCTION: PMR 0x0045EE90 // PSP: Trails_Process::Shutdown(ProcessManager*)
bool Trails_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0045EEA0 // PSP: Trails_Process::Startup(ProcessManager*)
bool Trails_Process::Startup(ProcessManager* mgr)
{
    if (0)
        Clamp_f32(0.0f, 0.0f, 0.0f);
    return true;
}

// FUNCTION: PMR 0x0045EEB0 // PSP: Trails_Process::~Trails_Process() (Destroy inlined)
Trails_Process::~Trails_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0045EF10 // PSP: Trails_Process::Create(unsigned int, unsigned int)
bool Trails_Process::Create(u32 count, u32 fadeTime)
{
    bool r = false;
    if (m_1c) {
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
    m_1c = (TrailRec*)sbi::Memory::Allocate(count * sizeof(TrailRec), __FILE__, 0x53, 0x20);
    if (m_1c) {
        m_count = count;
        m_fadeTime = fadeTime;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0045EF70 // PSP: Trails_Process::Render(ProcessManager*)
void Trails_Process::Render(ProcessManager*)
{
    if (m_active) {
        u16 texture = 0xFFFF;
        u32 n = 0;
        TrailQuad* out = 0;
        for (u32 i = 0; i < m_count; i++) {
            if (m_1c[i].m_life > 0 && m_1c[i].m_state) {
                if (texture != m_1c[i].m_texture) {
                    if (n) {
                        Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(n);
                        n = 0;
                    }
                    out = (TrailQuad*)Singleton<Gfx::GFX_Base>::pSingleton->BeginGroup_QuadFlat(m_1c[i].m_texture, (Gfx::BlendMode)5);
                    if (!out)
                        return;
                    texture = m_1c[i].m_texture;
                }
                *out = *(TrailQuad*)&m_1c[i];
                out++;
                n++;
            }
        }
        if (n)
            Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(n);
    }
}

// FUNCTION: PMR 0x0045F060 // PSP: Trails_Process::Trail_AddSegment(int*, Vector*, Vector*, float, float, unsigned short, Color, unsigned int)
void Trails_Process::Trail_AddSegment(int* handle, const TrailVec* pos, const TrailVec* side, float w0, float w1, u16 texture, Color color, int life)
{
    int h = *handle;
    int l = life << 4;
    int cur;
    if ((u32)h < 0xFFFFFFFF) {
        if (m_timer > (1.0f / 15.0f)) {
            cur = h;
            if (m_1c[h].m_state == 1) {
                FindFree(cur);
                if (!cur) {
                    *handle = -1;
                    return;
                }
                m_1c[cur].m_life = l;
                m_1c[cur].m_texture = texture;
                m_1c[cur].m_color = color;
                m_1c[cur].m_c = m_1c[h].m_1c;
                m_1c[cur].m_a1 = m_1c[h].m_a2;
                m_1c[cur].m_b1 = m_1c[h].m_b2;
            }
            m_1c[cur].m_a2.x = w1 * side->z + pos->x;
            m_1c[cur].m_a2.y = pos->y;
            m_1c[cur].m_a2.z = pos->z - w1 * side->x;
            m_1c[cur].m_b2.x = pos->x - w0 * side->z;
            m_1c[cur].m_b2.y = pos->y;
            m_1c[cur].m_b2.z = w0 * side->x + pos->z;
            float d = m_1c[cur].m_a1.Distance(&m_1c[cur].m_a2) * 0.5f;
            m_1c[cur].m_1c = d + m_1c[cur].m_c;
            if (m_1c[cur].m_c >= 16.0f) {
                m_1c[cur].m_c -= 16.0f;
                m_1c[cur].m_1c -= 16.0f;
            }
            m_1c[cur].m_state = 1;
            *handle = cur;
        }
    } else {
        FindFree(cur);
        if (!cur) {
            *handle = -1;
            return;
        }
        m_1c[cur].m_state = 0;
        m_1c[cur].m_life = l;
        m_1c[cur].m_texture = texture;
        m_1c[cur].m_color = color;
        m_1c[cur].m_c = 0;
        m_1c[cur].m_a1.x = w1 * side->z + pos->x;
        m_1c[cur].m_a1.y = pos->y;
        m_1c[cur].m_a1.z = pos->z - w1 * side->x;
        m_1c[cur].m_b1.x = pos->x - w0 * side->z;
        m_1c[cur].m_b1.y = pos->y;
        m_1c[cur].m_b1.z = w0 * side->x + pos->z;
        *handle = cur;
    }
}

// FUNCTION: PMR 0x0045F320 sym=??_GTrails_Process@@UAEPAXI@Z

// FUNCTION: PMR 0x0045F350 // STANDIN: emitted through a dead if (0) reference in Startup
static float Clamp_f32(float v, float lo, float hi)
{
    if (v >= hi)
        return hi;
    if (v <= lo)
        return lo;
    return v;
}
