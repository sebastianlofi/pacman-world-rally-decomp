#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/GFX_Base.h"
#include "PMR/agents/w8_gfx_display.h"
#include <math.h>
#include <string.h>

struct Vector2i { int x, y; };

class AABB;
class AABB_Base
{
public:
    int IntersectsPlane(const Plane& p) const;
};
class AABB : public AABB_Base {};

namespace sbi { namespace Shape {
struct Mesh { u8 pad[0x1C]; u32 m_flags; };                    // m_flags bit 12: never far-culled
struct Model { u8 pad[4]; Mesh** m_meshes; };
// The shape header's LOD part (only what GetCullLODShape reads).
struct Header
{
    u8 pad0[2];
    u16 m_lodCount;
    Model* m_model;
    u8 pad8[4];
    float* m_lodDistances;
    Vector m_bounds;
};
} }

struct ViewScale2 { float x, y; void Set(float ax, float ay) { x = ax; y = ay; } };

struct ScreenY { float v; ScreenY& operator=(float f) { v = f; return *this; } };
struct ScreenRow { float x, y, z, w; };
struct ScreenRow1 { float x; ScreenY y; float z, w; };
class __declspec(align(16)) ScreenMatrix
{
public:
    ScreenRow r0;
    ScreenRow1 r1;
    ScreenRow r2, r3;
};

struct ProjF { float v; ProjF& operator=(float f) { v = f; return *this; } };
struct ProjRow { float x, y, z, w; };
struct ProjRow3 { float x, y; ProjF z, w; };
class __declspec(align(16)) ProjMatrix
{
public:
    ProjRow r[2];
    float r2x, r2y, r2z, r2w;
    ProjRow3 r3;
};

namespace Gfx {

class Interface
{
public:
    void DrawOverlay(Color c, BlendMode mode);
};

struct FogColor
{
    Color m_c;
    FogColor& operator=(const Color& o) { m_c = o; return *this; }
};

class Viewport
{
public:
    Viewport();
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

    void EnableFog(bool on);
    void SetEdgeBlur(const Vector2& center, u16 texture, float a, float b);
    void EnableOrthoMode(bool on);
    void GetInterfaceRect(Vector* rect);
    float GetRelativeAspectRatio();
    void WorldTo2DSpace(const Vector& p, Vector* out);
    void Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* origin, Vector* dir);
    void WorldToProjectedSpace(const Vector& p, Vector* out);
    void ProjectedTo2DSpace(const Vector& p, Vector2* out);
    void CalculateOrthographicMatrix(Matrix* out);
    float GetYFOV();
    void SetSize(u32 x0, u32 y0, u32 x1, u32 y1, float zoom, ViewScale mode);
    void BuildWorldToScreenMatrix_();
    void SetFogMode(bool on, FogType type, float start, float end, Color color);
    void SetOverlay(Color c, BlendMode mode, bool front);
    void SetWorldMatrix(const Matrix& m);
    void SetViewScale(const Vector& scale);
    void BuildViewFrustum();
    void CalculatePerspectiveMatrix();
    void SetViewMatrix_();
    void SetCameraMatrix(const Matrix& m);
    void SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right);
    void SetProjectionAngle(float degrees);
    void SetClipDistances(float n, float f);
    int GetCullLODShape(const sbi::Shape::Header* shape, const Matrix& m, char* clipped);

    // The camera matrix's rows (right, up, forward, position).
    Vector& CameraRow(int i) { return *(Vector*)m_camera.m[i]; }
    Vector& ViewRow(int i) { return *(Vector*)m_view.m[i]; }

    struct LodCull
    {
        bool m_enabled;
        float m_maxRadius;
        float m_minDistanceSq;
        LodCull() { m_enabled = 0; m_maxRadius = 0; m_minDistanceSq = 0; }
        bool Test(const Vector& pos, float radius, const Vector& eye);
    };
    struct Overlay { Color color; BlendMode mode; };

    Matrix m_world;
    Matrix m_view;
    ProjMatrix m_projection;
    Vector m_projScale;
    Vector m_viewScale;
    Matrix m_camera;
    Matrix m_lastView;
    ScreenMatrix m_screen;
    Plane m_frustum[6];
    float m_projectionAngle;
    float m_lodScale;
    float m_218;
    float m_21c;
    bool m_orthoMode;
    bool m_useScreenSpace;
    bool m_lodEnabled;
    bool m_ortho;
    int m_top;
    int m_left;
    int m_bottom;
    int m_right;
    int m_width;
    int m_height;
    int m_halfW;
    int m_halfH;
    u8 pad244[4];
    ViewScale2 m_screenScale;
    ViewScale2 m_logicalScale;
    float m_near;
    float m_far;
    bool m_fogEnabled;
    FogType m_fogType;
    float m_fogStart;
    float m_fogEnd;
    FogColor m_fogColor;
    float m_zoom;
    ViewScale m_zoomMode;
    bool m_worldIdentity;
    ViewIndex m_viewIndex;
    LodCull m_lodCull;
    Overlay m_overlay[2];
    Vector2 m_edgeBlurCenter;
    u16 m_edgeBlurTexture;
    float m_edgeBlurA;
    float m_edgeBlurB;
    u8 pad2b4[4];
    const void* m_worldMatrix;
};

} // namespace Gfx

