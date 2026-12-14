#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include "pmr/Matrix.h"     // Vector2, Matrix_Base::m_identity
#include "pmr/ViewSize.h"
#include <string.h>

void SinCos(float degrees, float* s, float* c);
int ftol(float v);

namespace Gfx {

enum ViewIndex { VIEW_0 };
enum BlendMode { BLEND_NONE };
enum CullOrder { CULL_NONE, CULL_CW };

namespace Flat {
// The 2-D point of the queued primitives: a member-wise assignment (the primitives' copies are made of these).
struct Vector2f { float x, y; Vector2f& operator=(const Vector2f& o) { x = o.x; y = o.y; return *this; } };

// The header in front of each primitive's data (as the Draw methods get it; Create_ writes it as Header below).
struct Info {
    u32 m_count;
    u32 m_texture;
    Color m_color;
    u32 m_blend;
    u32 m_flags;
    bool IsScreen() const { return m_flags & 1; }
    bool IsStretch() const { return (m_flags >> 1) & 1; }
    Info(const Info& o) : m_count(o.m_count), m_texture(o.m_texture), m_color(o.m_color), m_blend(o.m_blend), m_flags(o.m_flags) {}
};
struct Line
{
    Vector2f p0; Vector2f p1; u32 c0; u32 c1;
    Line& operator=(const Line& o)
    {
        p0.x = o.p0.x; p0.y = o.p0.y; p1.x = o.p1.x; p1.y = o.p1.y; c0 = o.c0; c1 = o.c1;
        return *this;
    }
};
struct BitBlt {
    Vector2 pos;
    int w, h;
    Vector2 uv;
};
struct SpriteA4 { float x, y, z, w; SpriteA4& operator=(const SpriteA4& o) { x = o.x; y = o.y; z = o.z; w = o.w; return *this; } };
struct SpriteA3 { float x, y, z; SpriteA3& operator=(const SpriteA3& o) { x = o.x; y = o.y; z = o.z; return *this; } };
struct SpriteATail { float x1; SpriteA3 rest; };
struct SpriteA { SpriteA4 c0; SpriteATail c1; };
struct SpriteR { Vector2f pos; float size; float angle; };
struct VertexF { Vector2 pos; Vector2 uv; };
struct VertexF2 { Vector2f pos; Vector2f uv; };                  // VertexF as operator<< copies it
struct QuadF { VertexF v[4]; QuadF& operator=(const QuadF& o); };
struct VertexS {
    Vector2 pos;
    Vector2 uv;
    Color c;
    u32 m_14;
    VertexS& operator=(const VertexF& v) { pos = v.pos; uv = v.uv; return *this; }
    void SetPos(const Vector2& p) { pos.x = p.x; pos.y = p.y; }
    void SetUV(const Vector2& p) { uv.x = p.x; uv.y = p.y; }
};
struct QuadS { VertexS v[4]; QuadS& operator=(const QuadS& o); };
}

class RenderStateManager
{
public:
    void EnableAlphaBlend(bool on);
    void SetBlendMode(BlendMode mode);
    void EnableZBufferWrite(bool on);
    void EnableZBuffer(bool on);
    void SetCullMode(CullOrder mode);
};
class Viewport
{
public:
    void EnableOrthoMode(bool on);
    void SetWorldMatrix(const Matrix& m);
    u8 pad[0x248];
    Vector2 m_screenScale;
};
class Display
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05();
    virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17();
    virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void SetCurrentViewport(ViewIndex view);
    ViewIndex m_currentView;
    u8 pad8[0x44];
    void* m_views[5];
    u8 pad60[0xC];
    u32 m_viewportStates;
};
class TextureManager { public: void GetSize(u32 id, int* w, int* h); };
class GFX_Base
{
public:
    static TextureManager* m_pTextureManager;
    static RenderStateManager* m_pRenderStateManager;
    static Viewport* m_pView;
    static Display* m_pDisplay;
};

