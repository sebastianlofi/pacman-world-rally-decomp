#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#line 5 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\LensFlare_Process.cpp"

class ProcessManager;
class ProcessManager { public: Process_Base* GetProcess(u32 id); };

#include <math.h>
#include "pmr/Singleton.h"
#include "pmr/Matrix.h"
#include "pmr/GFX_Base.h"
#include "pmr/Color.h"

struct LfQuad { float x, y, size, angle; };   // CreateSpriteRotated's record (a Gfx::Flat sprite)
struct LfLight { Color m_color; u8 m_index; u8 pad5[3]; float m_scale; };
struct LfElem { Color m_color; u32 m_tex; u8 m_mode; u8 pad9[3]; float m_size; float m_offset; };
struct LfDef
{
    u32 m_count;
    LfElem* m_elems;
    float m_near;
    float m_far;
    u8 m_10;
    u8 m_hasLight;
    u8 pad12[2];
    LfLight* m_light;
};

struct LensFlareRec
{
    LfDef* m_def;
    const Vector* m_pos;
    u8 pad8[8];
    Vector m_local;
    u8 m_visible;
    u8 pad21[0x30 - 0x21];
};

bool LensFlare_BuildScreenXY(const Vector& v, float cx, float cy, int w, int h, const LfDef* range,
                            float* outX, float* outY, float* outSize, int* dx, int* dy);

class LensFlare_Process : public Process_Base
{
public:
    LensFlare_Process();
    virtual ~LensFlare_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    bool Create(u32 count);
    void Destroy();
    int Add(LfDef* def, const Vector* pos, const Vector* external);
    void Delete(int h);
    void SetDrawMode(int h, char visible);
    LensFlareRec* m_1c;
    Process_Base* m_collisions;
    u32 m_count;
    u32 m_used;
    u32 m_cursor;
};

// FUNCTION: PMR 0x00464EF0 // PSP: LensFlare_Process::LensFlare_Process()
LensFlare_Process::LensFlare_Process() : Process_Base(0x128AB8F4, "LensFlare")
{
    m_1c = 0;
}

// FUNCTION: PMR 0x00464F20 // PSP: LensFlare_Process::Destroy()
void LensFlare_Process::Destroy()
{
    if (m_1c) {
        sbi::Memory::Deallocate(m_1c);
        m_1c = 0;
    }
}

// FUNCTION: PMR 0x00464F40 // PSP: LensFlare_Process::ProcessAdded(ProcessManager*, Process_Base*)
void LensFlare_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (u32 i = 0; i < m_count; i++)
            m_1c[i].m_def = 0;
        m_used = 0;
        m_cursor = 1;
        m_collisions = mgr->GetProcess(0x129936DD);
        m_active = 1;
    } else if (p->m_id == 0x129936DD) {
        m_collisions = p;
    }
}

// FUNCTION: PMR 0x00464FB0 // PSP: LensFlare_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void LensFlare_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        m_collisions = 0;
        m_active = 0;
    } else if (p->m_id == 0x129936DD) {
        m_collisions = 0;
    }
}

// FUNCTION: PMR 0x00464FE0 // PSP: LensFlare_Process::Delete(int)
void LensFlare_Process::Delete(int h)
{
    if (h != -1) {
        m_1c[h].m_def = 0;
        m_used = 0;
        for (u32 i = 0; i < m_count; i++)
            if (m_1c[i].m_def)
                m_used = i + 1;
    }
}

// FUNCTION: PMR 0x00465030 // PSP: LensFlare_Process::SetDrawMode(int, char)
void LensFlare_Process::SetDrawMode(int h, char visible)
{
    if (h != -1)
        m_1c[h].m_visible = visible;
}

// FUNCTION: PMR 0x00465050 // PSP: LensFlare_Process::Shutdown(ProcessManager*)
bool LensFlare_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00465060 // PSP: LensFlare_Process::Startup(ProcessManager*)
bool LensFlare_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x00465070
LensFlare_Process::~LensFlare_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x004650D0 // PSP: LensFlare_Process::Create(unsigned int)
bool LensFlare_Process::Create(u32 count)
{
    bool r = false;
    Destroy();
    m_1c = (LensFlareRec*)sbi::Memory::Allocate(count * sizeof(LensFlareRec), __FILE__, 0x4E, 0x20);
    if (m_1c) {
        m_count = count;
        r = true;
    }
    return r;
}

#pragma warning(disable : 4102)
#define LF_L5(p) p##0:; p##1:; p##2:; p##3:; p##4:;
#define LF_L25(p) LF_L5(p##a) LF_L5(p##b) LF_L5(p##c) LF_L5(p##d) LF_L5(p##e)
#define LF_PAD65 LF_L25(lfpa) LF_L25(lfpb) LF_L5(lfpc0) LF_L5(lfpc1) LF_L5(lfpc2)