// FUNCTION: PMR 0x004B8DE0 // PSP: Gfx::Viewport::EnableFog(bool)
void Gfx::Viewport::EnableFog(bool on)
{
    m_fogEnabled = on;
}

// FUNCTION: PMR 0x004B8DF0 // PSP: Gfx::Viewport::DrawOverlay(bool)
void Gfx::Viewport::DrawOverlay(bool front)
{
    Overlay* o = &m_overlay[front];
    if (o->color.a)
        GFX_Base::m_pInterface->DrawOverlay(o->color, o->mode);
}

// FUNCTION: PMR 0x004B8E20 // PSP: Gfx::Viewport::SetEdgeBlur(const Vector2&, unsigned short, float, float)
void Gfx::Viewport::SetEdgeBlur(const Vector2& center, u16 texture, float a, float b)
{
    m_edgeBlurCenter = center;
    m_edgeBlurTexture = texture;
    m_edgeBlurA = a;
    m_edgeBlurB = b;
}

// FUNCTION: PMR 0x004B8E60 // PSP: Gfx::Viewport::EnableOrthoMode(bool)
void Gfx::Viewport::EnableOrthoMode(bool on)
{
    _EnableOrthoMode(on);
    m_orthoMode = on;
}

// FUNCTION: PMR 0x004B8E80 // PSP: Gfx::Viewport::FrustumSphereTest(const Vector&, float)
int Gfx::Viewport::FrustumSphereTest(const Vector& c, float r)
{
    int result = 0;
    for (u32 i = 0; i < 6; i++) {
        float d = c.Distance(m_frustum[i]);
        if (d > r)
            return -1;
        if (d > -r)
            result = 1;
    }
    return result;
}

// FUNCTION: PMR 0x004B8EE0 // PSP: Gfx::Viewport::FrustumBoxTest(const AABB&)
int Gfx::Viewport::FrustumBoxTest(const AABB& box)
{
    int inside = 0;
    for (u32 i = 0; i < 6; i++)
        inside += box.IntersectsPlane(m_frustum[i]) == 0;
    if (inside)
        return inside != 6;
    return -1;
}

