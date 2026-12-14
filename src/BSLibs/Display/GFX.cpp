#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/Set.h"
#include "pmr/Singleton.h"
#include "pmr/GFX_Base.h"
#include "pmr/GfxAnim.h"
#include "PMR/agents/w8_gfx_display.h"

#define PI 3.14159265f

struct Vector2i
{
    union {
        struct { int x, y; };
        __int64 xy;
    };
    Vector2i() { xy = 0; }
    Vector2i(int x_, int y_) : x(x_), y(y_) {}
    Vector2i(const Vector2i& o) { xy = o.xy; }
};

bool Init_Display();
int ftol(float v);
extern "C" void TimeHandler_LockFrameRate(u16 ms);
extern const float g_4F84B8;

namespace Gfx {

struct AnimFrame { Matrix* m_matrices; };

struct CameraPosition
{
    u32 m_index;
    u8 pad4[0xC];
    Vector m_position;
};

namespace Flat {
struct Line { Vector2 a; Vector2 b; Color ca; Color cb; };
struct Vertex { float x, y, z; u32 m_c; Color color; u32 m_14; };
struct QuadS { Vertex v[4]; };
struct BitBlt; struct SpriteA; struct SpriteR; struct QuadF; struct VertexF;
}

class Viewport
{
public:
    virtual void _Activate() = 0;
    virtual void _SetSize();
    virtual void _SetFogMode();
    virtual void _SetWorldMatrix() = 0;
    virtual void _SetCameraMatrix() = 0;
    virtual void _SetProjectionMatrix() = 0;
    virtual void _SetClipDistances(float n, float f);
    virtual void _EnableOrthoMode(bool on) = 0;
    virtual void _BuildViewFrustum();
    virtual ~Viewport();
    virtual void DrawOverlay(bool front);
    virtual void DrawEdgeBlur();
    virtual int FrustumSphereTest(const Vector& c, float r);

    void EnableFog(bool on);
    void SetEdgeBlur(const Vector2& center, u16 texture, float a, float b);
    void GetInterfaceRect(Vector* rect);
    float GetRelativeAspectRatio();
    void WorldTo2DSpace(const Vector& p, Vector* out);
    void Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* origin, Vector* dir);
    void WorldToProjectedSpace(const Vector& p, Vector* out);
    void ProjectedTo2DSpace(const Vector& p, Vector2* out);
    void SetFogMode(bool on, FogType type, float start, float end, Color color);
    void SetOverlay(Color c, BlendMode mode, bool front);
    void SetWorldMatrix(const Matrix& m);
    void SetViewScale(const Vector& scale);
    void SetCameraMatrix(const Matrix& m);
    void SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right);
    void SetProjectionAngle(float degrees);
    void SetClipDistances(float n, float f);

    // The camera matrix's rows (right, up, forward, position).
    Vector& CameraRow(int i) { return *(Vector*)m_camera.m[i]; }

    u8 pad010[0xE0];
    Matrix m_camera;
    u8 pad130[0x80];
    Plane m_frustum[6];
    float m_projectionAngle;
    u8 pad214[0xC];
    bool m_orthoMode;
    bool m_useScreenSpace;
    bool m_lodEnabled;
    bool m_ortho;
    u8 pad224[0x10];
    int m_width;
    int m_height;
    u8 pad23c[0xC];
    Vector2 m_screenScale;
    Vector2 m_logicalScale;
    float m_near;
    float m_far;
};

struct DrawCmd { u8 data[0x20]; };
class RenderStateManager : public Gfx_Event {};
class ColorPicker : public Gfx_Event {};

struct SphereMapState
{
    u32 m_flags;
    u32 m_4;
    Vector2 m_scale;
    u16 m_texture;
    u16 m_textureAlpha;
    u16 m_textureAlt;
    SphereMapState() {}
};
class LightStateManager : public Gfx_Event
{
public:
    void AddLight(Color c);
    void AddLight(Color c, const Vector3& dir);
    void AddLight(Color c, const Vector& pos, float range);
    void AddLight(Color c, const Vector& pos, float range, const Vector& dir, float angle);
    void NewLightState();
};
class DrawCmdManager : public Gfx_Event
{
public:
    virtual void Event_BeginScene();
    bool Push(const DrawCmd& cmd);
    bool Pop(u32 count);
    void SetDefaultSphereMap(const SphereMapState& s);
    void SetSphereMap(const SphereMapState& s);
};

class Interface : public Gfx_Event
{
public:
    void* CreateBitBlt(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a, bool b);
    void* CreateSpriteAligned(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateLine(u32 count, BlendMode mode, u32 layer, bool a);
    void* CreateSpriteRotated(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateQuadFlat(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void* CreateQuadShaded(u32 count, u32 texture, BlendMode mode, u32 layer, bool a);
    void* CreateTriFan(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a);
    void SetQuadRepeat(bool u, bool v);
    void operator<<(const Flat::Line& p);
    void operator<<(const Flat::BitBlt& p);
    void operator<<(const Flat::SpriteA& p);
    void operator<<(const Flat::SpriteR& p);
    void operator<<(const Flat::QuadF& p);
    void operator<<(const Flat::QuadS& p);
    void operator<<(const Flat::VertexF& p);
};

struct ScenePos
{
    float x, y, z;
    ScenePos& operator=(const ScenePos& o) { x = o.x; y = o.y; z = o.z; return *this; }
    ScenePos& operator=(const Vector& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
struct Line3D { ScenePos a; Color ca; ScenePos b; Color cb; BlendMode mode; };
struct Sprite
{
    ScenePos pos;
    float size;
    float angle;
    Color color;
    u8 pad18[4];
    u16 texture;
    u8 pad1e;
    u8 flags;
};
struct HeatSprite
{
    ScenePos pos;
    float size;
    float strength;
    u8 pad14[4];
    Color color;
    Color color2;
    u16 texture;
    u8 pad22[2];
    u32 flags;
};
struct AlphaTri
{
    struct Vertex { ScenePos pos; float u, v; Color color; };
    Vertex v[3];
    u16 texture;
    u32 flags;
};

class SceneManager : public Gfx_Event
{
public:
    Line3D* Add3DLine();
    void Add3DLine(const Vector& a, const Vector& b, Color c);
    void Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views);
    Sprite* Add3DSprite(unsigned int texture);
    HeatSprite* AddHeatSprite(unsigned int texture);
    AlphaTri* Add3DTriangle();
    void DrawSphere(const Vector& c, float r, const Color col, char wire);
    void DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c);
    void BeginGroup_TriFlat(u32 texture, BlendMode mode);
    TriShaded* BeginGroupTriShaded(unsigned int texture, BlendMode mode);
    QuadFlat* BeginGroupQuadFlat(unsigned int texture, BlendMode mode);
    void EndGroup(u32 count);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views, bool flag);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, Set<ViewIndex> views);
    void DrawShape(const sbi::Shape::Header& shape, const Matrix& m, const AnimFrame* frame);
    void DrawShape(const sbi::Shape::Header& h, const Quaternion& q, const Vector& pos, const Vector& scale);
};
class FontManager : public Gfx_Event
{
public:
    enum Style { STYLE_0 };
    u32 Add(u16 texture, float w, float h, Style style, float spacing, int first);
    u32 AddFont(const FontHeader& h, u16 texture);
    bool Remove(u32 font);
    void SetCharacterSpacing(u32 font, u8 c, float before, float after);
    Vector2 GetPrintRect(const char* text, unsigned int font, float spacing);
    void Reset();
};

class TimeBar
{
public:
    u32 m_0;
    float m_time;
    bool m_enabled;
    float m_peak;
    u32 m_peakHold;
    Color m_color;

    __declspec(noinline) TimeBar();
    ~TimeBar() {}
    void CreateGUI(const char* name);
    void Peak();
    bool Render();
    float Reset() { m_time = 0; return m_time; }

