#include "pmr/types.h"
#include "pmr/Color.h"
#include "pmr/Singleton.h"
class Vector;
#include "PMR/agents/d3v_gfx_pc.h"
#include "pmr/ViewSize.h"

typedef unsigned int GLenum;
extern "C" __declspec(dllimport) void __stdcall glBegin(GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glEnd();
extern "C" __declspec(dllimport) void __stdcall glColor4ubv(const u8* v);
extern "C" __declspec(dllimport) void __stdcall glTexCoord2fv(const float* v);
extern "C" __declspec(dllimport) void __stdcall glVertex2f(float x, float y);
extern "C" __declspec(dllimport) void __stdcall glVertex2fv(const float* v);

class RenderStateCache {
public:
    u8 pad0[0x10];
    int m_10;
    u8 m_14;
    u8 m_15;
    void SetB4(u8 v);
    void SetTexture(int tex);
    void SelectBucket(int i);
    void Set18(int v);
    void SetB14(u8 v);
    void Set10(int v);
    void SetB15(u8 v);
    void SetB16(u8 v);
    void SetBD(u8 v);
};
namespace Gfx { class Display; class DrawCmdManager; class LightStateManager; class RenderStateManager; class SceneManager; class TextureManager; class Viewport; class GFX_Base { public: static Display* m_pDisplay; static DrawCmdManager* m_pDrawCmdManager; static LightStateManager* m_pLightManager; static RenderStateManager* m_pRenderStateManager; static SceneManager* m_pSceneManager; static TextureManager* m_pTextureManager; static Viewport* m_pView; }; }

namespace Gfx { class Viewport {
public:
    u8 pad0[0x50];
    u8 m_camRot[0x40];
    u8 pad90[0x224 - 0x90];
    int m_224;
    int m_228;
    u8 pad22c[0x248 - 0x22C];
    float m_248;
    float m_24c;
    u8 pad250[0x270 - 0x250];
    Color m_fogColor;
    u8 pad274[0x280 - 0x274];
    int m_view;
    u8 pad284[0x2B8 - 0x284];
    int m_boundTex;
    void SetWorldMatrix(int tex);
    void SetWorldMatrix(const void* m);
}; }

class TexState81F164 {
public:
    void SetClamp(bool s, bool t);
    void GetSize(int tex, int* w, int* h);
};

namespace Gfx {
namespace Flat { struct Info; struct Line; struct BitBlt; struct QuadS; struct VertexF; }
#if !defined(_MSC_VER)
namespace Flat { struct SpriteA; struct SpriteR; struct QuadF; }
class Interface : public Gfx_Event
{
public:
    virtual void Event_Initialize();
    virtual void DrawLine(const Flat::Info& info, const Flat::Line* l) const = 0;
    virtual void DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* b) const;
    virtual void DrawSpriteA(const Flat::Info& info, const Flat::SpriteA* s) const;
    virtual void DrawSpriteR(const Flat::Info& info, const Flat::SpriteR* s) const;
    virtual void DrawQuadF(const Flat::Info& info, const Flat::QuadF* q) const;
    virtual void DrawQuadS(const Flat::Info& info, const Flat::QuadS* q) const = 0;
    virtual void DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const;
    virtual void Reset();
};
class Interface_PC : public Interface
#else
class Interface_PC
#endif
{
public:
    virtual void DrawLine(const Flat::Info& info, const Flat::Line* v) const;
    virtual void DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* r) const;
    virtual void DrawQuadS(const Flat::Info& info, const Flat::QuadS* q) const;
    virtual void DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const;
    void Unused_004C0020(u32 a);
};
}

namespace Gfx { namespace Flat {
struct Info {
    u32 m_count;
    int m_bucket;
    u8 m_color[4];
    int m_tex;
    u32 m_flags;
    bool IsSquare() const { return ((m_flags >> 1) & 1) != 0; }
};
} }
typedef Gfx::Flat::Info Poly2D;
struct Vec2f { float x, y; };
namespace Gfx { namespace Flat { struct VertexF { float x, y; float uv[2]; }; } }
typedef Gfx::Flat::VertexF Vert2D;

class Vector2 {
public:
    float x, y;
    Vector2() {}
    Vector2(float ax, float ay) : x(ax), y(ay) {}
    Vector2& operator=(const Vector2& o);
    void operator+=(const Vector2& o);
    void Mul(const Vector2& a, const Vector2& b);
};

namespace Gfx { namespace Flat { struct Line { Vector2 a; Vector2 b; u8 colorA[4]; u8 colorB[4]; }; } }
typedef Gfx::Flat::Line LineVert2D;