// FUNCTION: PMR 0x004B8F30 // PSP: Gfx::Viewport::GetInterfaceRect(Vector*)
void Gfx::Viewport::GetInterfaceRect(Vector* out)
{
    Display* d = GFX_Base::m_pDisplay;
    float mx, my;
    switch (d->m_20) {
    case 4:
        mx = 0.0f;
        my = 0.0f;
        break;
    case 2:
    case 3:
        mx = (float)d->m_width * 0.05f;
        my = (float)d->m_height * 0.05f;
        break;
    default:
        mx = (float)d->m_width * 0.075f;
        my = (float)d->m_height * 0.075f;
        break;
    }
    float left = mx < (float)m_left ? (float)m_left : mx;
    float top = my < (float)m_top ? (float)m_top : my;
    float sx = (float)d->m_width - mx;
    float sy = (float)d->m_height - my;     // bottom edge, then the y scale
    float r = sx > (float)m_right ? (float)m_right : sx;
    float b = sy > (float)m_bottom ? (float)m_bottom : sy;
    sx = 640.0f / (float)(m_right - m_left);
    sy = 480.0f / (float)(m_bottom - m_top);
    float y0 = top - (float)m_top;
    r -= (float)m_left;
    b -= (float)m_top;
    left -= (float)m_left;
    out->x = left * sx;
    out->y = y0 * sy;
    out->z = r * sx;
    out->w = b * sy;
}

// FUNCTION: PMR 0x004B90B0 // PSP: Gfx::Viewport::GetRelativeAspectRatio()
float Gfx::Viewport::GetRelativeAspectRatio()
{
    return ((float)m_width / m_height) / ((float)GFX_Base::m_pDisplay->m_width / GFX_Base::m_pDisplay->m_height);
}

// FUNCTION: PMR 0x004B90D0 // PSP: Gfx::Viewport::WorldTo2DSpace(const Vector&, Vector*)
void Gfx::Viewport::WorldTo2DSpace(const Vector& p, Vector* out)
{
    out->Transform(p, m_view);
    *out *= (const Matrix&)m_screen;
    if (out->w == 0.0f)
        out->w = 1.0f;
    *out *= 1.0f / out->w;
    out->z = out->w;
    out->w = -out->w;
    if (m_useScreenSpace) {
        out->x = m_width * (out->x * (1.0f / 640.0f)) + m_left;
        out->y = (out->y * (1.0f / 480.0f)) * m_height + m_top;
    }
}

// FUNCTION: PMR 0x004B9170 // PSP: Gfx::Viewport::Convert2DSpaceToWorldSpace(const Vector2i&, Vector*, Vector*)
void Gfx::Viewport::Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* origin, Vector* dir)
{
    Vector s;
    if (m_useScreenSpace)
        s((float)p.x / m_width * 640.0f, (float)p.y / m_height * 480.0f, 1.0f, 1.0f);
    else
        s((float)p.x, (float)p.y, 1.0f, 1.0f);
    float t = tanf(m_projectionAngle);
    float sx = ((s.x * (1.0f / 320.0f)) - 1.0f) * t;
    float sy = ((1.0f - (s.y * (1.0f / 240.0f))) * t) * 0.75f;
    Vector n(sx * m_near, sy * m_near, m_near, 1.0f);
    Vector f(sx * m_far, sy * m_far, m_far, 1.0f);
    Vector nw, fw;
    nw.InvTransformOrientation(n, m_view);
    fw.InvTransformOrientation(f, m_view);
    dir->Sub(fw, nw);
    dir->Normalize();
    *origin = CameraRow(3);
}

// FUNCTION: PMR 0x004B92D0 // PSP: Gfx::Viewport::WorldToProjectedSpace(const Vector&, Vector*)
void Gfx::Viewport::WorldToProjectedSpace(const Vector& p, Vector* out)
{
    out->Transform(p, m_view);
    *out *= m_projScale;
}

// FUNCTION: PMR 0x004B9300 // PSP: Gfx::Viewport::ProjectedTo2DSpace(const Vector&, Vector2*)
void Gfx::Viewport::ProjectedTo2DSpace(const Vector& p, Vector2* out)
{
    float x = p.x / p.z;
    x *= 320.0f;
    x += 320.0f;
    out->x = x;
    out->y = 240.0f - p.y / p.z * 240.0f;
}

