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

// FUNCTION: PMR 0x004C4940 // PSP: Gfx::Viewport_PSP::_Activate()
void Gfx::Viewport_PC::_Activate()
{
    int y = GFX_Base::m_pDisplay->m_height - m_top - m_height;
    glViewport(m_left, y, m_width, m_height);
    glScissor(m_left, y, m_width, m_height);
    _SetCameraMatrix();
    _SetProjectionMatrix();
    _SetFogMode();
}

// FUNCTION: PMR 0x004C49B0
void Gfx::Viewport_PC::ResetCamera()
{
    m_27c = false;
    _SetWorldMatrix();
}

// FUNCTION: PMR 0x004C49C0 // PSP: Gfx::Viewport_PSP::_SetFogMode()
void Gfx::Viewport_PC::_SetFogMode()
{
    GFX_Base::m_pRenderStateManager->EnableFog(m_fogEnabled);
    if (!m_fogEnabled) {
        glClearColor(0, 0, 0, 0);
        return;
    }
    Vector tmp;
    Vector color;
    m_fogColor.ToVec4(tmp);
    color = tmp;
    glFogfv(0x0B66, &color.x);                      // GL_FOG_COLOR
    glClearColor(color.x, color.y, color.z, color.w);
    switch (m_fogType) {
    case FOG_LINEAR:
        glFogi(0x0B65, 0x2601);                     // GL_FOG_MODE, GL_LINEAR
        glFogf(0x0B63, m_fogStart);                 // GL_FOG_START
        glFogf(0x0B64, m_fogEnd);                   // GL_FOG_END
        break;
    case FOG_EXP:
        glFogi(0x0B65, 0x0800);                     // GL_EXP
        glFogf(0x0B62, m_fogStart);                 // GL_FOG_DENSITY
        break;
    case FOG_EXP2:
        glFogi(0x0B65, 0x0801);                     // GL_EXP2
        glFogf(0x0B62, m_fogStart);
        break;
    }
}

// FUNCTION: PMR 0x004C4AF0
void Gfx::Viewport_PC::LoadModelView()
{
    glMatrixMode(0x1700);                           // GL_MODELVIEW
    glLoadMatrixf(&m_world.m[0][0]);
    glMultMatrixf(&m_camera.m[0][0]);
}

// FUNCTION: PMR 0x004C4B20 // PSP: Gfx::Viewport_PSP::_SetProjectionMatrix()
void Gfx::Viewport_PC::_SetProjectionMatrix()
{
    glMatrixMode(0x1701);                           // GL_PROJECTION
    glLoadIdentity();
    if (m_perspective)
        glOrtho(-m_halfW, m_halfW, -m_halfH, m_halfH, m_near, m_far);
    else
        gluPerspective((float)atan(1.0f / m_d4) * 114.59155f, m_d4 / m_d0, m_near, m_far);
    glGetFloatv(0x0BA7, &m_projection.m[0][0]);    // GL_PROJECTION_MATRIX
    m_projection.m[2][2] = -m_projection.m[2][2];
    m_projection.m[2][3] = -m_projection.m[2][3];
    glLoadMatrixf(&m_projection.m[0][0]);
    glMatrixMode(0x1700);
}

// FUNCTION: PMR 0x004C4C30 // PSP: Gfx::Viewport_PSP::_EnableOrthoMode(bool)
void Gfx::Viewport_PC::_EnableOrthoMode(bool on)
{
    if (on) {
        glMatrixMode(0x1701);
        glLoadIdentity();
        glOrtho(m_left, m_right, m_bottom, m_top, 0.0, m_far);
        glGetFloatv(0x0BA7, &m_projection.m[0][0]);
        glMatrixMode(0x1700);
        glLoadIdentity();
    } else {
        _SetProjectionMatrix();
    }
}
