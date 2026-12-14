#include "pmr/types.h"
#include "pmr/Singleton.h"

struct DrVec2
{
    float x, y;
    DrVec2() {}
    DrVec2(const DrVec2& o) { *(__int64*)this = *(const __int64*)&o; }
    DrVec2& operator=(const DrVec2& o) { *(__int64*)this = *(const __int64*)&o; return *this; }
};
struct DrColor { u32 v; DrColor& operator=(DrColor o) { v = o.v; return *this; } };
struct DrLine { DrVec2 a, b; DrColor ca, cb; };
namespace Gfx { class GFX_Base { public: void* CreateLine(u32 a, u32 b, u32 c, u32 d); }; }
class InterfaceManager_Process { public: void RenderBox(const DrVec2* p, float w, float h, DrColor color); };

// FUNCTION: PMR 0x00454D10 // PSP: InterfaceManager_Process::RenderBox(Vector*, float, float, Color)
void InterfaceManager_Process::RenderBox(const DrVec2* p, float w, float h, DrColor color)
{
    DrLine* l = (DrLine*)Singleton<Gfx::GFX_Base>::pSingleton->CreateLine(4, 5, 10, 0);
    DrVec2 o = *p;
    DrVec2 tr = o;
    tr.x += w;
    DrVec2 bl = o;
    bl.y += h;
    l[0].ca = color; l[0].cb = color;
    l[1].ca = color; l[1].cb = color;
    l[2].ca = color; l[2].cb = color;
    l[3].ca = color; l[3].cb = color;
    l[0].a = o;
    l[0].b = tr;
    l[1].a = o;
    l[1].b = bl;
    o.x += w;
    o.y += h;
    l[2].a = o;
    l[2].b = tr;
    l[3].a = o;
    l[3].b = bl;
}
