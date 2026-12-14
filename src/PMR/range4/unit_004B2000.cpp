#include "pmr/types.h"
#include "pmr/Matrix.h"
#include "pmr/Color.h"
#include "pmr/Set.h"
#include "pmr/GFX_Base.h"
#include <string.h>
#include "pmr/Singleton.h"
#include "pmr/ViewSize.h"

struct Arg4BC000 { int v; Arg4BC000(int x) : v(x) {} };

struct Unk81F170
{
    virtual void V0();
    u8 pad[0x11C]; u8 m_120[0x102]; u8 m_222; u8 pad2[0x35]; float m_258; u8 pad3[0x5C]; int m_2b8;
    void M4B9C90(float n, float f);
    void M4B96D0(int v);
    void M4B9640(bool on, Gfx::FogType type, float n, float f, Color c);
};
struct Unk81F174V
{
    virtual void V0(); virtual void V1(); virtual void V2(); virtual void V3(); virtual void V4();
    virtual void V5(); virtual void V6(); virtual void V7(); virtual void V8(); virtual void V9();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
};
struct Unk81F174 : Unk81F174V
{
    void* m_4; u8 pad[0xC]; int m_14; int m_18; float m_1c; u8 pad2[0x2C]; Unk81F170* m_4c[8]; Set<Gfx::ViewIndex> m_6c; u8 pad3[0xFB4]; Color m_1024;
    void M4B8790(void* a, int x0, int y0, int x1, int y1, int e);
};
class Unk81F160
{
public:
    void M4BBA90(const Matrix* m, const BoundingBox& box, const Color c);
    void M4BC090(const sbi::Shape::Header& h, const Matrix& m, const Gfx::AnimFrame* frame);
    void M4BC000(const sbi::Shape::Header& h, const Matrix& m, Set<Gfx::ViewIndex> views);
    void M4BBE90(const sbi::Shape::Header& h, const Matrix& m, Set<Gfx::ViewIndex> views, bool b);
    void* M4BB9B0(int); __w64 int M4BBA10(int); void* M4BBB40(int, int); void* M4BBBD0(int, int);
};
class Unk81F164 { public: void M4BA200(int); void M4BA110(int, void*, void*); u16 M4BA420(const Gfx::TexHeader& h, u16 id); void M4BA290(int); };

struct Rec20 { u32 m_0[PMR_VIEW_SIZE(4, 5)]; u32 m_flags; };
namespace sbi { class DistributedInterval
{
public:
    DistributedInterval();
    ~DistributedInterval();
    Rec20* SuppressIntervalThisFrame(u32 i);
    bool DoInterval(u32 i);
    void CreateObject(u32* id, u32 type, u32 ms, u32 offset);
    void CreateObjectRandom(u32* id, u32 type, u32 ms);
    Rec20 m_recs[16];
}; }
// FUNCTION: PMR 0x004B3860 // PSP: sbi::DistributedInterval::DistributedInterval()
sbi::DistributedInterval::DistributedInterval() { ((void*&)Singleton<sbi::DistributedInterval>::pSingleton) = this; }

// FUNCTION: PMR 0x004B3870 // PSP: sbi::DistributedInterval::~DistributedInterval()
sbi::DistributedInterval::~DistributedInterval() { ((void*&)Singleton<sbi::DistributedInterval>::pSingleton) = 0; }

namespace Gfx { class Gfx_Event
{
public:
    Gfx_Event(int priority = 0) { Add_(priority); }
    virtual ~Gfx_Event();
    virtual void Event_Initialize();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
    void Add_(int priority);
    static Gfx_Event* mObject[4][10];
}; }

// FUNCTION: PMR 0x004B3840 // PSP: sbi::DistributedInterval::SuppressIntervalThisFrame(unsigned int)
Rec20* sbi::DistributedInterval::SuppressIntervalThisFrame(u32 i)
{
    Rec20* r = &m_recs[i & ~0x40000000];
    r->m_flags |= 4;
    return r;
}

namespace Gfx { class Viewport { public: u8 pad[0x234]; int m_234; int m_238; float GetRelativeAspectRatio(); }; }

// FUNCTION: PMR 0x004B3810 // PSP: sbi::DistributedInterval::DoInterval(unsigned int)
bool sbi::DistributedInterval::DoInterval(u32 i)
{
    Rec20* r = &m_recs[i & ~0x40000000];
    r->m_flags |= 2;
    if ((r->m_flags & 1) && !(r->m_flags & 4))
        return true;
    return false;
}

extern "C" int RandomAdd_s32(int base, int range);
// FUNCTION: PMR 0x004B3760 // PSP: sbi::DistributedInterval::CreateObjectRandom(unsigned int*, sbi::DICIntervalType, unsigned int)
void sbi::DistributedInterval::CreateObjectRandom(u32* id, u32 type, u32 ms) { CreateObject(id, type, ms, RandomAdd_s32(0, ms)); }

struct Rec28 { u32 m_0[PMR_VIEW_SIZE(4, 5)]; u32 m_counter; u32 m_14[2]; };
class C4B3620 { public: u8 pad[PMR_VIEW_SIZE(0x4E20, 0x5DC0)]; Rec28 m_recs[16]; u32 NextId(u32 id); };
// FUNCTION: PMR 0x004B3620
u32 C4B3620::NextId(u32 id)
{
    Rec28* r = &m_recs[id & 0x7FFFFFFF];
    return r->m_counter++ | 0x40000000;
}

struct Vec2f { float x, y; Vec2f() {} };
extern const float g_4FDF30;
extern const float g_4FDF28;

extern const float g_4F84B8;

class C4B32D0 { public: u32 m_items[PMR_VIEW_SIZE(0x1388, 0x1770)]; u32 m_4e20[PMR_VIEW_SIZE(0x46, 0x50)]; u32 m_4f38; u32 m_4f3c; u32 m_4f40; u32 m_4f44; void Reset(); };
// FUNCTION: PMR 0x004B32D0
void C4B32D0::Reset()
{
    m_4f40 = 0;
    m_4f44 = 0;
    m_4f3c = 0x80000000;
    m_4f38 = 0x40000000;
    memset(m_items, 0, sizeof(m_items));
    memset(m_4e20, 0, sizeof(m_4e20));
}