// FUNCTION: PMR 0x004B9340 // PSP: Gfx::Viewport::CalculateOrthographicMatrix(Matrix*)
void Gfx::Viewport::CalculateOrthographicMatrix(Matrix* out)
{
    float w, h;
    GFX_Base::m_pDisplay->GetCurrentView_Frame(w, h);
    out->Identity();
    float l = 0.0f, r = w, t = 0.0f, b = h;
    out->m[0][0] = 2.0f / (r - l);
    out->m[1][1] = 2.0f / (t - b);
    out->m[2][2] = 2.0f / (m_far - m_near);
    out->m[0][3] = -((r + l) / (r - l));
    out->m[1][3] = -((t + b) / (t - b));
    out->m[2][3] = (m_far + m_near) / (m_far - m_near);
}

static int Min(int a, int b);

// FUNCTION: PMR 0x004B93E0 // PSP: Gfx::Viewport::GetYFOV()
float Gfx::Viewport::GetYFOV()
{
    if (0)
        Min(0, 0);
    return (float)atan(tan(m_projectionAngle) * ((float)m_height / m_width)) * 2;
}

// FUNCTION: PMR 0x004B9400
bool Gfx::Viewport::LodCull::Test(const Vector& pos, float radius, const Vector& eye)
{
    if (m_enabled && radius < m_maxRadius && pos.DistanceSquared(eye) > m_minDistanceSq)
        return true;
    return false;
}

// FUNCTION: PMR 0x004B9440
float MaxF32(float a, float b)
{
    return a > b ? a : b;
}

// FUNCTION: PMR 0x004B9460 // STANDIN: emitted through a dead if (0) reference in Gfx::Viewport::GetYFOV; name unknown
static int Min(int a, int b)
{
    return a < b ? a : b;
}

// FUNCTION: PMR 0x004B9470 // PSP: Gfx::Viewport::SetSize(unsigned int, unsigned int, unsigned int, unsigned int, float, Gfx::ViewScale)
void Gfx::Viewport::SetSize(u32 x0, u32 y0, u32 x1, u32 y1, float zoom, ViewScale mode)
{
    m_top = y0;
    m_left = x0;
    m_bottom = y1;
    m_right = x1;
    m_width = x1 - x0;
    m_height = y1 - y0;
    m_halfW = m_width >> 1;
    m_halfH = m_height >> 1;
    if (m_useScreenSpace) {
        m_screenScale.Set(1.0f, 1.0f);
        m_logicalScale.Set(1.0f, 1.0f);
    } else {
        m_logicalScale.Set(640.0f / (float)m_width, 480.0f / (float)m_height);
        m_screenScale.Set((float)m_width * (1.0f / 640.0f), (float)m_height * (1.0f / 480.0f));
    }
    m_zoom = zoom;
    m_zoomMode = mode;
    m_lastView = m_view;
    memset(m_overlay, 0, 0x28);     // the overlays and the edge blur
    _SetSize();
}

// FUNCTION: PMR 0x004B9590 // PSP: Gfx::Viewport::BuildWorldToScreenMatrix_()
void Gfx::Viewport::BuildWorldToScreenMatrix_()
{
    float s = 1.0f / (float)tan(m_projectionAngle);
    if (m_ortho)
        s = 1.0f;
    ((Matrix_Base&)m_screen).Clear();
    m_screen.r0.x = s * 320.0f;
    float y = s / GFX_Base::m_pDisplay->m_ratio;
    m_screen.r2.x = 320.0f;
    m_screen.r2.y = 240.0f;
    m_screen.r2.w = 1.0f;
    m_screen.r1.y = y * -240.0f;
    switch (m_zoomMode) {
    case 1:
        m_screen.r0.x = m_zoom * m_screen.r0.x;
        break;
    case 2:
        m_screen.r1.y = m_screen.r1.y.v / m_zoom;
        break;
    }
}