// FUNCTION: PMR 0x00465120 // STANDIN: 65 dead labels (scheduler chunk cut) + one-trip loop around the fimul
void LensFlare_Process::Render(ProcessManager*)
{
    if (!m_active)
        return;
    Vector cam;
    cam = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();
    Vector a, b, c;
    Singleton<Gfx::GFX_Base>::pSingleton->GetCameraOrientation(&a, &b, &c);
    Matrix m;
    m.m[2][3] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[0][3] = 0.0f;
    ((Vector_Base*)m.m[3])->Zero();
    m.m[0][0] = c.x;
    m.m[1][0] = c.y;
    m.m[2][0] = c.z;
    m.m[0][1] = b.x;
    m.m[1][1] = b.y;
    m.m[2][1] = b.z;
    m.m[0][2] = a.x;
    m.m[1][2] = a.y;
    m.m[2][2] = a.z;
    m_cursor++;
    if (m_cursor > m_used)
        m_cursor = 0;
    for (u32 i = 0; i < m_used; i++) {
        LensFlareRec* rec = &m_1c[i];
        if (!rec->m_def)
            continue;
        Vector pos;
        pos = *m_1c[i].m_pos;
        Vector d;
        d.Sub(cam, pos);
        Vector v;
        v.Transform(d, m);
        float sx, sy, size;
        int dx, dy;
        v.z = v.z * -1.0f;
        if (v.z > 0.0f && v.z < m_1c[i].m_def->m_far
            && LensFlare_BuildScreenXY(v, 320.0f, 240.0f, 640, 480, m_1c[i].m_def, &sx, &sy, &size, &dx, &dy)) {
            float f = (sy - sqrtf((float)(dx * dx + dy * dy))) * 0.004166667f;
            if (f > 0.0f && m_1c[i].m_visible) {
                f *= size;
                if (m_1c[i].m_def->m_hasLight) {
                    LfLight* l = m_1c[i].m_def->m_light;
                    Color col = l->m_color;
                    float s = f * l->m_scale * 0.0078125f;
                    if (s < 0.0f)
                        s = 0.0f;
                    u8 index = l->m_index;
                    if (index < 4) {
                        u32 r = (u32)(col.r * s);
                        u32 g = (u32)(col.g * s);
                        u32 bl = (u32)(col.b * s);
                        col.r = r > 0xFF ? 0xFF : r;
                        col.g = g > 0xFF ? 0xFF : g;
                        col.b = bl > 0xFF ? 0xFF : bl;
                    } else {
                        u32 al = (u32)(col.a * s);
                        col.a = al > 0xFF ? 0xFF : al;
                    }
                    Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(col, (Gfx::BlendMode)index, true);
                }
                f *= 0.0078125f;
                for (u32 j = 0; j < m_1c[i].m_def->m_count; j++) {
                    LfElem* e = &m_1c[i].m_def->m_elems[j];
                    Vector xy;
                    xy.x = (float)dx * e->m_offset + 320.0f;
                    Gfx::GFX_Base* r = Singleton<Gfx::GFX_Base>::pSingleton;
                    LF_PAD65
                    float w = (float)(int)Singleton<Gfx::GFX_Base>::pSingleton->GetViewportWidth() * 0.0015625f;
                    xy.y = r->GetViewportRelativeAspect() * w;
                    for (int k = 0; k < 1; k++)
                        xy.y *= (float)dy;
                    xy.y = 240.0f - xy.y * e->m_offset;
                    Color col = e->m_color;
                    if (m_1c[i].m_def->m_elems[j].m_mode < 4) {
                        u32 cr = (u32)(col.r * f);
                        u32 cg = (u32)(col.g * f);
                        u32 cb = (u32)(col.b * f);
                        col.r = cr > 0xFF ? 0xFF : cr;
                        col.g = cg > 0xFF ? 0xFF : cg;
                        col.b = cb > 0xFF ? 0xFF : cb;
                    } else {
                        u32 ca = (u32)(col.a * f);
                        col.a = ca > 0xFF ? 0xFF : ca;
                    }
                    LfQuad* q = (LfQuad*)Singleton<Gfx::GFX_Base>::pSingleton->CreateSpriteRotated(1, e->m_tex, col, (Gfx::BlendMode)e->m_mode, 10, false);
                    q->x = xy.x;
                    q->y = xy.y;
                    q->size = e->m_size;
                    q->angle = 0.0f;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x00465700 // PSP: LensFlare_Process::Add(Script_Flare*, Vector*, Vector*)
int LensFlare_Process::Add(LfDef* def, const Vector* pos, const Vector* external)
{
    int r = -1;
    if (def) {
        bool added = false;
        u32 i;
        for (i = 0; !added; i++) {
            if (i >= m_count)
                break;
            if (m_1c[i].m_def == 0) {
                if (external) {
                    m_1c[i].m_pos = external;
                } else {
                    m_1c[i].m_local = *pos;
                    m_1c[i].m_pos = &m_1c[i].m_local;
                }
                m_1c[i].m_def = def;
                m_1c[i].m_visible = 0;
                added = true;
                r = i;
            }
        }
        if (added && i >= m_used)
            m_used = i + 1;
    }
    return r;
}

// FUNCTION: PMR 0x00465780 sym=??_GLensFlare_Process@@UAEPAXI@Z