    static int mVertical;
    static Flat::Line mLine;
    static Flat::QuadS mQuad;
};

class GFX_Base::TimeBars
{
public:
    class HeartBeat
    {
    public:
        TimeBar m_total; TimeBar m_18; TimeBar m_30; TimeBar m_48; u32 m_60;
        HeartBeat();
        ~HeartBeat() {}
        float Reset();
        TimeBar& Bar(int i) { return (&m_18)[i]; }     // the parts follow the total
    };
    class Begin
    {
    public:
        TimeBar m_total; TimeBar m_18; u32 m_30;
        Begin();
        ~Begin() {}
        float Reset();
        TimeBar& Bar(int i) { return (&m_18)[i]; }     // the parts follow the total
    };
    class Draw
    {
    public:
        TimeBar m_total; TimeBar m_18; TimeBar m_30; TimeBar m_48; TimeBar m_60; u32 m_78;
        Draw();
        ~Draw() {}
        float Reset();
        TimeBar& Bar(int i) { return (&m_18)[i]; }     // the parts follow the total
    };
    TimeBar m_total;
    TimeBars();
    void Reset();
    static HeartBeat heartBeat;
    static Begin begin;
    static Draw draw;
};

} // namespace Gfx

// GLOBAL: PMR 0x0081F150
Gfx::ColorPicker* Gfx::GFX_Base::m_pColorPicker = 0;
// GLOBAL: PMR 0x0081F154
Gfx::FontManager* Gfx::GFX_Base::m_pFontManager = 0;
// GLOBAL: PMR 0x0081F158
Gfx::DrawCmdManager* Gfx::GFX_Base::m_pDrawCmdManager = 0;
// GLOBAL: PMR 0x0081F15C
Gfx::LightStateManager* Gfx::GFX_Base::m_pLightManager = 0;
// GLOBAL: PMR 0x0081F160
Gfx::SceneManager* Gfx::GFX_Base::m_pSceneManager = 0;
// GLOBAL: PMR 0x0081F164
Gfx::TextureManager* Gfx::GFX_Base::m_pTextureManager = 0;
// GLOBAL: PMR 0x0081F168
Gfx::ShaderManager* Gfx::GFX_Base::m_pShaderManager = 0;
// GLOBAL: PMR 0x0081F16C
Gfx::RenderStateManager* Gfx::GFX_Base::m_pRenderStateManager = 0;
// GLOBAL: PMR 0x0081F170
Gfx::Viewport* Gfx::GFX_Base::m_pView = 0;
// GLOBAL: PMR 0x0081F174
Gfx::Display* Gfx::GFX_Base::m_pDisplay = 0;
// GLOBAL: PMR 0x0081F178
Gfx::Interface* Gfx::GFX_Base::m_pInterface = 0;
// GLOBAL: PMR 0x0081F17C
int Gfx::TimeBar::mVertical = 0;
// GLOBAL: PMR 0x0081F180
Gfx::Gfx_Event* Gfx::Gfx_Event::mObject[4][10] = { 0 };
// GLOBAL: PMR 0x0081F220
Gfx::Flat::Line Gfx::TimeBar::mLine;
// GLOBAL: PMR 0x0081F238
Gfx::Flat::QuadS Gfx::TimeBar::mQuad;

namespace Gfx { extern Set<ViewIndex> gSingleView; extern Set<ViewIndex> gMultiView; }
// GLOBAL: PMR 0x0050B8B0
Set<Gfx::ViewIndex> Gfx::gSingleView(1);
// GLOBAL: PMR 0x0050B8B4
Set<Gfx::ViewIndex> Gfx::gMultiView(0x1E);

// DYNINIT: PMR 0x004F70E0
Gfx::GFX_Base::TimeBars Gfx::GFX_Base::mTimeBar;
// DYNINIT: PMR 0x004F7100
Gfx::GFX_Base::TimeBars::HeartBeat Gfx::GFX_Base::TimeBars::heartBeat;
// DYNINIT: PMR 0x004F7120
Gfx::GFX_Base::TimeBars::Begin Gfx::GFX_Base::TimeBars::begin;
// DYNINIT: PMR 0x004F7140
Gfx::GFX_Base::TimeBars::Draw Gfx::GFX_Base::TimeBars::draw;

inline void CopyColor(Color& d, Color s) { *(u32*)&d = *(u32*)&s; }

// FUNCTION: PMR 0x004B3DE0 // PSP: Gfx::TimeBar::CreateGUI(const char*)
void Gfx::TimeBar::CreateGUI(const char*) {}

// FUNCTION: PMR 0x004B3DF0 // PSP: static Gfx::Gfx_Event::Init_()
void Gfx::Gfx_Event::Init_() {}

// FUNCTION: PMR 0x004B3E00 // PSP: Gfx::Gfx_Event::Add_(int)
void Gfx::Gfx_Event::Add_(int priority)
{
    Gfx_Event** row = mObject[0];
    for (int r = 0; r < 4; r++, row += 10) {
        Gfx_Event** p = row;
        if (priority > 0) {
            int i;
            for (i = 0; i < 10; i++)
                if (!row[i])
                    break;
            if (i < 10) {
                while (i != 0) {
                    row[i] = row[i - 1];
                    i--;
                }
                row[0] = this;
            }
        } else if (priority < 0) {
            int i;
            for (i = 9; i >= 0; i--)
                if (!row[i])
                    break;
            if (i >= 0) {
                if (i < 9) {
                    for (int j = i; j < 9; j++)
                        row[j] = row[j + 1];
                }
                row[9] = this;
            }
        } else {
            for (int k = 10; k != 0; k--, p++) {
                if (!*p) {
                    *p = this;
                    break;
                }
            }
        }
    }
}

// FUNCTION: PMR 0x004B3EB0 // PSP: Gfx::Gfx_Event::Remove_(Gfx::EventType)
void Gfx::Gfx_Event::Remove_(EventType type)
{
    Gfx_Event** p = mObject[type];
    for (int i = 10; i != 0; i--, p++)
        if (*p == this)
            *p = 0;
}

// FUNCTION: PMR 0x004B3EE0 // PSP: static Gfx::Gfx_Event::Callback_(Gfx::EventType)
void Gfx::Gfx_Event::Callback_(EventType type)
{
    Gfx_Event** p = mObject[type];
    Gfx_Event** end = p + 10;
    switch (type) {
    case EVENT_INITIALIZE:
        for (; p != end; p++)
            if (*p)
                (*p)->Event_Initialize();
        break;
    case EVENT_BEGINSCENE:
        for (; p != end; p++)
            if (*p)
                (*p)->Event_BeginScene();
        break;
    case EVENT_DRAWSCENE:
        for (; p != end; p++)
            if (*p)
                (*p)->Event_DrawScene();
        break;
    case EVENT_ENDSCENE:
        for (; p != end; p++)
            if (*p)
                (*p)->Event_EndScene();
        break;
    }
}

// FUNCTION: PMR 0x004B3F90 // PSP: Gfx::GFX_Base::CanCreateNewDisplay() const
bool Gfx::GFX_Base::CanCreateNewDisplay() const { return m_pDisplay == 0; }

// FUNCTION: PMR 0x004B3FA0 // PSP: Gfx::GFX_Base::SetCurrentDisplay(unsigned int)
bool Gfx::GFX_Base::SetCurrentDisplay(u32)
{
    m_pDisplay->SetFocus();
    return true;
}

// FUNCTION: PMR 0x004B3FB0 // PSP: Gfx::GFX_Base::GetCurrentDisplay()
u32 Gfx::GFX_Base::GetCurrentDisplay() { return 1; }

// FUNCTION: PMR 0x004B3FC0 // PSP: Gfx::GFX_Base::DestroyDisplay(unsigned int)
void Gfx::GFX_Base::DestroyDisplay(u32)
{
    if (m_pDisplay) {
        delete m_pDisplay;
        m_pDisplay = 0;
    }
}

// FUNCTION: PMR 0x004B3FE0 // PSP: Gfx::GFX_Base::Init(TimeService*)
bool Gfx::GFX_Base::Init(TimeService* time)
{
    if (m_initialised)
        return false;
    m_time = time;
    if (!Init_Display())
        return false;
    Gfx_Event::Callback_(EVENT_INITIALIZE);
    m_initialised = true;
    return true;
}

// FUNCTION: PMR 0x004B4030 // PSP: Gfx::GFX_Base::ClearScene(unsigned int)
void Gfx::GFX_Base::ClearScene(u32 count)
{
    while (count--) {
        BeginScene();
        DrawScene();
        EndScene();
    }
}

// FUNCTION: PMR 0x004B4060 // PSP: Gfx::GFX_Base::SetDisplaySize(unsigned int, unsigned int, unsigned int, float, unsigned int)
void Gfx::GFX_Base::SetDisplaySize(u32, u32 w, u32 h, float ratio, u32 c) { m_pDisplay->Resize(w, h, ratio, c); }

