#include "pmr/types.h"

struct __declspec(align(16)) Vector
{
    float x, y, z, w;
    Vector() {}
    Vector& operator=(const Vector& o);
};
struct Color
{
    u8 r, g, b, a;
#if defined(_MSC_VER)
    operator Vector() const;
#else
    Vector& ToVector(Vector& out) const;
    operator Vector() const { Vector v; ToVector(v); return v; }
#endif
};

#include "PMR/agents/w8_gfx_display.h"

typedef unsigned int GLbitfield;
extern "C" __declspec(dllimport) void __stdcall glClear(GLbitfield mask);
extern "C" __declspec(dllimport) void __stdcall glClearColor(float r, float g, float b, float a);

// FUNCTION: PMR 0x004C3070 // PSP: Gfx::Display_PSP::~Display_PSP() (counterpart)
Gfx::Display_PC::~Display_PC()
{
}

// FUNCTION: PMR 0x004C3080 // PSP: Gfx::Display_PSP::_ClearBuffer() (counterpart)
void Gfx::Display_PC::_ClearBuffer()
{
    glClear(0x4500);
}

// FUNCTION: PMR 0x004C3090 // PSP: Gfx::Display_PSP::Display_PSP() (counterpart)
Gfx::Display_PC::Display_PC()
{
}

// FUNCTION: PMR 0x004C30B0 // PSP: Gfx::Display_PSP::SetBackgroundColor(Color) (counterpart)
void Gfx::Display_PC::SetBackgroundColor(Color c)
{
    Vector v;
    v = c;
    glClearColor(v.x, v.y, v.z, v.w);
    _ClearBuffer();
}

// FUNCTION: PMR 0x004C3100 sym=??_GDisplay_PC@Gfx@@UAEPAXI@Z