struct HeaderFlags { u32 bits; void Set(u32 f) { bits |= f; } void Clear(u32 f) { bits &= ~f; } };
struct HeaderVal {
    int v;
    HeaderVal() {}
    HeaderVal(int x) : v(x) {}
    HeaderVal& operator=(HeaderVal o) { v = o.v; return *this; }
};
struct Header {
    int m_count;
    int m_texture;
    HeaderVal m_color;
    HeaderVal m_blend;
    HeaderFlags m_flags;
    int m_type;
    Header* m_next;
#if defined(_MSC_VER)
    u8 pad1c[4];
#endif
};
// CreateLine / CreateSpriteAligned / CreateSpriteRotated / CreateQuadShaded / CreateTriFan write it with plain words.
struct PlainHeader { int m_count; int m_texture; int m_color; int m_blend; HeaderFlags m_flags; int m_type; u8 pad[8]; };

class Interface
{
public:
    virtual ~Interface();
    virtual void Event_Initialize();
    virtual void Event_BeginScene();
    virtual void Event_DrawScene();
    virtual void Event_EndScene();
    virtual void DrawLine(const Flat::Info& info, const Flat::Line* l) const = 0;
    virtual void DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* b) const;
    virtual void DrawSpriteA(const Flat::Info& info, const Flat::SpriteA* s) const;
    virtual void DrawSpriteR(const Flat::Info& info, const Flat::SpriteR* s) const;
    virtual void DrawQuadF(const Flat::Info& info, const Flat::QuadF* q) const;
    virtual void DrawQuadS(const Flat::Info& info, const Flat::QuadS* q) const = 0;
    virtual void DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const;
    virtual void Reset();

    Header* Create_(int layer, u32 size);
    void Draw(int first, int last) const;
    void* CreateLine(int count, int blend, int layer, bool dynamic);
    void* CreateBitBlt(int count, int texture, int color, int blend, int layer, bool dynamic, bool b);
    void* CreateSpriteAligned(int count, int texture, int color, int blend, int layer, bool dynamic);
    void* CreateSpriteRotated(int count, int texture, int color, int blend, int layer, bool dynamic);
    void* CreateQuadFlat(int count, int texture, int color, int blend, int layer, bool dynamic);
    void* CreateQuadShaded(int count, int texture, int blend, int layer, bool dynamic);
    void* CreateTriFan(int count, int texture, int color, int blend, int layer, bool dynamic);
    void SetQuadRepeat(bool u, bool v);
    void Fill(Color c, BlendMode mode) const;
    bool operator<<(const Flat::Line& p);
    bool operator<<(const Flat::BitBlt& p);
    bool operator<<(const Flat::SpriteA& p);
    bool operator<<(const Flat::SpriteR& p);
    bool operator<<(const Flat::QuadF& p);
    bool operator<<(const Flat::QuadS& p);
    bool operator<<(const Flat::VertexF2& p);
    template <class T> bool Add_(const T& p)
    {
        if (m_used + sizeof(T) < 0x10000) {
            *(T*)(m_buf + m_used) = p;
            m_used += sizeof(T);
            m_cur->m_count++;
            return true;
        }
        return false;
    }

    Header* m_cur;
    Header* m_heads[5][13];
    Header* m_tails[5][13];
    u32 m_used;
    u8 pad214[0xC];
    u8 m_buf[0x10000];
};

} // namespace Gfx

using namespace Gfx;

inline void Set(Vector2& v, float x, float y) { v.x = x; v.y = y; }

// FUNCTION: PMR 0x004BA890 // PSP: Gfx::Interface::Event_Initialize()
void Gfx::Interface::Event_Initialize() {}

// FUNCTION: PMR 0x004BA8A0 // PSP: Gfx::Interface::Reset()
void Gfx::Interface::Reset()
{
    memset(m_heads, 0, sizeof(m_heads));
    memset(m_tails, 0, sizeof(m_tails));
    m_used = 0;
}