namespace Gfx { namespace Flat {
struct VertexS { float x, y; float uv[2]; u8 color[4]; u32 m_14; };
struct QuadS { VertexS v[4]; };
} }
typedef Gfx::Flat::QuadS Quad2D;

extern "C" __declspec(dllimport) void __stdcall glTexCoord2f(float s, float t);
extern "C" __declspec(dllimport) void __stdcall glVertex2i(int x, int y);
int FloatToInt(float v);

// Integer screen rectangle with its texture origin (glyphs, sprites).
namespace Gfx { namespace Flat { struct BitBlt { float x, y; int w, h; float u, v; }; } }
typedef Gfx::Flat::BitBlt Rect2D;

// FUNCTION: PMR 0x004BF8C0
void Gfx::Interface_PC::DrawLine(const Poly2D& info, const LineVert2D* v) const
{
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetB4(info.m_tex != 0);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetTexture(info.m_tex);
    Vector2 origin((float)Gfx::GFX_Base::m_pView->m_228, (float)Gfx::GFX_Base::m_pView->m_224);
    Vector2 scale;
    if (info.m_flags & 1) {
        scale.x = 1.0f;
        scale.y = 1.0f;
    } else {
        scale.x = Gfx::GFX_Base::m_pView->m_248;
        scale.y = Gfx::GFX_Base::m_pView->m_24c;
    }
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SelectBucket(0xFFFF);
    glBegin(1);
    Vector2 p;
    for (u32 n = info.m_count; n != 0; n--) {
        glColor4ubv(v->colorA);
        p.Mul(v->a, scale);
        p.operator+=(origin);
        glVertex2fv(&p.x);
        glColor4ubv(v->colorB);
        p.Mul(v->b, scale);
        p.operator+=(origin);
        glVertex2fv(&p.x);
        v++;
    }
    glEnd();
}

// FUNCTION: PMR 0x004BF9E0
void Gfx::Interface_PC::DrawBitBlt(const Poly2D& info, const Rect2D* r) const
{
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetB4(info.m_tex != 0);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetTexture(info.m_tex);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SelectBucket(info.m_bucket);
    Vec2f origin;
    origin.x = (float)Gfx::GFX_Base::m_pView->m_228;
    origin.y = (float)Gfx::GFX_Base::m_pView->m_224;
    Vec2f inv;
    {
        int tw, th;
        ((TexState81F164*&)Gfx::GFX_Base::m_pTextureManager)->GetSize(info.m_bucket, &tw, &th);
        inv.x = 1.0f / (float)tw;
        inv.y = 1.0f / (float)th;
    }
    Vec2f scale;
    if (info.m_flags & 1) {
        scale.x = 1.0f;
        scale.y = 1.0f;
    } else {
        scale.x = Gfx::GFX_Base::m_pView->m_248;
        scale.y = Gfx::GFX_Base::m_pView->m_24c;
    }
    glBegin(7);
    glColor4ubv(info.m_color);
    u32 n;
    if (info.m_bucket != 0xFFFF) {
        for (n = info.m_count; n != 0; n--) {
            int x = FloatToInt(scale.x * r->x + origin.x);
            int y = FloatToInt(scale.y * r->y + origin.y);
            int w = r->w;
            float u0 = r->u;
            int x1 = w + x;
            int h = r->h;
            int y1 = y + h;
            float v0 = r->v;
            float u1, v1;
            if (!info.IsSquare()) {
                u1 = (float)w * inv.x + u0;
                v1 = (float)h * inv.y + v0;
            } else if (w > h) {
                u1 = u0;
                v1 = (float)h * inv.y + v0;
            } else {
                u1 = (float)w * inv.x + u0;
                v1 = v0;
            }
            glTexCoord2f(u0, v0);
            glVertex2i(x, y);
            glTexCoord2f(u1, v0);
            glVertex2i(x1, y);
            glTexCoord2f(u1, v1);
            glVertex2i(x1, y1);
            glTexCoord2f(u0, v1);
            glVertex2i(x, y1);
            r++;
        }
    } else {
        for (n = info.m_count; n != 0; n--) {
            int x = FloatToInt(scale.x * r->x + origin.x);
            int y = FloatToInt(scale.y * r->y + origin.y);
            int x1 = r->w + x;
            int y1 = r->h + y;
            glVertex2i(x, y);
            glVertex2i(x1, y);
            glVertex2i(x1, y1);
            glVertex2i(x, y1);
            r++;
        }
    }
    glEnd();
}