// FUNCTION: PMR 0x004B4090 // PSP: Gfx::GFX_Base::GetDisplaySize(int*, int*)
void Gfx::GFX_Base::GetDisplaySize(int* w, int* h)
{
    Display* d = m_pDisplay;
    *w = d->m_width;
    *h = d->m_height;
}

// FUNCTION: PMR 0x004B40B0 // PSP: Gfx::GFX_Base::GetDisplayWidth()
u32 Gfx::GFX_Base::GetDisplayWidth() { return m_pDisplay->m_width; }

// FUNCTION: PMR 0x004B40C0 // PSP: Gfx::GFX_Base::GetDisplayHeight()
u32 Gfx::GFX_Base::GetDisplayHeight() { return m_pDisplay->m_height; }

// FUNCTION: PMR 0x004B40D0 // PSP: Gfx::GFX_Base::GetDisplayBitDepth()
u32 Gfx::GFX_Base::GetDisplayBitDepth() { return 0; }

// FUNCTION: PMR 0x004B40E0 // PSP: Gfx::GFX_Base::GetDisplayRatio()
float Gfx::GFX_Base::GetDisplayRatio() { return m_pDisplay->m_ratio; }

// FUNCTION: PMR 0x004B40F0 // PSP: Gfx::GFX_Base::SetDisplayFormat(Gfx::OutputFormat)
void Gfx::GFX_Base::SetDisplayFormat(OutputFormat f) { m_pDisplay->SetOutputFormat(f); }

// FUNCTION: PMR 0x004B4100 // PSP: Gfx::GFX_Base::GetDisplayFormat()
Gfx::OutputFormat Gfx::GFX_Base::GetDisplayFormat() { return (OutputFormat)m_pDisplay->m_20; }

// FUNCTION: PMR 0x004B4110 // PSP: Gfx::GFX_Base::SetDisplayPosition(int, int)
void Gfx::GFX_Base::SetDisplayPosition(int x, int y) { m_pDisplay->SetPosition(x, y); }

// FUNCTION: PMR 0x004B4120 // PSP: Gfx::GFX_Base::GetTargetFrameRate()
u32 Gfx::GFX_Base::GetTargetFrameRate() { return m_pDisplay->GetTargetFrameRate(); }

// FUNCTION: PMR 0x004B4130 // PSP: Gfx::GFX_Base::LockFrameRate(unsigned int)
void Gfx::GFX_Base::LockFrameRate(u32 fps)
{
    TimeHandler_LockFrameRate(ftol(1000.0f / (int)fps));
    m_pDisplay->SetFrameLock(fps);
}

// FUNCTION: PMR 0x004B4160 // PSP: Gfx::GFX_Base::GetVSyncCount()
u32 Gfx::GFX_Base::GetVSyncCount() { return m_pDisplay->GetVSyncCount(); }

// FUNCTION: PMR 0x004B4170 // PSP: Gfx::GFX_Base::SetVSyncWait(unsigned int)
void Gfx::GFX_Base::SetVSyncWait(u32 count) { m_pDisplay->WaitVSync(count); }

// FUNCTION: PMR 0x004B4180 // PSP: Gfx::GFX_Base::SetBackgroundColor(Color)
void Gfx::GFX_Base::SetBackgroundColor(Color c) { m_pDisplay->SetBackgroundColor(c); }

// FUNCTION: PMR 0x004B4190 // PSP: Gfx::GFX_Base::EnableClearBuffer(bool)
void Gfx::GFX_Base::EnableClearBuffer(bool on) { m_pDisplay->m_clearBuffer = on; }

// FUNCTION: PMR 0x004B41A0 // PSP: Gfx::GFX_Base::SwapBuffers(bool)
void Gfx::GFX_Base::SwapBuffers(bool wait) { m_pDisplay->SwapBuffers(wait); }

// FUNCTION: PMR 0x004B41B0 // PSP: Gfx::GFX_Base::ClearBuffer()
void Gfx::GFX_Base::ClearBuffer() { m_pDisplay->ClearBuffer(); }

// FUNCTION: PMR 0x004B41C0 // PSP: Gfx::GFX_Base::LoadBuffer(const void*, unsigned int, unsigned int, Gfx::PixelType, float, Gfx::DisplayScale)
void Gfx::GFX_Base::LoadBuffer(const void* data, u32 w, u32 h, PixelType type, float scale, DisplayScale mode)
{
    m_pDisplay->LoadBuffer(data, w, h, type, scale, mode);
}

// FUNCTION: PMR 0x004B41D0 // PSP: Gfx::GFX_Base::SaveBuffer(void (*)(const void*, unsigned int, unsigned int, Gfx::PixelType, float))
void Gfx::GFX_Base::SaveBuffer(Gfx::Display::SaveFn fn) { m_pDisplay->m_saveBuffer = fn; }

// FUNCTION: PMR 0x004B41E0 // PSP: Gfx::GFX_Base::RevertBuffer()
void Gfx::GFX_Base::RevertBuffer() { m_pDisplay->RevertBuffer(); }

// FUNCTION: PMR 0x004B41F0 // PSP: Gfx::GFX_Base::SetCurrentViewport(Gfx::ViewIndex)
void Gfx::GFX_Base::SetCurrentViewport(ViewIndex view) { m_pDisplay->SetCurrentViewport(view); }

// FUNCTION: PMR 0x004B4200 // PSP: Gfx::GFX_Base::GetCurrentViewport()
Gfx::ViewIndex Gfx::GFX_Base::GetCurrentViewport() { return (ViewIndex)m_pDisplay->m_4; }

// FUNCTION: PMR 0x004B4210 // PSP: Gfx::GFX_Base::SetViewportSize(unsigned int, unsigned int, unsigned int, unsigned int, Gfx::ViewScale)
void Gfx::GFX_Base::SetViewportSize(u32 x, u32 y, u32 w, u32 h, ViewScale scale)
{
    m_pDisplay->SetViewportSize((ViewIndex)m_pDisplay->m_4, x, y, x + w, y + h, scale);
}

// FUNCTION: PMR 0x004B4240 // PSP: Gfx::GFX_Base::GetViewportSize(int*, int*, int*, int*)
void Gfx::GFX_Base::GetViewportSize(int* x, int* y, int* w, int* h)
{
    int x0, y0, x1, y1;
    m_pDisplay->GetViewportSize((ViewIndex)m_pDisplay->m_4, x0, y0, x1, y1);
    *x = x0;
    *y = y0;
    *w = x1 - x0;
    *h = y1 - y0;
}

// FUNCTION: PMR 0x004B42A0 // PSP: Gfx::GFX_Base::GetViewportWidth()
u32 Gfx::GFX_Base::GetViewportWidth() { return m_pView->m_width; }

// FUNCTION: PMR 0x004B42B0 // PSP: Gfx::GFX_Base::GetViewportHeight()
u32 Gfx::GFX_Base::GetViewportHeight() { return m_pView->m_height; }

// FUNCTION: PMR 0x004B42C0 // PSP: Gfx::GFX_Base::GetInterfaceRect(Vector*)
void Gfx::GFX_Base::GetInterfaceRect(Vector* rect) { m_pView->GetInterfaceRect(rect); }

// FUNCTION: PMR 0x004B42D0 // PSP: Gfx::GFX_Base::GetViewportRelativeAspect()
float Gfx::GFX_Base::GetViewportRelativeAspect() { return m_pView->GetRelativeAspectRatio(); }

// FUNCTION: PMR 0x004B42E0 // PSP: Gfx::GFX_Base::SetViewportState(Gfx::ViewIndex, bool)
void Gfx::GFX_Base::SetViewportState(ViewIndex view, bool on) { m_pDisplay->SetViewportState(view, on); }

// FUNCTION: PMR 0x004B42F0 // PSP: Gfx::GFX_Base::SetFog(Gfx::FogType, float, float, Color)
void Gfx::GFX_Base::SetFog(FogType type, float n, float f, Color c) { m_pView->SetFogMode(f > g_4F84B8, type, n, f, c); }

// FUNCTION: PMR 0x004B4330 // PSP: Gfx::GFX_Base::EnableFog(bool)
void Gfx::GFX_Base::EnableFog(bool on) { m_pView->EnableFog(on); }

// FUNCTION: PMR 0x004B4340 // PSP: Gfx::GFX_Base::SetOverlay(Color, Gfx::BlendMode, bool)
void Gfx::GFX_Base::SetOverlay(Color c, BlendMode mode, bool front) { m_pView->SetOverlay(c, mode, front); }