// FUNCTION: PMR 0x004B9640 // PSP: Gfx::Viewport::SetFogMode(bool, Gfx::FogType, float, float, Color)
void Gfx::Viewport::SetFogMode(bool on, FogType type, float start, float end, Color color)
{
    m_fogEnabled = on && color.a > 0;
    m_fogType = type;
    m_fogStart = start;
    m_fogEnd = end;
    m_fogColor = color;
    _SetFogMode();
}

// FUNCTION: PMR 0x004B96A0 // PSP: Gfx::Viewport::SetOverlay(Color, Gfx::BlendMode, bool)
void Gfx::Viewport::SetOverlay(Color c, BlendMode mode, bool front)
{
    Overlay* o = &m_overlay[front];
    o->mode = mode;
    o->color = c;
    if (!mode)
        o->color.a = 0;
}

// FUNCTION: PMR 0x004B96D0 // PSP: Gfx::Viewport::SetWorldMatrix(const Matrix&)
void Gfx::Viewport::SetWorldMatrix(const Matrix& m)
{
    if (&m == &Matrix_Base::m_identity) {
        m_worldIdentity = 1;
        m_world.Identity();
    } else {
        m_worldIdentity = 0;
        m_world = m;
    }
    _SetWorldMatrix();
}

// FUNCTION: PMR 0x004B9710 // PSP: Gfx::Viewport::SetViewScale(const Vector&)
void Gfx::Viewport::SetViewScale(const Vector& scale)
{
    m_viewScale = scale;
    m_viewScale.w = 1.0f;
}

// FUNCTION: PMR 0x004B9740 // PSP: Gfx::Viewport::BuildViewFrustum()
void Gfx::Viewport::BuildViewFrustum()
{
    float t = tanf(m_projectionAngle);
    float h, v;
    switch (m_zoomMode) {
    case 1:
        h = atanf(t / m_zoom);
        v = t * GFX_Base::m_pDisplay->m_ratio;
        break;
    case 2:
        h = m_projectionAngle;
        v = m_zoom * GFX_Base::m_pDisplay->m_ratio * t;
        break;
    default:
        h = m_projectionAngle;
        v = t * GFX_Base::m_pDisplay->m_ratio;
        break;
    }
    v = atanf(v);
    float sh = sinf(h);
    float ch = cosf(h);
    float sv = sinf(v);
    float cv = cosf(v);
    Vector n;
    n(0.0f, cv, -sv, 1.0f);
    n.TransformOrientation(m_camera);
    m_frustum[0].FastCreate(n, CameraRow(3));
    n(0.0f, -cv, -sv, 1.0f);
    n.TransformOrientation(m_camera);
    m_frustum[1].FastCreate(n, CameraRow(3));
    n(-ch, 0.0f, -sh, 1.0f);
    n.TransformOrientation(m_camera);
    m_frustum[2].FastCreate(n, CameraRow(3));
    n(ch, 0.0f, -sh, 1.0f);
    n.TransformOrientation(m_camera);
    m_frustum[3].FastCreate(n, CameraRow(3));
    m_frustum[4].x = -m_camera.m[2][0];
    m_frustum[4].y = -m_camera.m[2][1];
    m_frustum[4].z = -m_camera.m[2][2];
    Vector p;
    p.ScaleAdd(CameraRow(3), CameraRow(2), m_near);
    m_frustum[4].w = DotProduct(CameraRow(2), p);
    m_frustum[5].x = m_camera.m[2][0];
    m_frustum[5].y = m_camera.m[2][1];
    m_frustum[5].z = m_camera.m[2][2];
    p.ScaleAdd(CameraRow(3), CameraRow(2), m_far);
    float d = DotProduct(CameraRow(2), p);
    m_frustum[5].w = -d;
    _BuildViewFrustum();
}