// FUNCTION: PMR 0x004BFC90
void Gfx::Interface_PC::DrawQuadS(const Poly2D& info, const Quad2D* q) const
{
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetB4(info.m_tex != 0);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetTexture(info.m_tex);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SelectBucket(info.m_bucket);
    ((TexState81F164*&)Gfx::GFX_Base::m_pTextureManager)->SetClamp((info.m_flags >> 3) & 1, (info.m_flags >> 4) & 1);
    Vec2f scale;
    Vec2f origin;
    origin.x = (float)Gfx::GFX_Base::m_pView->m_228;
    origin.y = (float)Gfx::GFX_Base::m_pView->m_224;
    if (info.m_flags & 1) {
        scale.x = 1.0f;
        scale.y = 1.0f;
    } else {
        scale.x = Gfx::GFX_Base::m_pView->m_248;
        scale.y = Gfx::GFX_Base::m_pView->m_24c;
    }
    glBegin(7);
    u32 n, i;
    if (info.m_bucket != 0xFFFF) {
        for (n = info.m_count, i = 0; n != 0; n--, i++) {
            glColor4ubv(q[i].v[0].color);
            glTexCoord2fv(q[i].v[0].uv);
            glVertex2f(scale.x * q[i].v[0].x + origin.x, scale.y * q[i].v[0].y + origin.y);
            glColor4ubv(q[i].v[1].color);
            glTexCoord2fv(q[i].v[1].uv);
            glVertex2f(scale.x * q[i].v[1].x + origin.x, scale.y * q[i].v[1].y + origin.y);
            glColor4ubv(q[i].v[2].color);
            glTexCoord2fv(q[i].v[2].uv);
            glVertex2f(scale.x * q[i].v[2].x + origin.x, scale.y * q[i].v[2].y + origin.y);
            glColor4ubv(q[i].v[3].color);
            glTexCoord2fv(q[i].v[3].uv);
            glVertex2f(scale.x * q[i].v[3].x + origin.x, scale.y * q[i].v[3].y + origin.y);
        }
    } else {
        for (n = info.m_count, i = 0; n != 0; n--, i++) {
            glColor4ubv(q[i].v[0].color);
            glVertex2f(scale.x * q[i].v[0].x + origin.x, scale.y * q[i].v[0].y + origin.y);
            glColor4ubv(q[i].v[1].color);
            glVertex2f(scale.x * q[i].v[1].x + origin.x, scale.y * q[i].v[1].y + origin.y);
            glColor4ubv(q[i].v[2].color);
            glVertex2f(scale.x * q[i].v[2].x + origin.x, scale.y * q[i].v[2].y + origin.y);
            glColor4ubv(q[i].v[3].color);
            glVertex2f(scale.x * q[i].v[3].x + origin.x, scale.y * q[i].v[3].y + origin.y);
        }
    }
    glEnd();
    ((TexState81F164*&)Gfx::GFX_Base::m_pTextureManager)->SetClamp(false, false);
}

// FUNCTION: PMR 0x004BFF30
void Gfx::Interface_PC::DrawTriFan(const Poly2D& info, const Vert2D* v) const
{
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetTexture(info.m_tex);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SetB4(info.m_tex != 0);
    ((RenderStateCache*&)Gfx::GFX_Base::m_pRenderStateManager)->SelectBucket(info.m_bucket);
    Vec2f scale;
    Vec2f origin;
    origin.x = (float)Gfx::GFX_Base::m_pView->m_228;
    origin.y = (float)Gfx::GFX_Base::m_pView->m_224;
    if (info.m_flags & 1) {
        scale.x = 1.0f;
        scale.y = 1.0f;
    } else {
        scale.x = Gfx::GFX_Base::m_pView->m_248;
        scale.y = Gfx::GFX_Base::m_pView->m_24c;
    }
    glBegin(6);
    glColor4ubv(info.m_color);
    for (u32 n = info.m_count; n != 0; n--) {
        glTexCoord2fv(v->uv);
        glVertex2f(scale.x * v->x + origin.x, scale.y * v->y + origin.y);
        v++;
    }
    glEnd();
}

// FUNCTION: PMR 0x004C0020
void Gfx::Interface_PC::Unused_004C0020(u32 a)
{
}

class __declspec(align(16)) Vector_Base { public: float x, y, z, w; Vector& Zero(); };
class __declspec(align(16)) Vector : public Vector_Base { public: Vector() {} };
namespace Gfx {
class ColorPicker : public Gfx_Event
{
public:
    ColorPicker();
    u8 pad4[0xC];
    Vector m_10;
    int m_20;
    u8 m_24;
};
}
PMR_VIEW_SIZE_CHECK(Gfx::ColorPicker, PMR_SIZEOF_ColorPicker)

// FUNCTION: PMR 0x004C0030
Gfx::ColorPicker::ColorPicker() : Gfx_Event(0)
{
    m_10.Zero();
    m_20 = 0;
    m_24 = 1;
}