// FUNCTION: PMR 0x004B4350 // PSP: Gfx::GFX_Base::SetEdgeBlur(const Vector2&, unsigned short, float, float)
void Gfx::GFX_Base::SetEdgeBlur(const Vector2& center, u16 texture, float a, float b) { m_pView->SetEdgeBlur(center, texture, a, b); }

// FUNCTION: PMR 0x004B4360 // PSP: Gfx::GFX_Base::SetWorldMatrix(const Matrix&)
void Gfx::GFX_Base::SetWorldMatrix(const Matrix& m) { m_pView->SetWorldMatrix(m); }

// FUNCTION: PMR 0x004B4370 sym=?SetCameraMatrix@GFX_Base@Gfx@@QAEXABVMatrix@@@Z // PSP: Gfx::GFX_Base::SetCameraMatrix(const Matrix&)
void Gfx::GFX_Base::SetCameraMatrix(const Matrix& m) { m_pView->SetCameraMatrix(m); }

// FUNCTION: PMR 0x004B4380 sym=?SetCameraMatrix@GFX_Base@Gfx@@QAEXABVVector@@000@Z // PSP: Gfx::GFX_Base::SetCameraMatrix(const Vector&, const Vector&, const Vector&, const Vector&)
void Gfx::GFX_Base::SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right)
{
    m_pView->SetCameraMatrix(pos, at, up, right);
}

// FUNCTION: PMR 0x004B4390 // PSP: Gfx::GFX_Base::SetViewScale(const Vector&)
void Gfx::GFX_Base::SetViewScale(const Vector& scale) { m_pView->SetViewScale(scale); }

// FUNCTION: PMR 0x004B43A0 // PSP: Gfx::GFX_Base::SetAsOrthoView(bool)
void Gfx::GFX_Base::SetAsOrthoView(bool on) { m_pView->m_ortho = on; }

// FUNCTION: PMR 0x004B43C0 // PSP: Gfx::GFX_Base::GetCameraPosition()
const Vector& Gfx::GFX_Base::GetCameraPosition() { return m_pView->CameraRow(3); }

// FUNCTION: PMR 0x004B43D0 // PSP: Gfx::GFX_Base::GetCameraPosition(Gfx::ViewIndex)
const Vector& Gfx::GFX_Base::GetCameraPosition(ViewIndex view) { return m_pDisplay->m_views[view]->CameraRow(3); }

// FUNCTION: PMR 0x004B43F0 // PSP: Gfx::GFX_Base::SetProjectionAngle(float)
void Gfx::GFX_Base::SetProjectionAngle(float angle) { m_pView->SetProjectionAngle(angle); }

// FUNCTION: PMR 0x004B4400 // PSP: Gfx::GFX_Base::GetProjectionAngle()
float Gfx::GFX_Base::GetProjectionAngle() { return m_pView->m_projectionAngle * 2 * (180.0f / PI); }

// FUNCTION: PMR 0x004B4420 // PSP: Gfx::GFX_Base::SetClipDistances(float, float)
void Gfx::GFX_Base::SetClipDistances(float n, float f) { m_pView->SetClipDistances(n, f); }

// FUNCTION: PMR 0x004B4430 // PSP: Gfx::GFX_Base::SetNearClipDistance(float)
void Gfx::GFX_Base::SetNearClipDistance(float n) { m_pView->SetClipDistances(n, m_pView->m_far); }

// FUNCTION: PMR 0x004B4450 // PSP: Gfx::GFX_Base::SetFarClipDistance(float)
void Gfx::GFX_Base::SetFarClipDistance(float f) { m_pView->SetClipDistances(m_pView->m_near, f); }

// FUNCTION: PMR 0x004B4470 // PSP: Gfx::GFX_Base::GetFarClipDistance()
float Gfx::GFX_Base::GetFarClipDistance() { return m_pView->m_far; }

// FUNCTION: PMR 0x004B4480 // PSP: Gfx::GFX_Base::GetFrustumPlane(unsigned int)
const Plane* Gfx::GFX_Base::GetFrustumPlane(u32 index) { return &m_pView->m_frustum[index]; }

// FUNCTION: PMR 0x004B44A0 // PSP: Gfx::GFX_Base::EnableLOD(bool)
void Gfx::GFX_Base::EnableLOD(bool on) { m_pView->m_lodEnabled = on; }

// FUNCTION: PMR 0x004B44C0 // PSP: Gfx::GFX_Base::FrustumSphereTest(const Vector&, float)
int Gfx::GFX_Base::FrustumSphereTest(const Vector& c, float r) { return m_pView->FrustumSphereTest(c, r); }

// FUNCTION: PMR 0x004B44D0 // PSP: Gfx::GFX_Base::WorldTo2DSpace(const Vector&, Vector*)
void Gfx::GFX_Base::WorldTo2DSpace(const Vector& p, Vector* out) { m_pView->WorldTo2DSpace(p, out); }

// FUNCTION: PMR 0x004B44E0 // PSP: Gfx::GFX_Base::Convert2DSpaceToWorldSpace(const Vector2i&, Vector*, Vector*)
void Gfx::GFX_Base::Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* a, Vector* b) { m_pView->Convert2DSpaceToWorldSpace(p, a, b); }

// FUNCTION: PMR 0x004B44F0 // PSP: Gfx::GFX_Base::WorldToProjectedSpace(const Vector&, Vector*)
void Gfx::GFX_Base::WorldToProjectedSpace(const Vector& p, Vector* out) { m_pView->WorldToProjectedSpace(p, out); }

// FUNCTION: PMR 0x004B4500 // PSP: Gfx::GFX_Base::ProjectedTo2DSpace(const Vector&, Vector2*)
void Gfx::GFX_Base::ProjectedTo2DSpace(const Vector& p, Vector2* out) { m_pView->ProjectedTo2DSpace(p, out); }

// FUNCTION: PMR 0x004B4510 // PSP: Gfx::GFX_Base::ScreenToLogical(const Vector2i&)
Vector2 Gfx::GFX_Base::ScreenToLogical(const Vector2i& p)
{
    return Vector2(p.x * m_pView->m_logicalScale.x, p.y * m_pView->m_logicalScale.y);
}

// FUNCTION: PMR 0x004B4540 // PSP: Gfx::GFX_Base::LogicalToScreen(const Vector2&)
Vector2i Gfx::GFX_Base::LogicalToScreen(const Vector2& p)
{
    const Vector2& scale = m_pView->m_screenScale;
    return Vector2i(ftol(scale.x * p.x), ftol(m_pView->m_screenScale.y * p.y));
}

// FUNCTION: PMR 0x004B4590 // PSP: Gfx::GFX_Base::ProcessTexture(const Gfx::TexHeader&)
void Gfx::GFX_Base::ProcessTexture(const TexHeader& h) { m_pTextureManager->PostProcess(h); }

// FUNCTION: PMR 0x004B45A0 // PSP: Gfx::GFX_Base::LoadTexture(const Gfx::TexHeader&)
u16 Gfx::GFX_Base::LoadTexture(const TexHeader& h) { return m_pTextureManager->Load(h, 0xFFFF); }

// FUNCTION: PMR 0x004B45C0 // PSP: Gfx::GFX_Base::UnloadTexture(unsigned short)
void Gfx::GFX_Base::UnloadTexture(u16 id) { m_pTextureManager->Unload(id); }

// FUNCTION: PMR 0x004B45E0 // PSP: Gfx::GFX_Base::GetTextureHeader(unsigned short)
const Gfx::TexHeader* Gfx::GFX_Base::GetTextureHeader(u16 id) { return m_pTextureManager->GetHeader(id); }

// FUNCTION: PMR 0x004B4600 // PSP: Gfx::GFX_Base::GetTextureSize(unsigned short, unsigned short*, unsigned short*)
void Gfx::GFX_Base::GetTextureSize(u16 id, u16* w, u16* h) { m_pTextureManager->GetSize(id, w, h); }

// FUNCTION: PMR 0x004B4620 // PSP: Gfx::GFX_Base::SetTextureFilter(Gfx::TextureFilter)
void Gfx::GFX_Base::SetTextureFilter(TextureFilter f) { m_pTextureManager->SetFilter(f); }

