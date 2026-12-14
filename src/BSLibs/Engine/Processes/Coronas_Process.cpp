#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Vector.h"
#include "pmr/Process_Base.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"
#include "pmr/TimeHandler.h"
#include "pmr/ThingManager_Process.h"
#include "pmr/ViewSize.h"
#line 12 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\Coronas_Process.cpp"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

struct CoronaDef
{
    u32 m_texture;
    u8 m_mode;
    u8 m_spin;
    u8 pad6[2];
    float m_size;
    u8 padc[8];
    u32 m_flareKey;
    int m_spinRate;
    u8 m_occlude;
    u8 pad1d[3];
    float m_range;
};
struct CoronaRec
{
    CoronaDef* m_def;
    u8 pad4[0xC];
    Vector m_pos;
    u8 pad20[0x44 - 0x20];
    Color m_color;
    u8 pad48[4];
    u8 m_visible;
    u8 pad4d[3];
    int m_flare;
    u32 m_54;
    u8 m_58;
    u8 m_flags;
    u8 pad5a[6];
};
class LensFlare_Process { public: int Add(__w64 unsigned int key, const Vector* pos, const Vector* external); void SetDrawMode(int h, u8 v); };
struct CoronaQuad { float x, y, size, angle; };
#define DEG2RAD(a) ((a) * 0.017453292f)
class Collisions_Process { public: bool RayHitsTerrainAndObjects(u32 mask, const Vector* from, const Vector* dir, float* frac, void* hit, u32 flags, bool fast); };
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

struct C469C70_Time
{
    u32 m_v;
    C469C70_Time& operator+=(u32 d) { m_v += d; return *this; }
    C469C70_Time& operator-=(u32 d) { m_v -= d; return *this; }
};
struct C469C70_Anim { u8 pad[6]; u16 m_length; u8 pad8[4]; u8 m_keys[4]; };
extern "C" void ExtractColorKey(const void* keys, void* out, float t);
struct C469C70_Channel
{
    C469C70_Anim* m_anim;
    u8 pad4[PMR_VIEW_SIZE(0x1C, 0x28)];
    u8 m_value[0x2C];
    u8 m_dirty;
    u8 pad4d[7];
    C469C70_Time m_time;
    u8 m_playing;
    u8 pad59[7];
};

class Coronas_Process : public Process_Base
{
public:
    Coronas_Process();
    virtual ~Coronas_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    int AddCorona(CoronaDef* def, const Vector* pos, u8 flags);
    bool Create(u32 count);
    void Destroy();

    union { CoronaRec* m_1c; C469C70_Channel* m_channels; };
    ProcessManager* m_mgr;
    Collisions_Process* m_coll;
    LensFlare_Process* m_flares;
    u32 m_capacity;
    u32 m_count;
    u32 m_cursor;
    CoronaRec& Rec(u32 i) { CoronaRec** recs = &m_1c; return (*recs)[i]; }
};
#if !defined(_MSC_VER)
static_assert(sizeof(C469C70_Channel) == sizeof(CoronaRec) && __builtin_offsetof(C469C70_Channel, m_value) == __builtin_offsetof(CoronaRec, pad20)
              && __builtin_offsetof(C469C70_Channel, m_dirty) == __builtin_offsetof(CoronaRec, m_visible)
              && __builtin_offsetof(C469C70_Channel, m_time) == __builtin_offsetof(CoronaRec, m_54)
              && __builtin_offsetof(C469C70_Channel, m_playing) == __builtin_offsetof(CoronaRec, m_58), "Heartbeat's channel view of a CoronaRec");
#endif

// FUNCTION: PMR 0x00469B90 // PSP: Coronas_Process::Coronas_Process()
Coronas_Process::Coronas_Process() : Process_Base(0x128AB8F2, "Coronas")
{
    m_1c = 0;
}

// FUNCTION: PMR 0x00469BC0 // PSP: Coronas_Process::Destroy()
void Coronas_Process::Destroy()
{
    if (m_1c) {
        operator delete[]((void*)m_1c);
        m_1c = 0;
    }
}
// FUNCTION: PMR 0x00469BE0 // PSP: Coronas_Process::ProcessAdded(ProcessManager*, Process_Base*)
void Coronas_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_mgr = mgr;
        m_count = 0;
        m_cursor = 0;
        m_coll = (Collisions_Process*)mgr->GetProcess(0x129936DD);
        m_flares = (LensFlare_Process*)mgr->GetProcess(0x128AB8F4);
        m_active = 1;
    } else {
        switch (p->m_id) {
        case 0x128AB8F4:
            m_flares = (LensFlare_Process*)p;
            break;
        case 0x129936DD:
            m_coll = (Collisions_Process*)p;
            break;
        }
    }
}

// FUNCTION: PMR 0x00469C40 // PSP: Coronas_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void Coronas_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_coll = 0;
        m_active = 0;
    } else if (p->m_id == 0x129936DD) {
        m_coll = 0;
    }
}

