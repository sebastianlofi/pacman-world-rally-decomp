#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include <math.h>

typedef unsigned int GLenum;
extern "C" __declspec(dllimport) void __stdcall glViewport(int x, int y, int w, int h);
extern "C" __declspec(dllimport) void __stdcall glScissor(int x, int y, int w, int h);
extern "C" __declspec(dllimport) void __stdcall glMatrixMode(GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glLoadIdentity();
extern "C" __declspec(dllimport) void __stdcall glLoadMatrixf(const float* m);
extern "C" __declspec(dllimport) void __stdcall glMultMatrixf(const float* m);
extern "C" __declspec(dllimport) void __stdcall glGetFloatv(GLenum pname, float* params);
extern "C" __declspec(dllimport) void __stdcall glOrtho(double l, double r, double b, double t, double n, double f);
extern "C" __declspec(dllimport) void __stdcall glClearColor(float r, float g, float b, float a);
extern "C" __declspec(dllimport) void __stdcall glFogi(GLenum pname, int param);
extern "C" __declspec(dllimport) void __stdcall glFogf(GLenum pname, float param);
extern "C" __declspec(dllimport) void __stdcall glFogfv(GLenum pname, const float* params);
extern "C" void __stdcall gluPerspective(double fovy, double aspect, double zNear, double zFar);

void operator delete(void* p);

class AABB;
struct Color
{
    u8 r, g, b, a;
    Vector& ToVec4(Vector& out);
};

namespace Gfx {

enum FogType { FOG_LINEAR, FOG_EXP, FOG_EXP2 };

class Display
{
public:
    void* m_vptr;
    u8 pad004[0x14];
    int m_height;
};

class RenderStateManager
{
public:
    void EnableFog(bool on);
};

class Viewport
{
public:
    Viewport();
    void SetProjectionAngle(float angle);
    virtual void _Activate() = 0;
    virtual void _SetSize() {}
    virtual void _SetFogMode() {}
    virtual void _SetWorldMatrix() = 0;
    virtual void _SetCameraMatrix() = 0;
    virtual void _SetProjectionMatrix() = 0;
    virtual void _SetClipDistances(float n, float f) {}
    virtual void _EnableOrthoMode(bool on) = 0;
    virtual void _BuildViewFrustum() {}
    virtual ~Viewport() {}
    virtual void DrawOverlay(bool front);
    virtual void DrawEdgeBlur() {}
    virtual int FrustumSphereTest(const Vector& c, float r);
    virtual int FrustumBoxTest(const AABB& box);

    void SetViewScale(const Vector& scale);
    float GetYFOV();

    Matrix m_world;
    Matrix m_camera;
    Matrix m_projection;
    float m_d0;
    float m_d4;
    u8 pad0d8[8];
    Vector m_viewScale;
    u8 pad0f0[0xC0];
    Plane m_frustum[6];
    float m_projectionAngle;
    u8 pad214[0xF];
    bool m_perspective;
    int m_top;
    int m_left;
    int m_bottom;
    int m_right;
    int m_width;
    int m_height;
    int m_halfW;
    int m_halfH;
    u8 pad244[0x14];
    float m_near;
    float m_far;
    bool m_fogEnabled;
    FogType m_fogType;
    float m_fogStart;
    float m_fogEnd;
    Color m_fogColor;
    u8 pad274[8];
    bool m_27c;
};

class Viewport_PC : public Viewport
{
public:
    virtual void _Activate();
    virtual void _SetFogMode();
    virtual void _SetWorldMatrix();
    virtual void _SetCameraMatrix();
    virtual void _SetProjectionMatrix();
    virtual void _EnableOrthoMode(bool on);
    virtual ~Viewport_PC();
    Viewport_PC();

    void ResetCamera();
    void LoadModelView();

    u8 pad280[0x2C0 - 0x280];
    Matrix m_2c0;
    Matrix m_300;
};

class GFX_Base
{
public:
    static Display* m_pDisplay;
    static RenderStateManager* m_pRenderStateManager;
};

} // namespace Gfx

// FUNCTION: PMR 0x004C3120 sym=??1Viewport@Gfx@@UAE@XZ
Gfx::Viewport_PC::~Viewport_PC() {}

// FUNCTION: PMR 0x004C3130 // PSP: Gfx::Viewport_PSP::_SetWorldMatrix() (PC level)
void Gfx::Viewport_PC::_SetWorldMatrix()
{
    m_2c0.Multiply(m_world, m_camera);
    m_300.Multiply(m_2c0, m_projection);
    glLoadMatrixf(&m_2c0.m[0][0]);
}

// FUNCTION: PMR 0x004C3170 // PSP: Gfx::Viewport_PSP::_SetCameraMatrix()
void Gfx::Viewport_PC::_SetCameraMatrix()
{
    m_27c = false;
}

// FUNCTION: PMR 0x004C3180
Gfx::Viewport_PC::Viewport_PC()
{
    m_2c0.Identity();
    m_300.Identity();
    SetProjectionAngle(0);
}
// FUNCTION: PMR 0x004C31F0 sym=??_GViewport_PC@Gfx@@UAEPAXI@Z