// FUNCTION: PMR 0x004B4630 // PSP: Gfx::GFX_Base::SetTextureFunction(Gfx::TextureFunction)
void Gfx::GFX_Base::SetTextureFunction(TextureFunction f) { m_pTextureManager->SetFunction(f); }

// FUNCTION: PMR 0x004B4640 // PSP: Gfx::GFX_Base::SetEnvironmentMapMode(unsigned short)
void Gfx::GFX_Base::SetEnvironmentMapMode(u16) {}

// FUNCTION: PMR 0x004B4650 // PSP: Gfx::GFX_Base::PushDrawCmd(const Gfx::DrawCmd&)
void Gfx::GFX_Base::PushDrawCmd(const DrawCmd& cmd) { m_pDrawCmdManager->Push(cmd); }

// FUNCTION: PMR 0x004B4660 // PSP: Gfx::GFX_Base::PopDrawCmd(unsigned int)
void Gfx::GFX_Base::PopDrawCmd(u32 count) { m_pDrawCmdManager->Pop(count); }

// FUNCTION: PMR 0x004B4670 // PSP: Gfx::GFX_Base::AddAmbientLight(Color)
void Gfx::GFX_Base::AddAmbientLight(Color c) { m_pLightManager->AddLight(c); }

// FUNCTION: PMR 0x004B4680 // PSP: Gfx::GFX_Base::AddDirectionalLight(Color, const Vector&)
void Gfx::GFX_Base::AddDirectionalLight(Color c, const Vector& dir) { m_pLightManager->AddLight(c, (const Vector3&)dir); }

// FUNCTION: PMR 0x004B4690 // PSP: Gfx::GFX_Base::AddPointLight(Color, const Vector&, float)
void Gfx::GFX_Base::AddPointLight(Color c, const Vector& pos, float range) { m_pLightManager->AddLight(c, pos, range); }

// FUNCTION: PMR 0x004B46A0 // PSP: Gfx::GFX_Base::AddSpotLight(Color, const Vector&, float, const Vector&, float)
void Gfx::GFX_Base::AddSpotLight(Color c, const Vector& pos, float range, const Vector& dir, float angle)
{
    m_pLightManager->AddLight(c, pos, range, dir, angle);
}

// FUNCTION: PMR 0x004B46B0 // PSP: Gfx::GFX_Base::NewLightState()
void Gfx::GFX_Base::NewLightState() { m_pLightManager->NewLightState(); }

// FUNCTION: PMR 0x004B46C0 // PSP: Gfx::GFX_Base::CreateLine(unsigned int, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateLine(u32 count, BlendMode mode, u32 layer, bool a) { return m_pInterface->CreateLine(count, mode, layer, a); }

// FUNCTION: PMR 0x004B46D0 // PSP: Gfx::GFX_Base::CreateBitBlt(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool, bool)
void* Gfx::GFX_Base::CreateBitBlt(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a, bool b)
{
    return m_pInterface->CreateBitBlt(count, texture, c, mode, layer, a, b);
}

// FUNCTION: PMR 0x004B46E0 // PSP: Gfx::GFX_Base::CreateSpriteAligned(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateSpriteAligned(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a)
{
    return m_pInterface->CreateSpriteAligned(count, texture, c, mode, layer, a);
}

// FUNCTION: PMR 0x004B46F0 // PSP: Gfx::GFX_Base::CreateSpriteRotated(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateSpriteRotated(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a)
{
    return m_pInterface->CreateSpriteRotated(count, texture, c, mode, layer, a);
}

// FUNCTION: PMR 0x004B4700 // PSP: Gfx::GFX_Base::CreateQuadFlat(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateQuadFlat(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a)
{
    return m_pInterface->CreateQuadFlat(count, texture, c, mode, layer, a);
}

// FUNCTION: PMR 0x004B4710 // PSP: Gfx::GFX_Base::CreateQuadShaded(unsigned int, unsigned int, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateQuadShaded(u32 count, u32 texture, BlendMode mode, u32 layer, bool a)
{
    return m_pInterface->CreateQuadShaded(count, texture, mode, layer, a);
}

// FUNCTION: PMR 0x004B4720 // PSP: Gfx::GFX_Base::CreateTriFan(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::GFX_Base::CreateTriFan(u32 count, u32 texture, Color c, BlendMode mode, u32 layer, bool a)
{
    return m_pInterface->CreateTriFan(count, texture, c, mode, layer, a);
}

// FUNCTION: PMR 0x004B4730 // PSP: Gfx::GFX_Base::SetQuadRepeat(bool, bool)
void Gfx::GFX_Base::SetQuadRepeat(bool u, bool v) { m_pInterface->SetQuadRepeat(u, v); }