// FUNCTION: PMR 0x004BA8D0 // PSP: Gfx::Interface::Create_(unsigned int, unsigned int)
Header* Gfx::Interface::Create_(int layer, u32 size)
{
    u32 aligned = (size + 0x3f) & ~0x1f;
    if (m_used + aligned > 0x10000)
        return 0;
    m_cur = (Header*)&m_buf[m_used];
    int v = GFX_Base::m_pDisplay->m_currentView;
    m_used += aligned;
    Header* t = m_tails[v][layer];
    if (t)
        t->m_next = m_cur;
    else
        m_heads[v][layer] = m_cur;
    m_tails[v][layer] = m_cur;
    m_cur->m_next = 0;
    return m_cur;
}

// FUNCTION: PMR 0x004BA960
static u32 Min(u32 a, u32 b)
{
    return a < b ? a : b;
}

// FUNCTION: PMR 0x004BA970 // PSP: Gfx::Interface::Draw(int, int) const
void Gfx::Interface::Draw(int first, int last) const
{
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(false);
    for (int view = 4; view >= 0; view--) {
        if (view == 0 || (GFX_Base::m_pDisplay->m_viewportStates & (1 << view))) {
            GFX_Base::m_pDisplay->SetCurrentViewport((ViewIndex)view);
            GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
            GFX_Base::m_pView->EnableOrthoMode(true);
            for (int i = first; i < last; i++) {
                for (Header* p = m_heads[view][i]; p; p = p->m_next) {
                    if (p->m_count) {
                        const Flat::Info& info = *(const Flat::Info*)p;
                        switch (p->m_type) {
                        case 0: DrawLine(info, (const Flat::Line*)(p + 1)); break;
                        case 1: DrawBitBlt(info, (const Flat::BitBlt*)(p + 1)); break;
                        case 2: DrawSpriteA(info, (const Flat::SpriteA*)(p + 1)); break;
                        case 3: DrawSpriteR(info, (const Flat::SpriteR*)(p + 1)); break;
                        case 4: DrawQuadF(info, (const Flat::QuadF*)(p + 1)); break;
                        case 5: DrawQuadS(info, (const Flat::QuadS*)(p + 1)); break;
                        case 6: DrawTriFan(info, (const Flat::VertexF*)(p + 1)); break;
                        }
                    }
                }
            }
            GFX_Base::m_pView->EnableOrthoMode(false);
        }
    }
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_NONE);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(true);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
}

