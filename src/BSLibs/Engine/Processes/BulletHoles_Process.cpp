#include "pmr/types.h"
#include "pmr/Memory.h"
#include "pmr/Process_Base.h"
#include "pmr/TimeHandler.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#line 8 "C:\\Projects_PMR\\BSLibs\\Engine\\Processes\\BulletHoles_Process.cpp"

class ProcessManager;
class Process_Serializer;
struct WGX_TileQuadrant;

struct BulletVertex { float x, y, z, u; };
struct BulletQuad { BulletVertex m_v[3]; float x, y, z; u8 m_rgb[3]; u8 m_alpha; };
struct BulletXYZ { float x, y, z; BulletXYZ& operator=(const BulletXYZ& o) { x = o.x; y = o.y; z = o.z; return *this; } };
struct BulletHole
{
    BulletQuad m_quad;
    int m_life;
    u16 m_texture;
    u8 pad46[2];
    u32 m_48;
    BulletXYZ& Corner(int k) { return *(BulletXYZ*)((u8*)this + k * 0x10); }   // vertex k position (k = 3: m_quad.x/y/z)
};
class __declspec(align(16)) Vector_Base : public BulletXYZ
{
public:
    void Add(const Vector_Base* a, const Vector_Base* b);
    void Sub(const Vector_Base* a, const Vector_Base* b);
    void operator*=(float s);
    float w;
};
class __declspec(align(16)) BulletVec : public Vector_Base { public: BulletVec(); };
struct BulletMat { Vector_Base m_right, m_up, m_fwd, m_pos; };
extern "C" u8 RandomNumberGenerator_GetRandomInteger(int lo, int hi);
class BulletHoles_Process : public Process_Base
{
public:
    BulletHoles_Process();
    virtual ~BulletHoles_Process();
    virtual void ProcessAdded(ProcessManager* mgr, Process_Base* p);
    virtual void Heartbeat(ProcessManager* mgr);
    virtual void Render(ProcessManager* mgr);
    virtual bool Shutdown(ProcessManager* mgr);
    virtual bool Startup(ProcessManager* mgr);
    virtual void ProcessRemoved(ProcessManager* mgr, Process_Base* p);
    void AddBulletHole(const BulletMat* m, float size, u16 texture, u32 mode, u32 color, int life, bool flip);
    BulletHole& Hole(u32 i) { return m_holes[i]; }
    bool Create(u32 count, int fadeTime);
    void Destroy();
    BulletHole* m_holes;
    int m_20;

    u32 m_count;
    int m_fadeTime;
};
// FUNCTION: PMR 0x0046A190 // PSP: BulletHoles_Process::BulletHoles_Process()
BulletHoles_Process::BulletHoles_Process() : Process_Base(0x128AB8F1, "BulletHoles")
{
    m_holes = 0;
}

// FUNCTION: PMR 0x0046A1C0 // PSP: BulletHoles_Process::Destroy()
void BulletHoles_Process::Destroy()
{
    if (m_holes) {
        operator delete[](m_holes);
        m_holes = 0;
    }
}

// FUNCTION: PMR 0x0046A1E0 // PSP: BulletHoles_Process::ProcessAdded(ProcessManager*, Process_Base*)
void BulletHoles_Process::ProcessAdded(ProcessManager* mgr, Process_Base* p)
{
    if (p == this) {
        for (u32 i = 0; i < m_count; i++)
            m_holes[i].m_life = 0;
        m_20 = 1;
        m_active = 1;
    }
}

// FUNCTION: PMR 0x0046A220 // PSP: BulletHoles_Process::Heartbeat(ProcessManager*)
void BulletHoles_Process::Heartbeat(ProcessManager* mgr)
{
    int dt = g_iDeltaTimeMS ;
    for (u32 i = 0; i < m_count; i++) {
        if (Hole(i).m_life > 0) {
            Hole(i).m_life -= dt;
            if (Hole(i).m_life <= 0) {
                Hole(i).m_life = 0;
            } else if (Hole(i).m_life < m_fadeTime) {
                u8 a = (u8)((Hole(i).m_life << 7) / m_fadeTime);
                if (a < Hole(i).m_quad.m_alpha)
                    Hole(i).m_quad.m_alpha = a;
            }
        }
    }
}

// FUNCTION: PMR 0x0046A2C0 // PSP: BulletHoles_Process::ProcessRemoved(ProcessManager*, Process_Base*)
void BulletHoles_Process::ProcessRemoved(ProcessManager* mgr, Process_Base* p)
{
    if (p == this && m_active)
        m_active = 0;
}