// FUNCTION: PMR 0x004B4740 sym=?Add@GFX_Base@Gfx@@QAEXABULine@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::Line&)
void Gfx::GFX_Base::Add(const Flat::Line& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B4750 sym=?Add@GFX_Base@Gfx@@QAEXABUBitBlt@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::BitBlt&)
void Gfx::GFX_Base::Add(const Flat::BitBlt& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B4760 sym=?Add@GFX_Base@Gfx@@QAEXABUSpriteA@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::SpriteA&)
void Gfx::GFX_Base::Add(const Flat::SpriteA& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B4770 sym=?Add@GFX_Base@Gfx@@QAEXABUSpriteR@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::SpriteR&)
void Gfx::GFX_Base::Add(const Flat::SpriteR& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B4780 sym=?Add@GFX_Base@Gfx@@QAEXABUQuadF@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::QuadF&)
void Gfx::GFX_Base::Add(const Flat::QuadF& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B4790 sym=?Add@GFX_Base@Gfx@@QAEXABUQuadS@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::QuadS&)
void Gfx::GFX_Base::Add(const Flat::QuadS& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B47A0 sym=?Add@GFX_Base@Gfx@@QAEXABUVertexF@Flat@2@@Z // PSP: Gfx::GFX_Base::Add(const Gfx::Flat::VertexF&)
void Gfx::GFX_Base::Add(const Flat::VertexF& p) { *m_pInterface << p; }

// FUNCTION: PMR 0x004B47B0 sym=?Add3DLine@GFX_Base@Gfx@@QAEXABVVector@@0UColor@@@Z // PSP: Gfx::GFX_Base::Add3DLine(const Vector&, const Vector&, Color)
void Gfx::GFX_Base::Add3DLine(const Vector& a, const Vector& b, Color c) { m_pSceneManager->Add3DLine(a, b, c); }

// FUNCTION: PMR 0x004B47C0 sym=?Add3DLine@GFX_Base@Gfx@@QAEXABVVector@@UColor@@01W4BlendMode@2@@Z // PSP: Gfx::GFX_Base::Add3DLine(const Vector&, Color, const Vector&, Color, Gfx::BlendMode)
void Gfx::GFX_Base::Add3DLine(const Vector& a, Color ca, const Vector& b, Color cb, BlendMode mode)
{
    Line3D* l = m_pSceneManager->Add3DLine();
    l->a = a;
    l->ca = ca;
    l->b = b;
    l->cb = cb;
    l->mode = mode;
}

// FUNCTION: PMR 0x004B4810 sym=?Add3DLine@GFX_Base@Gfx@@QAEPAULine3D@2@XZ // PSP: Gfx::GFX_Base::Add3DLine()
Gfx::Line3D* Gfx::GFX_Base::Add3DLine() { return m_pSceneManager->Add3DLine(); }

// FUNCTION: PMR 0x004B4820 // PSP: Gfx::GFX_Base::Add3DSprite(const Gfx::Sprite&) // STANDIN: colour copied through a by-value word-copy helper
void Gfx::GFX_Base::Add3DSprite(const Sprite& s)
{
    Sprite* d = m_pSceneManager->Add3DSprite(s.texture);
    d->pos = s.pos;
    d->size = s.size;
    d->angle = s.angle;
    CopyColor(d->color, s.color);
    d->flags = s.flags;
}

// FUNCTION: PMR 0x004B4870 sym=?Add3DSprite@GFX_Base@Gfx@@QAEPAUSprite@2@G@Z // PSP: Gfx::GFX_Base::Add3DSprite(unsigned short)
Gfx::Sprite* Gfx::GFX_Base::Add3DSprite(u16 texture) { return m_pSceneManager->Add3DSprite(texture); }

// FUNCTION: PMR 0x004B4890 // PSP: Gfx::GFX_Base::AddHeatSprite(const Gfx::HeatSprite&) // STANDIN: colours copied through a by-value word-copy helper
void Gfx::GFX_Base::AddHeatSprite(const HeatSprite& s)
{
    HeatSprite* d = m_pSceneManager->AddHeatSprite(s.texture);
    d->pos = s.pos;
    d->size = s.size;
    d->strength = s.strength;
    CopyColor(d->color, s.color);
    CopyColor(d->color2, s.color2);
    d->flags = s.flags;
}

// FUNCTION: PMR 0x004B48E0 sym=?AddHeatSprite@GFX_Base@Gfx@@QAEPAUHeatSprite@2@G@Z // PSP: Gfx::GFX_Base::AddHeatSprite(unsigned short)
Gfx::HeatSprite* Gfx::GFX_Base::AddHeatSprite(u16 texture) { return m_pSceneManager->AddHeatSprite(texture); }

// FUNCTION: PMR 0x004B4900 // PSP: Gfx::GFX_Base::Add3DTriangle()
Gfx::AlphaTri* Gfx::GFX_Base::Add3DTriangle() { return m_pSceneManager->Add3DTriangle(); }

// FUNCTION: PMR 0x004B4910 // PSP: Gfx::GFX_Base::BeginGroup_TriFlat(unsigned short, Gfx::BlendMode)
void Gfx::GFX_Base::BeginGroup_TriFlat(u16 texture, BlendMode mode) { m_pSceneManager->BeginGroup_TriFlat(texture, mode); }

// FUNCTION: PMR 0x004B4930 // PSP: Gfx::GFX_Base::BeginGroup_TriShaded(unsigned short, Gfx::BlendMode)
Gfx::TriShaded* Gfx::GFX_Base::BeginGroup_TriShaded(u16 texture, BlendMode mode) { return m_pSceneManager->BeginGroupTriShaded(texture, mode); }

// FUNCTION: PMR 0x004B4950 // PSP: Gfx::GFX_Base::BeginGroup_QuadFlat(unsigned short, Gfx::BlendMode)
Gfx::QuadFlat* Gfx::GFX_Base::BeginGroup_QuadFlat(u16 texture, BlendMode mode) { return m_pSceneManager->BeginGroupQuadFlat(texture, mode); }

// FUNCTION: PMR 0x004B4970 // PSP: Gfx::GFX_Base::EndGroup(unsigned int)
void Gfx::GFX_Base::EndGroup(u32 count) { m_pSceneManager->EndGroup(count); }

// FUNCTION: PMR 0x004B4980 // PSP: Gfx::GFX_Base::ShapeVersion()
u16 Gfx::GFX_Base::ShapeVersion() { return m_pShaderManager->ShapeVersion(); }

// FUNCTION: PMR 0x004B4990 // PSP: Gfx::GFX_Base::DrawShape(const sbi::Shape::Header&, const Quaternion&, const Vector&, const Vector&)
void Gfx::GFX_Base::DrawShape(const sbi::Shape::Header& h, const Quaternion& q, const Vector& pos, const Vector& scale)
{
    m_pSceneManager->DrawShape(h, q, pos, scale);
}

// FUNCTION: PMR 0x004B49A0 // PSP: Gfx::GFX_Base::DrawSphere(const Vector&, float, const Color, char)
void Gfx::GFX_Base::DrawSphere(const Vector& c, float r, const Color col, char wire) { m_pSceneManager->DrawSphere(c, r, col, wire); }

// FUNCTION: PMR 0x004B49B0 sym=?DrawBoundingBox@GFX_Base@Gfx@@QAEXABVVector@@ABUBoundingBox@@UColor@@@Z // PSP: Gfx::GFX_Base::DrawBoundingBox(const Vector&, const BoundingBox&, const Color)
void Gfx::GFX_Base::DrawBoundingBox(const Vector& pos, const BoundingBox& box, const Color c)
{
    Matrix m;
    m.Identity();
    *(Vector*)m.m[3] = pos;
    m_pSceneManager->DrawBoundingBox(m, box, c);
}

// FUNCTION: PMR 0x004B49F0 // PSP: Gfx::GFX_Base::DrawBoundingBox(const Matrix&, const BoundingBox&, const Color)
void Gfx::GFX_Base::DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c) { m_pSceneManager->DrawBoundingBox(m, box, c); }

// FUNCTION: PMR 0x004B4A00 // PSP: Gfx::GFX_Base::AnimExtractKeyFrame(const Gfx::AnimationData*, float, Gfx::AnimNode*, unsigned int)
void Gfx::GFX_Base::AnimExtractKeyFrame(const AnimationData* data, float t, AnimNode* nodes, u32)
{
    Gfx::AnimExtractKeyFrame(data, t, nodes);
}

// FUNCTION: PMR 0x004B4A20 // PSP: Gfx::GFX_Base::AnimCombineKeyFrame(const Gfx::AnimationData*, float, Gfx::AnimNode*, unsigned int)
void Gfx::GFX_Base::AnimCombineKeyFrame(const AnimationData* data, float t, AnimNode* nodes, u32 count)
{
    Gfx::AnimCombineKeyFrame(data, t, nodes, count);
}

// FUNCTION: PMR 0x004B4A40 // PSP: Gfx::GFX_Base::AnimTraverseHeirarchyToMatrices(const Gfx::AnimNode*, unsigned int, Gfx::AnimFrame*)
void Gfx::GFX_Base::AnimTraverseHeirarchyToMatrices(const AnimNode* node, u32 count, AnimFrame* frame)
{
    Gfx::AnimTraverseHeirarchyToMatrices(node, count, frame->m_matrices);
}

// FUNCTION: PMR 0x004B4A60 // PSP: Gfx::GFX_Base::DrawAnimShapeAux(const sbi::Shape::Header&, const Gfx::AnimFrame*, unsigned int, const Matrix&)
void Gfx::GFX_Base::DrawAnimShapeAux(const sbi::Shape::Header& h, const AnimFrame* frame, u32, const Matrix& m)
{
    m_pSceneManager->DrawShape(h, m, frame);
}

// FUNCTION: PMR 0x004B4A80 sym=?AddFont@GFX_Base@Gfx@@QAEIGMMIMH@Z // PSP: Gfx::GFX_Base::AddFont(unsigned short, float, float, unsigned int, float, int)
u32 Gfx::GFX_Base::AddFont(u16 texture, float w, float h, u32 count, float spacing, int first)
{
    return m_pFontManager->Add(texture, w, h, (FontManager::Style)count, spacing, first);
}

// FUNCTION: PMR 0x004B4A90 sym=?AddFont@GFX_Base@Gfx@@QAEIABUFontHeader@2@G@Z // PSP: Gfx::GFX_Base::AddFont(const Gfx::FontHeader&, unsigned short)
u32 Gfx::GFX_Base::AddFont(const FontHeader& h, u16 texture) { return m_pFontManager->AddFont(h, texture); }

// FUNCTION: PMR 0x004B4AA0 // PSP: Gfx::GFX_Base::ReleaseFont(unsigned int)
void Gfx::GFX_Base::ReleaseFont(u32 font) { m_pFontManager->Remove(font); }

// FUNCTION: PMR 0x004B4AB0 // PSP: Gfx::GFX_Base::SetCharacterSpacing(unsigned int, unsigned char, float, float)
void Gfx::GFX_Base::SetCharacterSpacing(u32 font, u8 c, float before, float after) { m_pFontManager->SetCharacterSpacing(font, c, before, after); }

// FUNCTION: PMR 0x004B4AC0 // PSP: Gfx::GFX_Base::GetPrintRect(const char*, unsigned int, float, float*, float*)
void Gfx::GFX_Base::GetPrintRect(const char* text, u32 font, float spacing, float* w, float* h)
{
    Vector2 r = m_pFontManager->GetPrintRect(text, font, spacing);
    *w = r.x;
    *h = r.y;
}

// FUNCTION: PMR 0x004B4B00 // PSP: Gfx::GFX_Base::FontManagerInit()
void Gfx::GFX_Base::FontManagerInit() { m_pFontManager->Reset(); }

// FUNCTION: PMR 0x004B4B10 // PSP: Gfx::TimeBar::TimeBar()
Gfx::TimeBar::TimeBar()
{
    m_time = 0;
    m_color.r = 0xFF;
    m_color.g = 0;
    m_color.b = 0;
    m_color.a = 0xC0;
    m_enabled = 1;
    m_peak = 0;
    m_peakHold = 0;
}