// FUNCTION: PMR 0x00469C70 // PSP: Coronas_Process::Heartbeat(ProcessManager*)
void Coronas_Process::Heartbeat(ProcessManager*)
{
    if (m_active) {
        u32 dt = g_iDeltaTimeMS;
        for (u32 i = 0; i < m_count; i++) {
            if (m_channels[i].m_playing) {
                if (m_channels[i].m_time.m_v < m_channels[i].m_anim->m_length) {
                    m_channels[i].m_dirty = 1;
                    m_channels[i].m_time += dt;
                    ExtractColorKey(m_channels[i].m_anim->m_keys, m_channels[i].m_value, (float)m_channels[i].m_time.m_v);
                }
            } else if (m_channels[i].m_time.m_v) {
                m_channels[i].m_dirty = 1;
                if (dt < m_channels[i].m_time.m_v) {
                    m_channels[i].m_time -= dt;
                    ExtractColorKey(m_channels[i].m_anim->m_keys, m_channels[i].m_value, (float)m_channels[i].m_time.m_v);
                } else {
                    m_channels[i].m_time.m_v = 0;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00469D80 // PSP: Coronas_Process::Render(ProcessManager*)
void Coronas_Process::Render(ProcessManager* mgr)
{
    if (!m_active)
        return;
    Vector cam;
    cam = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
    m_cursor++;
    if (m_cursor > m_count)
        m_cursor = 0;
    for (u32 i = 0; i < m_count; i++) {
        float half = m_1c[i].m_def->m_size * 0.5f;
        int occlude = m_1c[i].m_def->m_occlude;
        Vector scr;
        Singleton<Gfx::GFX_Base>::pSingleton->WorldTo2DSpace(m_1c[i].m_pos, &scr);
        if (scr.w >= 0.0f || scr.x < -half || scr.y < -half || half + 640.0f < scr.x || half + 480.0f < scr.y) {
            m_1c[i].m_54 = 0;
        } else {
            CoronaRec* r = &m_1c[i];
            if (m_1c[i].m_flags) {
                float d = cam.Distance(r->m_pos);
                r = &m_1c[i];
                if (d > m_1c[i].m_def->m_range) {
                    r->m_58 = 0;
                    goto flare;
                }
                if (!occlude) {
                    r->m_58 = 1;
                    goto flare;
                }
            } else if (!occlude)
                goto flare;
            if (i == m_cursor) {
                Vector dir;
                dir.Sub(r->m_pos, cam);
                float frac = 1.0f;
                m_1c[i].m_58 = 1;
                if (m_coll) {
                    u32 mask = ((ThingManager_Process*)mgr->GetProcess(0x128ABB0F))->GetDOMMaskDefault(1);
                    if (m_coll->RayHitsTerrainAndObjects(mask, &cam, &dir, &frac, 0, 0, 0))
                        m_1c[i].m_58 = 0;
                }
            }
        flare:
            if (m_flares && m_1c[i].m_def->m_flareKey)
                m_flares->SetDrawMode(m_1c[i].m_flare, m_1c[i].m_58);
            if (m_1c[i].m_54 || m_1c[i].m_58) {
                CoronaDef* def = m_1c[i].m_def;
                float angle = 0.0f;
                CoronaRec* r = &m_1c[i];
                if (def->m_spin) {
                    def = Rec(i).m_def;
                    r = &Rec(i);
                    angle = (scr.x - (float)(int)Singleton<Gfx::GFX_Base>::pSingleton->GetDisplayWidth()) * DEG2RAD((float)def->m_spinRate * -0.25f);
                }
                CoronaQuad* q = (CoronaQuad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, def->m_texture, r->m_color, (Gfx::BlendMode)def->m_mode, 10, false);
                q->x = scr.x;
                q->y = scr.y;
                q->size = m_1c[i].m_def->m_size;
                q->angle = angle;
            }
        }
    }
}

// FUNCTION: PMR 0x0046A020 // PSP: Coronas_Process::AddCorona(Script_Corona*, Vector*, char)
int Coronas_Process::AddCorona(CoronaDef* def, const Vector* pos, u8 flags)
{
    int r = -1;
    if (m_active) {
        u32 i = m_count;
        if (i < m_capacity && def) {
            m_1c[i].m_def = def;
            m_1c[i].m_pos = *pos;
            m_1c[i].m_flare = -1;
            m_1c[i].m_58 = 0;
            m_1c[i].m_54 = 0;
            m_1c[i].m_visible = 1;
            m_1c[i].m_flags = flags;
            if (def->m_flareKey && m_flares)
                m_1c[i].m_flare = m_flares->Add(def->m_flareKey, 0, pos);
            r = m_count++;
        }
    }
    return r;
}

// FUNCTION: PMR 0x0046A0D0 // PSP: Coronas_Process::Shutdown(ProcessManager*)
bool Coronas_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A0E0 // PSP: Coronas_Process::Startup(ProcessManager*)
bool Coronas_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A0F0
Coronas_Process::~Coronas_Process()
{
    Destroy();
}

void* operator new(size_t size, const char* file, int line);
// FUNCTION: PMR 0x0046A120 // PSP: Coronas_Process::Create(unsigned int)
bool Coronas_Process::Create(u32 count)
{
    bool r = false;
    Destroy();
    m_1c = (CoronaRec*)operator new(count * sizeof(CoronaRec), __FILE__, 0x52);
    if (m_1c) {
        m_capacity = count;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0046A170 sym=??_GCoronas_Process@@UAEPAXI@Z