// FUNCTION: PMR 0x004BAB30 // PSP: Gfx::Interface::CreateLine(unsigned int, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateLine(int count, int blend, int layer, bool dynamic)
{
    PlainHeader* h = (PlainHeader*)Create_(layer, count * 24);
    if (!h)
        return 0;
    h->m_type = 0;
    h->m_count = count;
    h->m_texture = 0xFFFF;
    h->m_color = (int&)Color::white;
    h->m_blend = blend;
    h->m_flags.bits = 0;
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BAB90 // PSP: Gfx::Interface::CreateBitBlt(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool, bool)
void* Gfx::Interface::CreateBitBlt(int count, int texture, int color, int blend, int layer, bool dynamic, bool b)
{
    Header* h = Create_(layer, count * 24);
    if (!h)
        return 0;
    h->m_type = 1;
    h->m_texture = texture;
    h->m_count = count;
    h->m_color = color;
    h->m_blend = blend;
    h->m_flags.bits = 4;
    if (dynamic)
        h->m_flags.Set(1);
    if (b)
        h->m_flags.Set(2);
    return h + 1;
}

// FUNCTION: PMR 0x004BAC00 // PSP: Gfx::Interface::CreateSpriteAligned(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateSpriteAligned(int count, int texture, int color, int blend, int layer, bool dynamic)
{
    PlainHeader* h = (PlainHeader*)Create_(layer, count * 32);
    if (!h)
        return 0;
    h->m_texture = texture;
    h->m_type = 2;
    h->m_count = count;
    h->m_color = color;
    h->m_blend = blend;
    h->m_flags.bits = 4;
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BAC60 // PSP: Gfx::Interface::CreateSpriteRotated(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateSpriteRotated(int count, int texture, int color, int blend, int layer, bool dynamic)
{
    PlainHeader* h = (PlainHeader*)Create_(layer, count * 16);
    if (!h)
        return 0;
    h->m_texture = texture;
    h->m_type = 3;
    h->m_count = count;
    h->m_color = color;
    h->m_blend = blend;
    h->m_flags.bits = 4;
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BACC0 // PSP: Gfx::Interface::CreateQuadFlat(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateQuadFlat(int count, int texture, int color, int blend, int layer, bool dynamic)
{
    Header* h = Create_(layer, count * 64);
    if (!h)
        return 0;
    h->m_type = 4;
    h->m_texture = texture;
    h->m_count = count;
    h->m_color = color;
    h->m_blend = blend;
    h->m_flags.bits = 4;
    h->m_flags.Set(0x18);
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BAD20 // PSP: Gfx::Interface::CreateQuadShaded(unsigned int, unsigned int, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateQuadShaded(int count, int texture, int blend, int layer, bool dynamic)
{
    PlainHeader* h = (PlainHeader*)Create_(layer, count * 96);
    if (!h)
        return 0;
    h->m_texture = texture;
    h->m_type = 5;
    h->m_count = count;
    h->m_color = (int&)Color::white;
    h->m_blend = blend;
    h->m_flags.bits = 8;
    h->m_flags.Set(0x10);
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BAD80 // PSP: Gfx::Interface::CreateTriFan(unsigned int, unsigned int, Color, Gfx::BlendMode, unsigned int, bool)
void* Gfx::Interface::CreateTriFan(int count, int texture, int color, int blend, int layer, bool dynamic)
{
    PlainHeader* h = (PlainHeader*)Create_(layer, count * 16);
    if (!h)
        return 0;
    h->m_texture = texture;
    h->m_type = 6;
    h->m_count = count;
    h->m_color = color;
    h->m_blend = blend;
    h->m_flags.bits = 4;
    if (dynamic)
        h->m_flags.Set(1);
    return h + 1;
}

// FUNCTION: PMR 0x004BADE0 // PSP: Gfx::Interface::SetQuadRepeat(bool, bool)
void Gfx::Interface::SetQuadRepeat(bool u, bool v)
{
    if (u)
        m_cur->m_flags.Clear(8);
    if (v)
        m_cur->m_flags.Clear(0x10);
}

// FUNCTION: PMR 0x004BAE10 sym=??6Interface@Gfx@@QAE_NABUBitBlt@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::BitBlt&)
bool Gfx::Interface::operator<<(const Flat::BitBlt& b)
{
    return Add_(b);
}

// FUNCTION: PMR 0x004BAE20 sym=??6Interface@Gfx@@QAE_NABUSpriteR@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::SpriteR&)
bool Gfx::Interface::operator<<(const Flat::SpriteR& s)
{
    return Add_(s);
}

// FUNCTION: PMR 0x004BAE30 // PSP: Gfx::Interface::DrawSpriteA(const Gfx::Flat::Info&, const Gfx::Flat::SpriteA*) const
void Gfx::Interface::DrawSpriteA(const Flat::Info& info, const Flat::SpriteA* s) const
{
    u32 left;
    Flat::Info batch = info;
    left = info.m_count;
    while (left) {
        batch.m_count = Min(left, 32);
        Flat::QuadS quads[32];
        Flat::QuadS* q = quads;
        for (u32 i = 0; i != batch.m_count; i++, q++, s++) {
            q->v[0].pos.x = s->c0.x;
            q->v[0].pos.y = s->c0.y;
            q->v[0].uv.x = s->c0.z;
            q->v[0].uv.y = s->c0.w;
            Set(q->v[1].pos, s->c1.x1, s->c0.y);
            Set(q->v[1].uv, s->c1.rest.y, s->c0.w);
            q->v[2].pos.x = s->c1.x1;
            q->v[2].pos.y = s->c1.rest.x;
            q->v[2].uv.x = s->c1.rest.y;
            q->v[2].uv.y = s->c1.rest.z;
            Set(q->v[3].pos, s->c0.x, s->c1.rest.x);
            Set(q->v[3].uv, s->c0.z, s->c1.rest.z);
            q->v[0].c = q->v[1].c = q->v[2].c = q->v[3].c = batch.m_color;
        }
        DrawQuadS(batch, quads);
        left -= batch.m_count;
    }
}

// FUNCTION: PMR 0x004BAF50 // PSP: Gfx::Interface::DrawSpriteR(const Gfx::Flat::Info&, const Gfx::Flat::SpriteR*) const
void Gfx::Interface::DrawSpriteR(const Flat::Info& info, const Flat::SpriteR* s) const
{
    u32 left;
    Flat::Info batch = info;
    left = info.m_count;
    while (left) {
        batch.m_count = Min(left, 32);
        Flat::QuadS quads[32];
        Vector2 d;
        SinCos(s->angle + 45.0f, &d.y, &d.x);
        d *= s->size * 0.5f;
        Flat::QuadS* q = quads;
        for (u32 i = 0; i != batch.m_count; i++, q++, s++) {
            q->v[0].uv.x = 0.0f;
            q->v[0].uv.y = 0.0f;
            Set(q->v[1].uv, 1.0f, 0.0f);
            Set(q->v[2].uv, 1.0f, 1.0f);
            Set(q->v[3].uv, 0.0f, 1.0f);
            Set(q->v[0].pos, s->pos.x - d.y, s->pos.y - d.x);
            Set(q->v[1].pos, s->pos.x + d.x, s->pos.y - d.y);
            Set(q->v[2].pos, s->pos.x + d.y, s->pos.y + d.x);
            Set(q->v[3].pos, s->pos.x - d.x, s->pos.y + d.y);
            q->v[0].c = q->v[1].c = q->v[2].c = q->v[3].c = batch.m_color;
        }
        DrawQuadS(batch, quads);
        left -= batch.m_count;
    }
}

// FUNCTION: PMR 0x004BB0C0 // PSP: Gfx::Interface::DrawQuadF(const Gfx::Flat::Info&, const Gfx::Flat::QuadF*) const
void Gfx::Interface::DrawQuadF(const Flat::Info& info, const Flat::QuadF* f) const
{
    u32 left;
    Flat::Info batch = info;
    left = info.m_count;
    while (left) {
        batch.m_count = Min(left, 32);
        Flat::QuadS quads[32];
        Flat::QuadS* q = quads;
        for (u32 i = 0; i != batch.m_count; i++, q++, f++) {
            q->v[0] = f->v[0];
            q->v[1] = f->v[1];
            q->v[2] = f->v[2];
            q->v[3] = f->v[3];
            q->v[0].c = q->v[1].c = q->v[2].c = q->v[3].c = batch.m_color;
        }
        DrawQuadS(batch, quads);
        left -= batch.m_count;
    }
}

// FUNCTION: PMR 0x004BB1F0 // PSP: Gfx::Interface::DrawTriFan(const Gfx::Flat::Info&, const Gfx::Flat::VertexF*) const // STANDIN: mixed vertex copy spellings (field-wise v[1], inline setters v[0] / v[2])
void Gfx::Interface::DrawTriFan(const Flat::Info& info, const Flat::VertexF* v) const
{
    Flat::QuadS quads[32];
    Flat::Info batch = info;
    u32 last = info.m_count - 1;
    u32 i = 1;
    batch.m_count = 0;
    Flat::QuadS* q = quads;
    while (i < last) {
        Vector2 pos = v[0].pos;
        Vector2 uv = v[0].uv;
        q->v[0].SetPos(pos);
        q->v[0].SetUV(uv);
        q->v[0].c = batch.m_color;
        q->v[1].pos.x = v[i].pos.x;
        q->v[1].pos.y = v[i].pos.y;
        q->v[1].uv.x = v[i].uv.x;
        q->v[1].uv.y = v[i].uv.y;
        q->v[1].c = batch.m_color;
        i++;
        q->v[2].SetPos(v[i].pos);
        q->v[2].SetUV(v[i].uv);
        q->v[2].c = batch.m_color;
        i++;
        q->v[3] = v[i < last ? i : last];
        q->v[3].c = batch.m_color;
        batch.m_count++;
        q++;
    }
    DrawQuadS(batch, quads);
}

// Fill's header and sprite as it builds them (the header's constructor clears the flags first).
struct FillInfo { int m_count; u32 m_texture; int m_color; int m_blend; u32 m_flags; FillInfo() { m_flags = 0; } };
struct FillRect { int x0, y0, u0, v0; float x1, y1; int u1, v1; };

// FUNCTION: PMR 0x004BB330 // PSP: Gfx::Interface::Fill(Color, Gfx::BlendMode) const
void Gfx::Interface::Fill(Color c, BlendMode mode) const
{
    FillInfo q;
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(false);
    GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
    GFX_Base::m_pView->EnableOrthoMode(true);
    q.m_color = (int&)c;
    q.m_blend = mode;
    q.m_count = 1;
    q.m_texture = 0xFFFF;
    q.m_flags = 0;
    FillRect r = { 0, 0, 0, 0, 640.0f, 480.0f, 0, 0 };
    DrawSpriteA(*(const Flat::Info*)&q, (const Flat::SpriteA*)&r);
    GFX_Base::m_pView->EnableOrthoMode(false);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(true);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
}

// FUNCTION: PMR 0x004BB410 sym=??6Interface@Gfx@@QAE_NABULine@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::Line&)
bool Gfx::Interface::operator<<(const Flat::Line& p)
{
    return Add_(p);
}

// FUNCTION: PMR 0x004BB420 sym=??6Interface@Gfx@@QAE_NABUSpriteA@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::SpriteA&)
bool Gfx::Interface::operator<<(const Flat::SpriteA& p)
{
    return Add_(p);
}

// FUNCTION: PMR 0x004BB430 sym=??6Interface@Gfx@@QAE_NABUQuadF@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::QuadF&)
bool Gfx::Interface::operator<<(const Flat::QuadF& p)
{
    return Add_(p);
}

// FUNCTION: PMR 0x004BB470 sym=??6Interface@Gfx@@QAE_NABUVertexF2@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::VertexF&)
bool Gfx::Interface::operator<<(const Flat::VertexF2& p)
{
    return Add_(p);
}

// FUNCTION: PMR 0x004BB480 // PSP: Gfx::Interface::DrawBitBlt(const Gfx::Flat::Info&, const Gfx::Flat::BitBlt*) const // STANDIN: dead initialiser of the float width in front of texel (x87 operand order)
void Gfx::Interface::DrawBitBlt(const Flat::Info& info, const Flat::BitBlt* b) const
{
    Flat::Info batch = info;
    Vector2 scale;
    if (batch.IsScreen()) {
        scale.x = 1.0f;
        scale.y = 1.0f;
    } else {
        scale = GFX_Base::m_pView->m_screenScale;
        batch.m_flags |= 1;
    }
    float width = 0.0f;
    Vector2 texel;
    {
        int w, h;
        GFX_Base::m_pTextureManager->GetSize(batch.m_texture, &w, &h);
        texel.x = 1.0f / w;
        texel.y = 1.0f / h;
    }
    u32 left = info.m_count;
    while (left) {
        batch.m_count = Min(left, 32);
        Flat::QuadS quads[32];
        Flat::QuadS* q = quads;
        for (u32 n = batch.m_count; n; n--, q++, b++) {
            float x0 = (float)ftol(b->pos.x * scale.x);
            float y0 = (float)ftol(b->pos.y * scale.y);
            width = (float)b->w;
            float x1 = x0 + width;
            float y1 = y0 + b->h;
            q->v[0].pos.x = x0;
            q->v[0].pos.y = y0;
            Set(q->v[1].pos, x1, y0);
            Set(q->v[2].pos, x1, y1);
            Set(q->v[3].pos, x0, y1);
            float u0 = b->uv.x;
            float v0 = b->uv.y;
            float u1, v1;
            if (!batch.IsStretch()) {
                u1 = u0 + width * texel.x;
                v1 = v0 + b->h * texel.y;
            } else if (b->w > b->h) {
                u1 = u0;
                v1 = v0 + b->h * texel.y;
            } else {
                u1 = u0 + width * texel.x;
                v1 = v0;
            }
            Set(q->v[0].uv, u0, v0);
            Set(q->v[1].uv, u1, v0);
            Set(q->v[2].uv, u1, v1);
            Set(q->v[3].uv, u0, v1);
            q->v[0].c = q->v[1].c = q->v[2].c = q->v[3].c = batch.m_color;
        }
        DrawQuadS(batch, quads);
        left -= batch.m_count;
    }
}

// FUNCTION: PMR 0x004BB6B0 sym=??6Interface@Gfx@@QAE_NABUQuadS@Flat@1@@Z // PSP: Gfx::Interface::operator<<(const Gfx::Flat::QuadS&)
bool Gfx::Interface::operator<<(const Flat::QuadS& p)
{
    return Add_(p);
}

// FUNCTION: PMR 0x004BB6F0 sym=??$Add_@ULine@Flat@Gfx@@@Interface@Gfx@@QAE_NABULine@Flat@1@@Z // PSP: bool Gfx::Interface::Add_<Gfx::Flat::Line>(const Gfx::Flat::Line&)
// FUNCTION: PMR 0x004BB760 sym=??$Add_@USpriteR@Flat@Gfx@@@Interface@Gfx@@QAE_NABUSpriteR@Flat@1@@Z // PSP: bool Gfx::Interface::Add_<Gfx::Flat::SpriteR>(const Gfx::Flat::SpriteR&)

// FUNCTION: PMR 0x004BB7C0 // PSP: Gfx::Flat::QuadF::operator=(const Gfx::Flat::QuadF&) (implicit there)
Gfx::Flat::QuadF& Gfx::Flat::QuadF::operator=(const QuadF& o)
{
    float* d = &v[0].pos.x;
    const float* s = &o.v[0].pos.x;
    d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
    d[4] = s[4]; d[5] = s[5]; d[6] = s[6]; d[7] = s[7];
    d[8] = s[8]; d[9] = s[9]; d[10] = s[10]; d[11] = s[11];
    d[12] = s[12]; d[13] = s[13]; d[14] = s[14]; d[15] = s[15];
    return *this;
}

// FUNCTION: PMR 0x004BB830 sym=??$Add_@USpriteA@Flat@Gfx@@@Interface@Gfx@@QAE_NABUSpriteA@Flat@1@@Z // PSP: bool Gfx::Interface::Add_<Gfx::Flat::SpriteA>(const Gfx::Flat::SpriteA&)

// FUNCTION: PMR 0x004BB8B0 // PSP: Gfx::Flat::QuadS::operator=(const Gfx::Flat::QuadS&) (implicit there)
Gfx::Flat::QuadS& Gfx::Flat::QuadS::operator=(const QuadS& o)
{
    const u32* s = (const u32*)&o;
    u32* d = (u32*)this;
    d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
    d[4] = s[4]; d[5] = s[5]; d[6] = s[6]; d[7] = s[7];
    d[8] = s[8]; d[9] = s[9]; d[10] = s[10]; d[11] = s[11];
    d[12] = s[12]; d[13] = s[13]; d[14] = s[14]; d[15] = s[15];
    d[16] = s[16]; d[17] = s[17]; d[18] = s[18]; d[19] = s[19];
    d[20] = s[20]; d[21] = s[21]; d[22] = s[22]; d[23] = s[23];
    return *this;
}

#if !defined(_MSC_VER)
static_assert(sizeof(Header) == 0x20 && sizeof(PlainHeader) == 0x20, "the primitive header: the data follows at +0x20 (Create_'s size, Draw's p + 1)");
static_assert(offsetof(Gfx::Interface, m_used) == 0x420 && offsetof(Gfx::Interface, m_buf) == 0x430, "Text.cpp's Interface view (Cursor)");
#endif
PMR_VIEW_SIZE_CHECK(Gfx::Interface, PMR_SIZEOF_Interface)
