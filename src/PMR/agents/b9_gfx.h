#ifndef B9_GFX_H
#define B9_GFX_H

#include "pmr/types.h"
#include "pmr/GFX_Base.h"
#include "pmr/Set.h"
#include "pmr/Color.h"
#include "pmr/Singleton.h"

class Vector
{
public:
    float x, y, z;
    Vector& operator=(const Vector& o) { x = o.x; y = o.y; z = o.z; return *this; }
};
class Vector2 { public: float x, y; Vector2() {} Vector2(float x_, float y_) : x(x_), y(y_) {} };
struct Vector2i
{
    union {
        struct { int x, y; };
        __int64 xy;
    };
    Vector2i() { xy = 0; }
    Vector2i(int x_, int y_) : x(x_), y(y_) {}
    Vector2i(const Vector2i& o) { xy = o.xy; }
    void Set(int x_, int y_) { x = x_; y = y_; }
};
class Plane { public: float a, b, c, d; };

#include "w8_gfx_display.h"

bool Init_Display();
int ftol(float v);
extern "C" void sbi_DebugPrint(const char* fmt, ...);

namespace Gfx {

struct AnimFrame { Matrix* m_matrices; };
void AnimTraverseHeirarchyToMatrices(const AnimNode* node, u32 count, Matrix* out);

namespace Flat {
struct Line { Vector2 a; Vector2 b; Color ca; Color cb; };
struct Vertex { float x, y, z; u32 m_c; Color color; u32 m_14; };
struct QuadS { Vertex v[4]; };
struct BitBlt; struct SpriteA; struct SpriteR; struct QuadF; struct VertexF;
}

class Viewport
{
public:
    virtual void Activate();
    virtual void _SetSize();
    virtual void _SetFogMode();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual void _SetClipDistances(float n, float f);
    virtual void _EnableOrthoMode(bool on);
    virtual void _BuildViewFrustum();
    virtual ~Viewport();
    virtual void DrawOverlay(bool front);
    virtual void DrawEdgeBlur();
    virtual bool FrustumSphereTest(const Vector& c, float r);

    struct Overlay { Color color; u32 mode; };

    u8 pad004[0x120 - sizeof(void*)];
    Vector m_cameraPosition;
    u8 pad12c[0x84];
    Plane m_frustum[6];
    float m_projectionAngle;
    u8 pad214[0xC];
    bool m_orthoMode;
    u8 m_useScreenSpace;
    u8 m_lod;
    u8 m_ortho;
    int m_y0, m_x0, m_y1, m_x1;
    u32 m_width;
    u32 m_height;
    u8 pad23c[0xC];
    Vector2 m_screenScale;
    Vector2 m_logicalScale;
    float m_near;
    float m_far;
    u8 m_fogEnabled;
    u8 pad261[0x13];
    float m_zoom;
    ViewScale m_zoomMode;
    u8 pad27c[0x14];
    Overlay m_overlay[2];
    Vector2 m_edgeBlurCenter;
    u16 m_edgeBlurTexture;
    float m_edgeBlurA;
    float m_edgeBlurB;
    u8 pad2b4[4];
    const void* m_worldMatrix;

    void EnableFog(bool on);
    void EnableOrthoMode(bool on);
    void SetSize(u32 x0, u32 y0, u32 x1, u32 y1, float zoom, ViewScale mode);
    void SetEdgeBlur(const Vector2& center, u16 texture, float a, float b);
    void SetViewScale(const Vector& scale);
    void SetClipDistances(float n, float f);
    void GetInterfaceRect(Vector* rect);
    float GetRelativeAspectRatio();
    void SetOverlay(Color c, BlendMode mode, bool front);
    void SetWorldMatrix(const Matrix& m);
    void SetCameraMatrix(const Matrix& m);
    void SetCameraMatrix(const Vector& pos, const Vector& at, const Vector& up, const Vector& right);
    void SetProjectionAngle(float angle);
    void WorldTo2DSpace(const Vector& p, Vector* out);
    void Convert2DSpaceToWorldSpace(const Vector2i& p, Vector* a, Vector* b);
    void WorldToProjectedSpace(const Vector& p, Vector* out);
    void ProjectedTo2DSpace(const Vector& p, Vector2* out);
};

struct DrawCmd { u8 data[0x20]; };
class LightStateManager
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

    u8 pad004[4];
    DrawCmd m_cmds[0x200];
    u32 m_current;
    u32 m_count;
    u8 pad4010[0x44];
    const DrawCmd* m_currentCmd;
    u8 pad4058[0xC00];
    u32 m_sphereMapCount;
    u32 m_sphereMapIndex;
};

class Interface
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
    void DrawOverlay(Color c, void* tex);
};

struct Line3D { Vector a; Color ca; Vector b; Color cb; BlendMode mode; };
struct Sprite
{
    Vector pos;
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
    Vector pos;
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
    struct Vertex { Vector pos; float u, v; Color color; };
    Vertex v[3];
    u16 texture;
    u32 flags;
};

class SceneManager
{
public:
    Line3D* Add3DLine();
    void Add3DLine(const Vector& a, const Vector& b, Color c);
    void BeginGroup_TriShaded(u32 texture, BlendMode mode);
    void BeginGroup_QuadFlat(u32 texture, BlendMode mode);
    void EndGroup(u32 count);
    void DrawShape(const sbi::Shape::Header& h, const Quaternion& q, const Vector& pos, const Vector& scale);
    void DrawSphere(const Vector& c, float r, const Color col, char wire);
    Sprite* Add3DSprite(u32 texture);
    HeatSprite* AddHeatSprite(u32 texture);
    AlphaTri* Add3DTriangle();
    void BeginGroup_TriFlat(u32 texture, BlendMode mode);
    void DrawBoundingBox(const Matrix& m, const BoundingBox& box, const Color c);
    void Add3DLine(const Vector& a, const Vector& b, Color c, Set<ViewIndex> views);
};
class FontManager
{
public:
    enum Style { STYLE_0 };
    u32 AddFont(const FontHeader& h, u16 texture);
    u32 Add(u16 texture, float w, float h, Style style, float spacing, int first);
    bool Remove(u32 font);
    void SetCharacterSpacing(u32 font, u8 c, float before, float after);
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

    void CreateGUI(const char* name);
    void Peak();
    bool Render();

    static int mVertical;
    static Flat::Line mLine;
    static Flat::QuadS mQuad;
};

class GFX_Base::TimeBars
{
public:
    struct Bar { float time; u8 pad[0x14]; float Reset() { time = 0; return time; } };
    class HeartBeat { public: u32 m_0; float m_total; u8 pad[0x14]; Bar m_bars[3]; float Reset(); };
    class Begin { public: u32 m_0; float m_total; u8 pad[0x14]; Bar m_bars[1]; float Reset(); };
    class Draw { public: u32 m_0; float m_total; u8 pad[0x14]; Bar m_bars[4]; float Reset(); };
    u32 m_0;
    float m_total;
    void Reset();
    static HeartBeat heartBeat;
    static Begin begin;
    static Draw draw;
};

inline u32 GFX_Base::GetTargetFrameRate() { return m_pDisplay->GetTargetFrameRate(); }

class GFX_PSP : public GFX_Base
{
public:
    virtual bool CanCreateNewDisplay() const;
    virtual bool SetCurrentDisplay(u32 index);
    virtual u32 GetCurrentDisplay();
    virtual void DestroyDisplay(u32 index);

    Display* m_displays[0x40];
    u32 m_current;
};

} // namespace Gfx

#endif