// FUNCTION: PMR 0x004B9980 // PSP: Gfx::Viewport::CalculatePerspectiveMatrix()
void Gfx::Viewport::CalculatePerspectiveMatrix()
{
    float fovY = (float)atan((float)m_height / (float)m_width * (float)tan(m_projectionAngle)) * 2.0f;
    float t = (float)tan(fovY * 0.5f);
    float sx = 1.0f / ((float)m_width / (float)m_height * t);
    float q = m_near / (m_far - m_near);
    ((Matrix_Base&)m_projection).Identity();
    m_projection.r[0].x = sx;
    m_projection.r2z = q;
    m_projection.r[1].y = 1.0f / t;
    float w = q * m_far;
    m_projection.r3.z = -1.0f;
    m_projection.r3.w = 0.0f;
    m_projection.r2w = w;
}

// FUNCTION: PMR 0x004B9A40 // PSP: Gfx::Viewport::SetViewMatrix_()
void Gfx::Viewport::SetViewMatrix_()
{
    m_view.Transpose3x3(m_camera);
    m_view.m[0][0] = -m_view.m[0][0];
    m_view.m[1][0] = -m_view.m[1][0];
    m_view.m[2][0] = -m_view.m[2][0];
    ViewRow(3).TransformOrientation(CameraRow(3), m_view);
    ViewRow(3).Negate();
    ViewRow(3).w = 1.0f;
    m_view *= m_viewScale;
    _SetCameraMatrix();
    BuildViewFrustum();
}

// FUNCTION: PMR 0x004B9AC0 // PSP: Gfx::Viewport::SetCameraMatrix(const Matrix&)
void Gfx::Viewport::SetCameraMatrix(const Matrix& m)
{
    m_camera = m;
    SetViewMatrix_();
}

// FUNCTION: PMR 0x004B9AE0 // PSP: Gfx::Viewport::SetCameraMatrix(const Vector&, const Vector&, const Vector&, const Vector&)
void Gfx::Viewport::SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right)
{
    CameraRow(3) = pos;
    if (&at != &Vector_Base::m_zero) {
        CameraRow(2) = at;
        CameraRow(1) = up;
        CameraRow(0) = right;
    } else {
        CameraRow(2)(0.0f, 0.0f, 1.0f, 0.0f);
        CameraRow(1)(0.0f, 1.0f, 0.0f, 0.0f);
        CameraRow(0)(-1.0f, 0.0f, 0.0f, 0.0f);
    }
    SetViewMatrix_();
}

// FUNCTION: PMR 0x004B9B80 // PSP: Gfx::Viewport::SetProjectionAngle(float)
void Gfx::Viewport::SetProjectionAngle(float degrees)
{
    float fov = degrees * 0.0087266462f;
    if (fov > 0.0f) {
        if (*(u32*)&GFX_Base::m_pDisplay->m_ratio != 0x3F400000)
            fov = (float)atan(tan(fov) / GFX_Base::m_pDisplay->m_ratio * 0.75f);
        if (fov == m_projectionAngle && !m_orthoMode && !m_ortho)
            return;
        m_projectionAngle = fov;
    }
    float s = 1.0f / (float)tan(m_projectionAngle);
    m_projScale.x = m_projScale.y = s;
    m_projScale.y = s / GFX_Base::m_pDisplay->m_ratio;
    m_projScale.z = m_projScale.w = 1.0f;
    switch (m_zoomMode) {
    case 1:
        m_projScale.x = s * m_zoom;
        break;
    case 2:
        m_projScale.y = m_projScale.y / m_zoom;
        break;
    }
    m_lodScale = (float)sin(m_projectionAngle * 1.8f);
    BuildWorldToScreenMatrix_();
    _SetProjectionMatrix();
    BuildViewFrustum();
}

// FUNCTION: PMR 0x004B9C90 // PSP: Gfx::Viewport::SetClipDistances(float, float)
void Gfx::Viewport::SetClipDistances(float n, float f)
{
    m_near = n;
    m_far = f;
    _SetClipDistances(n, f);
    SetProjectionAngle(0);
}