// FUNCTION: PMR 0x004B4B30 // PSP: Gfx::TimeBar::Peak()
void Gfx::TimeBar::Peak()
{
    float peak = m_time * 54 * 320;
    GFX_Base* gfx = Singleton<GFX_Base>::pSingleton;
    if (m_peak <= peak) {
        m_peakHold = gfx->GetVSyncCount() + gfx->GetTargetFrameRate();
        m_peak = peak;
    } else if (m_peakHold < gfx->GetVSyncCount())
        m_peak = peak;
    mLine.a.y = mLine.b.y;
    mLine.b.y += 12;
    if (m_peak >= 1) {
        mLine.ca = m_color;
        mLine.cb = Color(m_color.r >> 1, m_color.g >> 1, m_color.b >> 1, m_color.a >> 1);
        mLine.a.x = mLine.b.x = m_peak + 32;
        *GFX_Base::m_pInterface << mLine;
    }
    mLine.b.y += 2;
}

// FUNCTION: PMR 0x004B4C30 // PSP: Gfx::TimeBar::Render()
bool Gfx::TimeBar::Render()
{
    if (m_enabled) {
        mQuad.v[0].color = mQuad.v[1].color = Color(m_color.r >> 1, m_color.g >> 1, m_color.b >> 1, m_color.a >> 1);
        mQuad.v[3].color = mQuad.v[2].color = Color(m_color.r >> 2, m_color.g >> 2, m_color.b >> 2, m_color.a >> 2);
        if (mVertical)
            mQuad.v[1].x = mQuad.v[0].x;
        else {
            float x = mQuad.v[1].x;
            mQuad.v[3].x = x;
            mQuad.v[0].x = x;
        }
        if (m_time > 0) {
            mQuad.v[2].x = mQuad.v[1].x = mQuad.v[1].x + m_time * 54 * 320;
            *GFX_Base::m_pInterface << mQuad;
        }
    }
    if (m_enabled) {
        if (mVertical) {
            mQuad.v[0].y = mQuad.v[1].y += 14;
            mQuad.v[3].y = mQuad.v[2].y += 14;
        } else if (mQuad.v[1].x > 640) {
            mQuad.v[2].x = mQuad.v[1].x = 640;
        }
    }
    return m_enabled;
}

// FUNCTION: PMR 0x004B4D90 // PSP: Gfx::Gfx_Event::~Gfx_Event()
Gfx::Gfx_Event::~Gfx_Event()
{
    Gfx_Event** row = mObject[0];
    for (int i = 0; i < 4; i++, row += 10) {
        Gfx_Event** p = row;
        for (int j = 0; j < 10; j++, p++)
            if (*p == this)
                *p = 0;
    }
}

// FUNCTION: PMR 0x004B4DD0 // PSP: Gfx::GFX_Base::GFX_Base()
Gfx::GFX_Base::GFX_Base()
{
    m_pDisplay = 0;
    m_pShaderManager = 0;
    m_pRenderStateManager = 0;
    m_pSceneManager = 0;
    m_pTextureManager = 0;
    m_pLightManager = 0;
    m_pDrawCmdManager = 0;
    m_pFontManager = 0;
    m_pColorPicker = 0;
    m_initialised = 0;
}

// FUNCTION: PMR 0x004B4E20 // PSP: Gfx::GFX_Base::~GFX_Base()
// FUNCTION: PMR 0x004B5490 sym=??1?$Singleton@VGFX_Base@Gfx@@@@QAE@XZ
Gfx::GFX_Base::~GFX_Base()
{
    delete m_pShaderManager;
    delete m_pRenderStateManager;
    delete m_pSceneManager;
    delete m_pTextureManager;
    delete m_pLightManager;
    delete m_pDrawCmdManager;
    delete m_pFontManager;
    delete m_pColorPicker;
    delete m_pInterface;
}

// FUNCTION: PMR 0x004B4F00 // PSP: Gfx::GFX_Base::TimeBars::HeartBeat::Reset()
float Gfx::GFX_Base::TimeBars::HeartBeat::Reset()
{
    m_total.m_time = 0;
    for (int i = 2; i >= 0; i--)
        m_total.m_time -= Bar(i).Reset();
    return 0;
}

// FUNCTION: PMR 0x004B4F30 // PSP: Gfx::GFX_Base::TimeBars::Begin::Reset()
float Gfx::GFX_Base::TimeBars::Begin::Reset()
{
    m_total.m_time = 0;
    m_total.m_time -= Bar(0).Reset();
    return 0;
}

// FUNCTION: PMR 0x004B4F50 // PSP: Gfx::GFX_Base::TimeBars::Draw::Reset()
float Gfx::GFX_Base::TimeBars::Draw::Reset()
{
    m_total.m_time = 0;
    for (int i = 0; i < 4; i++)
        m_total.m_time -= Bar(i).Reset();
    return 0;
}

// FUNCTION: PMR 0x004B4F80 // PSP: Gfx::GFX_Base::TimeBars::Reset()
void Gfx::GFX_Base::TimeBars::Reset()
{
    m_total.m_time = 0;
    heartBeat.Reset();
    begin.Reset();
    draw.Reset();
}

// FUNCTION: PMR 0x004B5000 // PSP: Gfx::GFX_Base::BeginScene()
void Gfx::GFX_Base::BeginScene() { Gfx::Gfx_Event::Callback_(EVENT_BEGINSCENE); }

// FUNCTION: PMR 0x004B5020 // PSP: Gfx::GFX_Base::DrawScene()
void Gfx::GFX_Base::DrawScene() { Gfx::Gfx_Event::Callback_(EVENT_DRAWSCENE); }

// FUNCTION: PMR 0x004B5040 // PSP: Gfx::GFX_Base::EndScene()
void Gfx::GFX_Base::EndScene()
{
    Gfx_Event::Callback_(EVENT_ENDSCENE);
    mTimeBar.Reset();
}

// FUNCTION: PMR 0x004B5070 // PSP: Gfx::GFX_Base::IsViewportEnabled(Gfx::ViewIndex)
bool Gfx::GFX_Base::IsViewportEnabled(ViewIndex view) { return (m_pDisplay->m_viewportStates.m_bits & (1 << view)) != 0; }

// FUNCTION: PMR 0x004B50A0 // PSP: Gfx::GFX_Base::GetViewportStates()
Set<Gfx::ViewIndex> Gfx::GFX_Base::GetViewportStates() { return m_pDisplay->m_viewportStates; }

// FUNCTION: PMR 0x004B50C0 // PSP: Gfx::GFX_Base::GetAllCameraPositions(Gfx::CameraPosition*)
int Gfx::GFX_Base::GetAllCameraPositions(CameraPosition* out)
{
    int n = 0;
    for (u32 i = 0; i < 5; i++) {
        if (m_pDisplay->m_viewportStates.m_bits & (1 << i)) {
            out->m_position = m_pDisplay->GetViewport((ViewIndex)i)->CameraRow(3);
            out->m_index = i;
            n++;
            out++;
        }
    }
    return n;
}

// FUNCTION: PMR 0x004B5120 sym=?GetCameraOrientation@GFX_Base@Gfx@@QAEXPAVVector@@00@Z // PSP: Gfx::GFX_Base::GetCameraOrientation(Vector*, Vector*, Vector*)
void Gfx::GFX_Base::GetCameraOrientation(Vector* at, Vector* up, Vector* right)
{
    Viewport* v = m_pView;
    *at = v->CameraRow(2);
    *up = v->CameraRow(1);
    *right = v->CameraRow(0);
}

// FUNCTION: PMR 0x004B5160 sym=?GetCameraOrientation@GFX_Base@Gfx@@QAEXW4ViewIndex@2@PAVVector@@11@Z // PSP: Gfx::GFX_Base::GetCameraOrientation(Gfx::ViewIndex, Vector*, Vector*, Vector*)
void Gfx::GFX_Base::GetCameraOrientation(ViewIndex view, Vector* at, Vector* up, Vector* right)
{
    Viewport* v = m_pDisplay->m_views[view];
    *at = v->CameraRow(2);
    *up = v->CameraRow(1);
    *right = v->CameraRow(0);
}