// FUNCTION: PMR 0x0046A2E0 // PSP: BulletHoles_Process::Shutdown(ProcessManager*)
bool BulletHoles_Process::Shutdown(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A2F0 // PSP: BulletHoles_Process::Startup(ProcessManager*)
bool BulletHoles_Process::Startup(ProcessManager* mgr)
{
    return true;
}

// FUNCTION: PMR 0x0046A300
BulletHoles_Process::~BulletHoles_Process()
{
    Destroy();
}

// FUNCTION: PMR 0x0046A330 // PSP: BulletHoles_Process::Render(ProcessManager*)
void BulletHoles_Process::Render(ProcessManager* mgr)
{
    u16 texture = 0xFFFF;
    u32 n = 0;
    BulletQuad* out = 0;
    for (u32 i = 0; i < m_count; i++) {
        if (m_holes[i].m_life > 0) {
            if (texture != m_holes[i].m_texture) {
                if (n) {
                    Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(n);
                    n = 0;
                }
                out = (BulletQuad*)Singleton<Gfx::GFX_Base>::pSingleton->BeginGroup_QuadFlat(m_holes[i].m_texture, (Gfx::BlendMode)m_holes[i].m_48);
                if (!out)
                    break;
                texture = m_holes[i].m_texture;
            }
            *out = m_holes[i].m_quad;
            out++;
            n++;
        }
    }
    if (n)
        Singleton<Gfx::GFX_Base>::pSingleton->EndGroup(n);
}

// FUNCTION: PMR 0x0046A420 // PSP: BulletHoles_Process::AddBulletHole(Matrix*, float, unsigned short, Gfx::BlendMode, Color, unsigned int, unsigned char)
void BulletHoles_Process::AddBulletHole(const BulletMat* m, float size, u16 texture, u32 mode, u32 color, int life, bool flip)
{
    if (!m_active)
        return;
    int slot = m_count;
    while (slot-- > 0) {
        if (m_20 == m_count)
            m_20 = 0;
        if (!m_holes[m_20++].m_life) {
            slot = m_20 - 1;
            break;
        }
    }
    if (slot > 0) {
        BulletVec c[4];
        Hole(slot).m_life = life;
        Hole(slot).m_48 = mode;
        Hole(slot).m_texture = texture;
        *(u32*)Hole(slot).m_quad.m_rgb = color;
        Vector_Base t;
        t.Add(&m->m_right, &m->m_up);
        t *= size;
        c[0].Add(&m->m_pos, &t);
        c[1].Sub(&m->m_pos, &t);
        t.Sub(&m->m_right, &m->m_up);
        t *= size;
        c[2].Add(&m->m_pos, &t);
        c[3].Sub(&m->m_pos, &t);
        if (flip) {
            u8 r = RandomNumberGenerator_GetRandomInteger(0, 7);
            if (r % 2) {
                Hole(slot).m_quad.m_v[0].u = 0.0f;
                Hole(slot).m_quad.m_v[1].u = 1.0f;
            } else {
                Hole(slot).m_quad.m_v[0].u = 1.0f;
                Hole(slot).m_quad.m_v[1].u = 0.0f;
            }
            switch (r) {
            case 0:
            case 1:
                Hole(slot).Corner(0) = c[0];
                Hole(slot).Corner(1) = c[1];
                Hole(slot).Corner(2) = c[2];
                Hole(slot).Corner(3) = c[3];
                break;
            case 2:
            case 3:
                Hole(slot).Corner(2) = c[0];
                Hole(slot).Corner(0) = c[1];
                Hole(slot).Corner(3) = c[2];
                Hole(slot).Corner(1) = c[3];
                break;
            case 4:
            case 5:
                Hole(slot).Corner(3) = c[0];
                Hole(slot).Corner(2) = c[1];
                Hole(slot).Corner(1) = c[2];
                Hole(slot).Corner(0) = c[3];
                break;
            case 6:
            case 7:
                Hole(slot).Corner(1) = c[0];
                Hole(slot).Corner(3) = c[1];
                Hole(slot).Corner(0) = c[2];
                Hole(slot).Corner(2) = c[3];
                break;
            }
        } else {
            Hole(slot).m_quad.m_v[0].u = 0.0f;
            Hole(slot).m_quad.m_v[1].u = 1.0f;
            Hole(slot).Corner(0) = c[0];
            Hole(slot).Corner(1) = c[1];
            Hole(slot).Corner(3) = c[3];
            Hole(slot).Corner(2) = c[2];
        }
    }
}

void* operator new(size_t size, const char* file, int line);
// FUNCTION: PMR 0x0046A810 // PSP: BulletHoles_Process::Create(unsigned int, int)
bool BulletHoles_Process::Create(u32 count, int fadeTime)
{
    bool r = false;
    Destroy();
    m_holes = (BulletHole*)operator new(count * sizeof(BulletHole), __FILE__, 0x52);
    if (m_holes) {
        m_count = count;
        m_fadeTime = fadeTime;
        m_20 = 1;
        r = true;
    }
    return r;
}

// FUNCTION: PMR 0x0046A880 sym=??_GBulletHoles_Process@@UAEPAXI@Z