// FUNCTION: PMR 0x004B9CD0 // PSP: Gfx::Viewport::GetCullLODShape(const sbi::Shape::Header*, const Matrix&, char*)
int Gfx::Viewport::GetCullLODShape(const sbi::Shape::Header* shape, const Matrix& m, char* clipped)
{
    *clipped = false;
    Vector c;
    c = shape->m_bounds;
    if (&m != &Matrix_Base::m_identity)
        c *= m;
    float r = shape->m_bounds.w;
    if (&m != &Matrix_Base::m_identity) {
        float sx = ((const Vector*)m.m[0])->MagnitudeSquared();
        float sy = ((const Vector*)m.m[1])->MagnitudeSquared();
        float sz = ((const Vector*)m.m[2])->MagnitudeSquared();
        float s = sx > sy ? sx : sy;
        if (!(s > sz))
            s = sz;
        r = sqrtf(s) * r;
    }
    switch (FrustumSphereTest(c, r)) {
    case 0:
        break;
    case 1:
        *clipped = true;
        break;
    default:
        return -1;
    }
    if (m_lodEnabled && (shape->m_lodCount != 1 || shape->m_lodDistances[0] != 0.0f)) {
        if (m_lodCull.m_enabled && shape->m_bounds.w < m_lodCull.m_maxRadius
            && c.DistanceSquared(CameraRow(3)) > m_lodCull.m_minDistanceSq)
            return -1;
        Vector d;
        d.Sub(c, CameraRow(3));
        float dist = DotProduct(d, CameraRow(2)) * m_lodScale;
        if (((u8)~(shape->m_model->m_meshes[0]->m_flags >> 12) & 1) && m_far > 0.0f && dist >= m_far)
            return 0;

        int last = shape->m_lodCount - 1;
        for (int i = 0; i <= last; i++) {
            if (dist <= shape->m_lodDistances[i]) {
                if (!m_viewIndex)
                    return i;
                if (i + 1 < last)
                    return i + 1;
                return last;
            }
        }
        return -1;
    }
    return 0;
}

// FUNCTION: PMR 0x004B9ED0 // PSP: Gfx::Viewport::Viewport()
Gfx::Viewport::Viewport()
{
    m_viewIndex = (ViewIndex)5;
    m_world.Identity();
    m_view.Identity();
    ((Matrix_Base&)m_projection).Identity();
    ((Matrix_Base&)m_screen).Identity();
    m_camera.Identity();
    m_lastView.Identity();
    const Vector_Base* p = &m_frustum[5].FastCreate(Vector_Base::m_zero, Vector_Base::m_zero);
    p = &m_frustum[4].Vector_Base::operator=(*(const Vector*)p);
    p = &m_frustum[3].Vector_Base::operator=(*(const Vector*)p);
    p = &m_frustum[2].Vector_Base::operator=(*(const Vector*)p);
    p = &m_frustum[1].Vector_Base::operator=(*(const Vector*)p);
    m_frustum[0].Vector_Base::operator=(*(const Vector*)p);
    m_useScreenSpace = 0;
    SetSize(0, 0, GFX_Base::m_pDisplay->m_width, GFX_Base::m_pDisplay->m_height, 1.0f, (ViewScale)0);
    m_projectionAngle = 0.78539819f;
    m_lodScale = 0;
    m_218 = 0;
    m_21c = 0;
    m_near = 1.0f;
    m_far = 15000.0f;
    m_fogEnabled = 0;
    m_fogType = (FogType)0;
    m_fogStart = 0;
    m_fogEnd = 0;
    m_fogColor = Color::white;
    m_lodEnabled = 1;
    m_orthoMode = 0;
    m_worldIdentity = 0;
    m_ortho = 0;
    m_worldMatrix = 0;
    m_viewScale(1.0f, 1.0f, 1.0f, 1.0f);
    Color c(0x80, 0x82, 0x88, 0x70);
    SetFogMode(false, (FogType)0, 255.0f, 8192.0f, c);
}

// FUNCTION: PMR 0x004BA090 sym=??_GViewport@Gfx@@UAEPAXI@Z // PSP: Gfx::Viewport::~Viewport()