// FUNCTION: PMR 0x004B51B0 // PSP: Gfx::GFX_Base::FindMinCameraDistSquared(const Vector&)
float Gfx::GFX_Base::FindMinCameraDistSquared(const Vector& p)
{
    float best = 3.4028235e+38f;
    for (u32 i = 0; i < 5; i++) {
        if (m_pDisplay->m_viewportStates.m_bits & (1 << i)) {
            Viewport* v = m_pDisplay->GetViewport((ViewIndex)i);
            float d = v->CameraRow(3).DistanceSquared(p);
            if (best > d)
                best = d;
        }
    }
    return best;
}

// FUNCTION: PMR 0x004B5210 // PSP: Gfx::GFX_Base::SetUseScreenSpace(bool)
void Gfx::GFX_Base::SetUseScreenSpace(bool on)
{
    Viewport* v = m_pView;
    v->m_useScreenSpace = on;
    v->m_screenScale.x = 1.0f;
    v->m_screenScale.y = 1.0f;
    v->m_logicalScale.x = 1.0f;
    v->m_logicalScale.y = 1.0f;
}

// FUNCTION: PMR 0x004B5240 // PSP: Gfx::GFX_Base::FrustumSphereTestAny(const Vector&, float)
int Gfx::GFX_Base::FrustumSphereTestAny(const Vector& c, float r)
{
    for (u32 i = 0; i < 5; i++) {
        if (m_pDisplay->m_viewportStates.m_bits & (1 << i)) {
            int hit = m_pDisplay->GetViewport((ViewIndex)i)->FrustumSphereTest(c, r);
            if (hit != -1)
                return hit;
        }
    }
    return -1;
}

// FUNCTION: PMR 0x004B5290 // PSP: Gfx::GFX_Base::FrustumSphereTestAll(const Vector&, float)
Set<Gfx::ViewIndex> Gfx::GFX_Base::FrustumSphereTestAll(const Vector& c, float r)
{
    u32 mask = 0;
    for (u32 i = 0; i < 5; i++) {
        u32 bit = 1 << i;
        if (m_pDisplay->m_viewportStates.m_bits & bit) {
            switch (m_pDisplay->GetViewport((ViewIndex)i)->FrustumSphereTest(c, r)) {
            case 1:
                mask |= 1 << (i + 5);
            case 0:
                mask |= bit;
                break;
            }
        }
    }
    return Set<ViewIndex>(mask);
}

inline void SetShadowLightDir(Gfx::ShaderManager* s, const Vector3& dir)
{
#if defined(__LP64__) || defined(_WIN64)
    Vector t;
    __builtin_memcpy((void*)&t, (const void*)s->m_shadowLight, sizeof t);
    ((Vector_Base*)&t)->operator=(dir);
    __builtin_memcpy((void*)s->m_shadowLight, (const void*)&t, sizeof t);
#else
    ((Vector_Base*)s->m_shadowLight)->operator=(dir);
#endif
    s->m_shadowLightW = 1.0f;
}
inline void SetShadowStrength(Gfx::ShaderManager* s, float strength)
{
    s->m_shadowStrength = strength;
    s->_SetShadowProjectionDistance();
}
// FUNCTION: PMR 0x004B5300 // PSP: Gfx::GFX_Base::SetShadowLight(const Vector3&, float)
void Gfx::GFX_Base::SetShadowLight(const Vector3& dir, float strength)
{
    SetShadowLightDir(m_pShaderManager, dir);
    SetShadowStrength(m_pShaderManager, strength);
}

// FUNCTION: PMR 0x004B5340 sym=?Add3DLine@GFX_Base@Gfx@@QAEXABVVector@@0UColor@@U?$Set@W4ViewIndex@Gfx@@@@@Z // PSP: Gfx::GFX_Base::Add3DLine(const Vector&, const Vector&, Color, Set<Gfx::ViewIndex>)
void Gfx::GFX_Base::Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views) { m_pSceneManager->Add3DLine(a, b, c, views); }

// FUNCTION: PMR 0x004B5370 // PSP: Gfx::GFX_Base::DrawShape_MatrixNotCached(const sbi::Shape::Header&, const Matrix&, Set<Gfx::ViewIndex>, bool)
void Gfx::GFX_Base::DrawShape_MatrixNotCached(const sbi::Shape::Header& h, const Matrix& m, Set<ViewIndex> views, bool flag)
{
    m_pSceneManager->DrawShape(h, m, views, flag);
}

// FUNCTION: PMR 0x004B53A0 sym=?DrawShape@GFX_Base@Gfx@@QAEXABUHeader@Shape@sbi@@ABVMatrix@@U?$Set@W4ViewIndex@Gfx@@@@@Z // PSP: Gfx::GFX_Base::DrawShape(const sbi::Shape::Header&, const Matrix&, Set<Gfx::ViewIndex>)
void Gfx::GFX_Base::DrawShape(const sbi::Shape::Header& h, const Matrix& m, Set<ViewIndex> views) { m_pSceneManager->DrawShape(h, m, views); }

// FUNCTION: PMR 0x004B53D0 // PSP: Gfx::GFX_Base::SetTextColor(Color)
void Gfx::GFX_Base::SetTextColor(Color c) { static_cast<Display_GL*>(m_pDisplay)->m_textColor = c; }
#if !defined(_MSC_VER)
#include <stddef.h>
static_assert(sizeof(void*) != 8 || offsetof(Gfx::Display_GL, m_textColor) == 0x103D, "FontManager.cpp's Display view (m_color)");
#endif

// FUNCTION: PMR 0x004B53F0 // PSP: Gfx::GFX_Base::SetEnvironmentMaps(unsigned short, unsigned short, unsigned short, float, float, bool)
void Gfx::GFX_Base::SetEnvironmentMaps(u16 texture, u16 alpha, u16 alt, float scaleU, float scaleV, bool setDefault)
{
    SphereMapState s;
    s.m_texture = texture;
    s.m_textureAlpha = alpha;
    s.m_textureAlt = alt;
    Vector2 scale(scaleU, scaleV);
    s.m_flags = 1;
    s.m_scale = scale;
    if (setDefault)
        m_pDrawCmdManager->SetDefaultSphereMap(s);
    else
        m_pDrawCmdManager->SetSphereMap(s);
}

// FUNCTION: PMR 0x004B5470 // PSP: Gfx::GFX_Base::Add3DTriangle(const Gfx::AlphaTri&)
void Gfx::GFX_Base::Add3DTriangle(const AlphaTri& t) { *m_pSceneManager->Add3DTriangle() = t; }

// FUNCTION: PMR 0x004B54A0 // PSP: Gfx::Gfx_Event::Event_Initialize()
void Gfx::Gfx_Event::Event_Initialize() { Remove_(EVENT_INITIALIZE); }

// FUNCTION: PMR 0x004B54D0 // PSP: Gfx::Gfx_Event::Event_BeginScene()
void Gfx::Gfx_Event::Event_BeginScene() { Remove_(EVENT_BEGINSCENE); }

// FUNCTION: PMR 0x004B5500 // PSP: Gfx::Gfx_Event::Event_DrawScene()
void Gfx::Gfx_Event::Event_DrawScene() { Remove_(EVENT_DRAWSCENE); }

// FUNCTION: PMR 0x004B5530 // PSP: Gfx::Gfx_Event::Event_EndScene()
void Gfx::Gfx_Event::Event_EndScene() { Remove_(EVENT_ENDSCENE); }

// FUNCTION: PMR 0x004B5560 // STANDIN: __declspec(noinline) on TimeBar::TimeBar
Gfx::GFX_Base::TimeBars::HeartBeat::HeartBeat() {}

// FUNCTION: PMR 0x004B5590 // STANDIN: __declspec(noinline) on TimeBar::TimeBar
Gfx::GFX_Base::TimeBars::Begin::Begin() {}

// FUNCTION: PMR 0x004B55B0 // STANDIN: __declspec(noinline) on TimeBar::TimeBar
Gfx::GFX_Base::TimeBars::Draw::Draw() {}

// FUNCTION: PMR 0x004B55E0 sym=??4AlphaTri@Gfx@@QAEAAU01@ABU01@@Z

// FUNCTION: PMR 0x004B5670 sym=??_GGfx_Event@Gfx@@UAEPAXI@Z

// FUNCTION: PMR 0x004B5690 // STANDIN: __declspec(noinline) on TimeBar::TimeBar
Gfx::GFX_Base::TimeBars::TimeBars() {}

// FUNCTION: PMR 0x004B56A0 sym=??_GGFX_Base@Gfx@@UAEPAXI@Z
