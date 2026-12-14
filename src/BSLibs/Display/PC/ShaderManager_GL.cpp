#include "pmr/types.h"
#include "pmr/VSlots.h"
#include "pmr/Color.h"
#include "pmr/Singleton.h"
#include "pmr/Matrix.h"
#include "PMR/agents/d3v_gfx_pc.h"
#include "pmr/ViewSize.h"

PMR_VIEW_SIZE_CHECK(Gfx::ShaderManager, PMR_SIZEOF_ShaderManager)
PMR_VIEW_SIZE_CHECK(Gfx::ShaderManager_GL, PMR_SIZEOF_ShaderManager_GL)

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned char GLubyte;
typedef int GLint;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
extern "C" __declspec(dllimport) void __stdcall glEnable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glDisable(GLenum cap);
extern "C" __declspec(dllimport) void __stdcall glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a);
extern "C" __declspec(dllimport) void __stdcall glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a);
extern "C" __declspec(dllimport) void __stdcall glColor4ubv(const GLubyte* v);
extern "C" __declspec(dllimport) void __stdcall glColor3ubv(const GLubyte* v);
extern "C" __declspec(dllimport) void __stdcall glStencilFunc(GLenum func, GLint ref, GLuint mask);
extern "C" __declspec(dllimport) void __stdcall glStencilOp(GLenum fail, GLenum zfail, GLenum zpass);
extern "C" __declspec(dllimport) void __stdcall glBegin(GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glEnd();
extern "C" __declspec(dllimport) void __stdcall glVertex3i(GLint x, GLint y, GLint z);
extern "C" __declspec(dllimport) void __stdcall glVertex3fv(const GLfloat* v);
extern "C" __declspec(dllimport) void __stdcall glTexCoord2f(GLfloat s, GLfloat t);
extern "C" __declspec(dllimport) void __stdcall glMatrixMode(GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glPushMatrix();
extern "C" __declspec(dllimport) void __stdcall glPopMatrix();
extern "C" __declspec(dllimport) void __stdcall glLoadMatrixf(const GLfloat* m);
extern "C" __declspec(dllimport) void __stdcall glAlphaFunc(GLenum func, GLfloat ref);
extern "C" __declspec(dllimport) void __stdcall glPolygonMode(GLenum face, GLenum mode);
extern "C" __declspec(dllimport) void __stdcall glEnableClientState(GLenum a);
extern "C" __declspec(dllimport) void __stdcall glDisableClientState(GLenum a);
extern "C" __declspec(dllimport) void __stdcall glVertexPointer(GLint size, GLenum type, GLsizei stride, const void* p);
extern "C" __declspec(dllimport) void __stdcall glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void* p);
extern "C" __declspec(dllimport) void __stdcall glColorPointer(GLint size, GLenum type, GLsizei stride, const void* p);
extern "C" __declspec(dllimport) void __stdcall glNormalPointer(GLenum type, GLsizei stride, const void* p);
extern "C" __declspec(dllimport) void __stdcall glDrawArrays(GLenum mode, GLint first, GLsizei count);
extern "C" __declspec(dllimport) void __stdcall glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
extern "C" __declspec(dllimport) void __stdcall glTexGeni(GLenum coord, GLenum pname, GLint param);
extern "C" __declspec(dllimport) void __stdcall glColorMaterial(GLenum face, GLenum mode);
extern "C" void* __stdcall gluNewQuadric();
extern "C" void __stdcall gluDeleteQuadric(void* quadric);
extern "C" void __stdcall gluSphere(void* quadric, double radius, int slices, int stacks);

void SinCosRad(float angle, float* s, float* c);
void SinCos(float degrees, float* s, float* c);

namespace Gfx {

enum ZCompare { ZCMP_ALWAYS, ZCMP_LESS };
enum CullOrder { CULL_NONE, CULL_CW, CULL_CCW };

struct TexScroll
{
    float u, v;
    TexScroll& operator=(const TexScroll& o);
};

struct DrawCmd
{
    u32 m_0;
    u32 m_flags;
    TexScroll m_scroll;
    u32 m_texture;
    Color m_color;
    s8 m_layer;
    u8 m_blend;
    u8 pad1a[2];
    Color m_envColor;

    bool TestFlag(int bit) const { return (m_flags >> bit) & 1; }
    static u32 mask[];
};

struct SphereMapState
{
    u32 m_flags;
    u32 m_4;
    float m_scaleU;
    float m_scaleV;
    u16 m_texture;
    u16 m_textureAlpha;
    u16 m_textureAlt;
};

class DrawCmdManager
{
public:
    const SphereMapState* GetSphereMap(u32 index) const;
};

struct Strip { u32 m_triCount; int m_first; u32 m_boneCount; u16* m_bones; };

struct Prim
{
    u32 m_0;
    u8 pad04[0xA];
    u8 m_e;
    u8 m_f;
    u8 pad10[0x18];
    u32 m_28;
    u32 m_2c;
    u8 pad30[8];
    u32 m_count;
    u8 pad3c[8];
    Vector3* m_positions;
    u8* m_colors;
    Vector3* m_normals;
    float* m_uvs;
    u8* m_boneIndex;
    u32 m_stripCount;
    Strip* m_strips;
};

struct AnimFrame { Matrix* m_matrices; };

struct State
{
    const void* m_shape;
    const DrawCmd* m_cmd;
    const AnimFrame* m_anim;
    const Matrix* m_matrix;
    u32 m_lightState;
    u16 m_sphereMap;
};

struct Line3D
{
    Vector3 a;
    Color color;
    Vector3 b;
    u32 views;
};
struct Line3DFX
{
    struct Point { Vector3 pos; Color color; };
    Point a;
    Point b;
    int blend;
    u8 pad24[0xC];
};
struct DebugSphere
{
    Vector3 m_pos;
    float m_radius;
    u8 m_color[4];
    u8 m_wire;
};
struct DebugMaterial { u8 pad[7]; u8 m_flags; };
struct DebugAABB
{
    Matrix m_matrix;
    u8 m_color[4];
    u8 pad44[0xC];
    Vector m_min;
    Vector m_max;
    DebugMaterial* m_mat;
    u8 pad74[0xC];
};
struct Sprite
{
    Vector3 m_pos;
    float m_size;
    float m_angle;
    u8 m_color[4];
    u16 m_next;
    u8 pad1A[4];
    u8 m_view;
    u8 m_tex;
};
struct TriFlat
{
    float p0[3];
    float s0;
    float p1[3];
    float t0;
    float p2[3];
    u8 color[4];
    float uv1[2];
    float uv2[2];
};
struct TriShaded
{
    u8 c0[4];
    u8 c1[4];
    u8 c2[4];
    u32 m_c;
    float p0[3];
    float s0;
    float p1[3];
    float t0;
    float p2[3];
    u32 m_3c;
    float uv1[2];
    float uv2[2];
};
struct QuadFlat
{
    float p0[3];
    float t0;
    float p1[3];
    float t1;
    float p2[3];
    u32 m_2c;
    float p3[3];
    u8 color[4];
};

class RenderStateManager
{
public:
    void EnableAlphaBlend(bool on);
    void SetBlendMode(BlendMode mode);
    void EnableLighting(bool on);
    void SetZBufferCmp(ZCompare cmp);
    void EnableZBufferWrite(bool on);
    void EnableZBuffer(bool on);
    void EnableColorWrite(bool on);
    void SetCullMode(CullOrder mode);
    void EnableFog(bool on);
    void SetTextureHandle(u32 handle);

    void* m_vptr;
    u8 pad04[0xC];
    ZCompare m_zCmp;
    bool m_zBuffer;
    bool m_zBufferWrite;
    u8 pad16[6];
    bool m_fog;
};

class LightStateManager
{
public:
    void SetLightRenderState(u32 state, bool force);
};

class Viewport
{
public:
    void EnableOrthoMode(bool on);
    void SetWorldMatrix(const Matrix& m);

    u8 pad000[0x50];
    Matrix m_view;
    u8 pad090[0x90];
    Vector m_eye;
    u8 pad130[0x150];
    ViewIndex m_viewIndex;
};

class Display
{
public:
    virtual void V00(); PMR_VDTOR_2ND virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void SetCurrentViewport(ViewIndex view);

    ViewIndex m_currentView;
    u8 pad08[0xC];
    int m_width;
    int m_height;
};

class GFX_Base
{
public:
    static DrawCmdManager* m_pDrawCmdManager;
    static LightStateManager* m_pLightManager;
    static RenderStateManager* m_pRenderStateManager;
    static Viewport* m_pView;
    static Display* m_pDisplay;
};

} // namespace Gfx

struct GLExtensions
{
    u8 pad00[4];
    bool m_stencil;
};
#if defined(_MSC_VER)
namespace Gfx { class GFX_PC { public: u8 pad000[0x110]; GLExtensions* m_glExt;  }; }
#else
namespace Gfx { class GFX_PC { public: u8 pad000[sizeof(void*) == 8 ? 0x220 : 0x110];  GLExtensions* m_glExt;  }; }
#endif

class TexMatrix
{
public:
    float m[4][4];
    TexMatrix(const TexMatrix& o) { Set(o); }
    void Set(const TexMatrix& o);
};

// GLOBAL: PMR 0x0051C270
Gfx::Prim g_skinnedMesh = { 0, {0}, 0, 0, {0}, 0xFFFF, 0xFFFFFFFF };
struct SkinnedVertex : Vector3 { SkinnedVertex() {} };
extern SkinnedVertex g_skinnedPositions[10000];
extern SkinnedVertex g_skinnedNormals[10000];

inline void ShaderManager_GL_VectorArray_() { Vector v[2]; }

// FUNCTION: PMR 0x004C0600
Gfx::ShaderManager_GL::ShaderManager_GL()
{
    m_quadric = gluNewQuadric();
    g_skinnedMesh.m_f = 0;
    g_skinnedMesh.m_0 = 0;
    g_skinnedMesh.m_uvs = 0;
    g_skinnedMesh.m_colors = 0;
    g_skinnedMesh.m_boneIndex = 0;
    g_skinnedMesh.m_positions = g_skinnedPositions;
    g_skinnedMesh.m_normals = g_skinnedNormals;
}

// FUNCTION: PMR 0x004C0650
Gfx::ShaderManager_GL::~ShaderManager_GL()
{
    gluDeleteQuadric(m_quadric);
}

// FUNCTION: PMR 0x004C0670 // PSP: Gfx::ShaderManager_PSP::_Draw_MorphTarget(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_MorphTarget(const Entry& e)
{
}

// FUNCTION: PMR 0x004C0680 // PSP: Gfx::ShaderManager_PSP::_Begin_Shadow()
void Gfx::ShaderManager_GL::_Begin_Shadow()
{
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    GFX_Base::m_pRenderStateManager->SetZBufferCmp(ZCMP_LESS);
    glEnable(0xB90);                        // GL_STENCIL_TEST
    glColorMask(0, 0, 0, 0);
    glStencilFunc(0x207, 1, 0xFFFFFFFF);    // GL_ALWAYS
}

// FUNCTION: PMR 0x004C06D0 // PSP: Gfx::ShaderManager_PSP::_End_Shadow()
void Gfx::ShaderManager_GL::_End_Shadow()
{
    glColorMask(1, 1, 1, 1);
    GFX_Base::m_pView->EnableOrthoMode(true);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(false);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    glColor4ub(0, 0, 0, 0x40);
    bool fog = GFX_Base::m_pRenderStateManager->m_fog;
    GFX_Base::m_pRenderStateManager->EnableFog(false);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_5);
    glStencilFunc(0x205, 0, 0xFFFFFFFF);    // GL_NOTEQUAL
    glStencilOp(0x1E00, 0x1E00, 0x1E00);    // GL_KEEP
    int w = GFX_Base::m_pDisplay->m_width;
    int h = GFX_Base::m_pDisplay->m_height;
    glBegin(7);                             // GL_QUADS
    glVertex3i(0, 0, -1000);
    glVertex3i(w, 0, -1000);
    glVertex3i(w, h, -1000);
    glVertex3i(0, h, -1000);
    glEnd();
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_NONE);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
    GFX_Base::m_pRenderStateManager->SetZBufferCmp(ZCMP_LESS);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
    glDisable(0xB90);                       // GL_STENCIL_TEST
    GFX_Base::m_pRenderStateManager->EnableFog(fog);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(true);
    GFX_Base::m_pView->EnableOrthoMode(false);
}

// FUNCTION: PMR 0x004C0830
void Gfx::ShaderManager_GL::_SetArrays(const Entry& e, u8 flags)
{
    const Prim* a = e.m_prim;
    glEnableClientState(0x8074);
    glVertexPointer(3, 0x1406, 0xC, a->m_positions);
    if ((flags & 2) && a->m_uvs) {
        glEnableClientState(0x8078);
        glTexCoordPointer(2, 0x1406, 8, a->m_uvs);
    } else {
        glDisableClientState(0x8078);
    }
    if ((flags & 4) && a->m_colors) {
        glEnableClientState(0x8076);
        glColorPointer(4, 0x1401, 4, a->m_colors);
    } else {
        glDisableClientState(0x8076);
    }
    if ((flags & 1) && a->m_normals) {
        glEnableClientState(0x8075);
        glNormalPointer(0x1406, 0xC, a->m_normals);
    } else {
        glDisableClientState(0x8075);
    }
}

// FUNCTION: PMR 0x004C0900
void Gfx::ShaderManager_GL::_DrawPrim(const Entry& e)
{
    const Prim* b = e.m_prim;
    for (u32 i = 0; i < b->m_stripCount; i++) {
        Strip* s = &b->m_strips[i];
        glDrawArrays(4, s->m_first, s->m_triCount * 3);     // GL_TRIANGLES
    }
}

// FUNCTION: PMR 0x004C0950
void Gfx::ShaderManager_GL::_PopTextureMatrix()
{
    glMatrixMode(0x1702);                   // GL_TEXTURE
    glPopMatrix();
    glMatrixMode(0x1700);                   // GL_MODELVIEW
}

// FUNCTION: PMR 0x004C0970
void Gfx::ShaderManager_GL::_EnableAlphaTest(bool on)
{
    if (on) {
        GFX_Base::m_pRenderStateManager->EnableColorWrite(false);
        glAlphaFunc(0x204, 0.7f);           // GL_GREATER
        glEnable(0xBC0);                    // GL_ALPHA_TEST
    } else {
        GFX_Base::m_pRenderStateManager->EnableColorWrite(true);
        glDisable(0xBC0);
    }
}

// FUNCTION: PMR 0x004C09C0 // PSP: Gfx::ShaderManager_PSP::_Draw3DFXLines(const Gfx::Line3DFX*, unsigned int)
void Gfx::ShaderManager_GL::_Draw3DFXLines(const Line3DFX* lines, u32 count)
{
    int blend = -1;
    bool ended = true;
    for (u32 i = 0; i < count; i++) {
        if (blend != lines[i].blend) {
            if (!ended) {
                ended = true;
                glEnd();
            }
            blend = lines[i].blend;
            GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)blend);
        }
        if (ended) {
            glBegin(1);
            ended = false;
        }
        glColor3ubv(&lines[i].a.color.r);
        glVertex3fv(&lines[i].a.pos.x);
        glColor3ubv(&lines[i].b.color.r);
        glVertex3fv(&lines[i].b.pos.x);
    }
    if (!ended)
        glEnd();
}

// FUNCTION: PMR 0x004C0A60
void Gfx::ShaderManager_GL::DrawTriangles(const Vector* verts, const u16* indices, u32 count, Color c, bool flag)
{
    GFX_Base::m_pDisplay->SetCurrentViewport(GFX_Base::m_pView->m_viewIndex);
    GFX_Base::m_pView->EnableOrthoMode(true);
    GFX_Base::m_pRenderStateManager->EnableZBuffer(flag);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(flag);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_NONE);
    GFX_Base::m_pRenderStateManager->EnableLighting(false);
    glEnableClientState(0x8074);    // GL_VERTEX_ARRAY
    glDisableClientState(0x8076);   // GL_COLOR_ARRAY
    glColor4ub(c.r, c.g, c.b, c.a);
    glVertexPointer(3, 0x1406, 0x10, verts);    // GL_FLOAT
    glDrawElements(4, count, 0x1403, indices);  // GL_TRIANGLES, GL_UNSIGNED_SHORT
    GFX_Base::m_pView->EnableOrthoMode(false);
}

// FUNCTION: PMR 0x004C0B30
void Gfx::ShaderManager_GL::_DrawGroupTriFlat(const TriFlat* t, u32 count)
{
    glBegin(4);
    for (u32 i = 0; i < count; i++) {
        glColor4ubv(t[i].color);
        glTexCoord2f(t[i].s0, t[i].t0);
        glVertex3fv(t[i].p0);
        glTexCoord2f(t[i].uv1[0], t[i].uv1[1]);
        glVertex3fv(t[i].p1);
        glTexCoord2f(t[i].uv2[0], t[i].uv2[1]);
        glVertex3fv(t[i].p2);
    }
    glEnd();
}

// FUNCTION: PMR 0x004C0BB0
void Gfx::ShaderManager_GL::_DrawGroupTriShaded(const TriShaded* t, u32 count)
{
    glBegin(4);
    for (u32 i = 0; i < count; i++) {
        glColor4ubv(t[i].c0);
        glTexCoord2f(t[i].s0, t[i].t0);
        glVertex3fv(t[i].p0);
        glColor4ubv(t[i].c1);
        glTexCoord2f(t[i].uv1[0], t[i].uv1[1]);
        glVertex3fv(t[i].p1);
        glColor4ubv(t[i].c2);
        glTexCoord2f(t[i].uv2[0], t[i].uv2[1]);
        glVertex3fv(t[i].p2);
    }
    glEnd();
}

// FUNCTION: PMR 0x004C0C40
void Gfx::ShaderManager_GL::_DrawGroupQuadFlat(const QuadFlat* q, u32 count)
{
    glBegin(4);
    for (u32 i = 0; i < count; i++) {
        glColor4ubv(q[i].color);
        glTexCoord2f(0.0f, q[i].t0);
        glVertex3fv(q[i].p0);
        glTexCoord2f(1.0f, q[i].t0);
        glVertex3fv(q[i].p1);
        glTexCoord2f(0.0f, q[i].t1);
        glVertex3fv(q[i].p2);
        glTexCoord2f(1.0f, q[i].t0);
        glVertex3fv(q[i].p1);
        glTexCoord2f(1.0f, q[i].t1);
        glVertex3fv(q[i].p3);
        glTexCoord2f(0.0f, q[i].t1);
        glVertex3fv(q[i].p2);
    }
    glEnd();
}

// FUNCTION: PMR 0x004C0CF0
static u16 MakeVersion(u32 minor)
{
    return (u16)((minor & 0xFF) | 0x600);
}

// FUNCTION: PMR 0x004C0D00
u16 Gfx::ShaderManager_GL::ShapeVersion() const
{
    return MakeVersion(1);
}

// FUNCTION: PMR 0x004C0D10
void Gfx::ShaderManager_GL::_Draw_Shadow(const Entry& e)
{
    if (!((Gfx::GFX_PC*&)Singleton<Gfx::GFX_Base>::pSingleton)->m_glExt->m_stencil)
        return;
    const Prim* g = e.m_prim;
    GFX_Base::m_pRenderStateManager->SetTextureHandle(0xFFFF);
    SetWorldMatrix(((const State*)e.m_state)->m_matrix);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CCW);
    glStencilOp(0x1E00, 0x1E02, 0x1E00);    // GL_KEEP, GL_INCR, GL_KEEP
    _DrawShadowVolume(((const State*)e.m_state)->m_matrix, &g->m_positions->x, &g->m_normals->x, g->m_count);
    GFX_Base::m_pRenderStateManager->SetCullMode(CULL_CW);
    glStencilOp(0x1E00, 0x1E03, 0x1E00);    // GL_KEEP, GL_DECR, GL_KEEP
    _DrawShadowVolume(((const State*)e.m_state)->m_matrix, &g->m_positions->x, &g->m_normals->x, g->m_count);
}

// FUNCTION: PMR 0x004C0DD0
void Gfx::ShaderManager_GL::_PushTextureMatrix(const void* material)
{
    static TexMatrix s_mat(((TexMatrix&)Matrix_Base::m_identity));
    *(TexScroll*)&s_mat.m[3][0] = ((const DrawCmd*)material)->m_scroll;
    glMatrixMode(0x1702);
    glPushMatrix();
    glLoadMatrixf(&s_mat.m[0][0]);
    glMatrixMode(0x1700);
}

// FUNCTION: PMR 0x004C0E70 // PSP: Gfx::ShaderManager_PSP::_Draw3DLines(const Gfx::Line3D*, unsigned int)
void Gfx::ShaderManager_GL::_Draw3DLines(const Line3D* lines, u32 count)
{
    ViewIndex view = GFX_Base::m_pView->m_viewIndex;
    glBegin(1);                             // GL_LINES
    for (u32 i = 0; i < count; i++, lines++) {
        if (lines->views & (1 << view)) {
            glColor3ubv(&lines->color.r);
            glVertex3fv(&lines->a.x);
            glVertex3fv(&lines->b.x);
        }
    }
    glEnd();
}

// FUNCTION: PMR 0x004C0EE0 // PSP: Gfx::ShaderManager_PSP::_DrawSpheres(const Gfx::DebugSphere*, unsigned int)
void Gfx::ShaderManager_GL::_DrawSpheres(const DebugSphere* sp, u32 count)
{
    Matrix m;
    m.Identity();
    for (u32 i = 0; i < count; i++) {
        if (sp[i].m_wire) {
            GFX_Base::m_pView->SetWorldMatrix(Matrix_Base::m_identity);
            Vector p(PMR_LOAD_VEC(&sp[i].m_pos));
            Vector ax[2];
            Vector v, q;
            v.Sub(GFX_Base::m_pView->m_eye, p);
            v.Normalize();
            ax[0].x = -v.z;
            ax[0].y = 0.0f;
            ax[0].z = v.x;
            ax[0].Normalize();
            ax[1].Cross(v, ax[0]);
            ax[0] *= sp[i].m_radius;
            ax[1] *= sp[i].m_radius;
            float cs[2];
            cs[1] = -0.0998334214f;
            cs[0] = 0.995004177f;
            q = p;
            q.ScaleAdd(ax[0], cs[0]);
            q.ScaleAdd(ax[1], cs[1]);
            glBegin(1);
            glColor3ubv(sp[i].m_color);
            float a = 0.0f;
            do {
                glVertex3fv(&q.x);
                q = p;
                SinCosRad(a, &cs[1], &cs[0]);
                q.ScaleAdd(ax[0], cs[0]);
                q.ScaleAdd(ax[1], cs[1]);
                glVertex3fv(&q.x);
                a += 0.1f;
            } while (a < 6.2831850f);
            glEnd();
        } else {
            *(Vector_Base*)m.m[3] = sp[i].m_pos;
            GFX_Base::m_pView->SetWorldMatrix(m);
            glColor4ubv(sp[i].m_color);
            gluSphere(m_quadric, sp[i].m_radius, 16, 16);
        }
    }
}

// FUNCTION: PMR 0x004C1100 // PSP: Gfx::ShaderManager::_Draw_WireFrame(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_WireFrame(const Entry& e)
{
    const DrawCmd* cmd = e.m_cmd;
    glPolygonMode(0x408, 0x1B01);           // GL_FRONT_AND_BACK, GL_LINE
    if (cmd->m_flags & DrawCmd::mask[1]) {
        glColor4ubv(&cmd->m_color.r);
        const Prim* prim = e.m_prim;
        glEnableClientState(0x8074);        // GL_VERTEX_ARRAY
        glVertexPointer(3, 0x1406, 0xC, prim->m_positions);
        glDisableClientState(0x8078);       // GL_TEXTURE_COORD_ARRAY
        glDisableClientState(0x8076);       // GL_COLOR_ARRAY
        glDisableClientState(0x8075);       // GL_NORMAL_ARRAY
        _DrawPrim(e);
        glColor4ubv(&Color::white.r);
    } else {
        if (!e.m_prim->m_colors) {
            glColor4ubv(&Color::white.r);
            _SetArrays(e, 0);
            _DrawPrim(e);
        } else {
            _SetArrays(e, 4);
            _DrawPrim(e);
        }
    }
    glPolygonMode(0x408, 0x1B02);           // GL_FILL
}

SkinnedVertex g_skinnedPositions[10000];
SkinnedVertex g_skinnedNormals[10000];

// FUNCTION: PMR 0x004C11D0 // PSP: Gfx::ShaderManager_PSP::_Draw_Skin(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_Skin(const Entry& e)
{
    const Prim* m = e.m_prim;
    g_skinnedMesh.m_colors = m->m_colors;
    g_skinnedMesh.m_uvs = m->m_uvs;
    Vector3* srcPos = m->m_positions;
    Vector3* srcNrm = m->m_normals;
    u8* bone = m->m_boneIndex;
    Vector3* dstPos = g_skinnedPositions;
    Vector3* dstNrm = g_skinnedNormals;
    for (u32 s = 0; s < m->m_stripCount; s++) {
        Strip* strip = &m->m_strips[s];
        for (u32 v = 0; v < strip->m_triCount * 3; v++) {
            dstPos->Transform(*srcPos, ((const State*)e.m_state)->m_anim->m_matrices[*bone]);
            srcPos++;
            dstPos++;
#if defined(__LP64__) || defined(_WIN64)
            {
                Vector n = PMR_LOAD_VEC(dstNrm);
                n.TransformOrientation(PMR_LOAD_VEC(srcNrm), ((const State*)e.m_state)->m_anim->m_matrices[*bone]);
                __builtin_memcpy((void*)dstNrm, (const void*)&n, sizeof n);
            }
#else
            ((Vector*)dstNrm)->TransformOrientation(*(const Vector*)srcNrm, ((const State*)e.m_state)->m_anim->m_matrices[*bone]);
#endif
            srcNrm++;
            dstNrm++;
            bone++;
        }
    }
    Entry a;
    a.m_state = e.m_state;
    a.m_flags = e.m_flags;
    a.m_cmd = e.m_cmd;
    a.m_view = e.m_view;
    a.m_next = e.m_next;
    a.m_prim = &g_skinnedMesh;
    g_skinnedMesh.m_stripCount = m->m_stripCount;
    g_skinnedMesh.m_e = m->m_e;
    g_skinnedMesh.m_strips = m->m_strips;
    _DrawEntry(a);
}

// FUNCTION: PMR 0x004C1320 // PSP: Gfx::ShaderManager_PSP::DrawWithAlphaTest(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::DrawWithAlphaTest(const Entry& e)
{
    if (e.m_cmd->TestFlag(7) && GFX_Base::m_pRenderStateManager->m_zBufferWrite) {
        u8 blend = e.m_cmd->m_blend;
        if (blend != 2 && blend != 3) {
            GFX_Base::m_pRenderStateManager->EnableColorWrite(false);
            glAlphaFunc(0x204, 0.7f);
            glEnable(0xBC0);
            _DrawPrim(e);
            GFX_Base::m_pRenderStateManager->EnableColorWrite(true);
            glDisable(0xBC0);
        }
        ZCompare saved = GFX_Base::m_pRenderStateManager->m_zCmp;
        GFX_Base::m_pRenderStateManager->SetZBufferCmp(ZCMP_LESS);
        GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
        _DrawPrim(e);
        GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
        GFX_Base::m_pRenderStateManager->SetZBufferCmp(saved);
    } else {
        _DrawPrim(e);
    }
}

// FUNCTION: PMR 0x004C13F0 // PSP: Gfx::ShaderManager_PSP::_DrawBoundingBoxes(const Gfx::DebugAABB*, unsigned int)
void Gfx::ShaderManager_GL::_DrawBoundingBoxes(const DebugAABB* b, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        GFX_Base::m_pView->SetWorldMatrix(b[i].m_matrix);
        Vector c[8];
        c[0].Vector_Base::operator=((Vector&)c[1].Vector_Base::operator=((Vector&)c[2].Vector_Base::operator=(
            (Vector&)c[3].Vector_Base::operator=(b[i].m_min))));
        c[1].x = b[i].m_max.x;
        c[2].x = b[i].m_max.x;
        c[2].z = b[i].m_max.z;
        c[3].z = b[i].m_max.z;
        c[4].Vector_Base::operator=((Vector&)c[5].Vector_Base::operator=((Vector&)c[6].Vector_Base::operator=(
            (Vector&)c[7].Vector_Base::operator=(b[i].m_max))));
        c[5].x = b[i].m_min.x;
        c[6].x = b[i].m_min.x;
        c[6].z = b[i].m_min.z;
        c[7].z = b[i].m_min.z;
        if (b[i].m_mat && (b[i].m_mat->m_flags & 1))
            glPolygonMode(0x408, 0x1B01);
        glBegin(7);
        glColor4ubv(b[i].m_color);
        glVertex3fv(&c[0].x); glVertex3fv(&c[1].x); glVertex3fv(&c[2].x); glVertex3fv(&c[3].x);
        glVertex3fv(&c[4].x); glVertex3fv(&c[5].x); glVertex3fv(&c[6].x); glVertex3fv(&c[7].x);
        glVertex3fv(&c[0].x); glVertex3fv(&c[6].x); glVertex3fv(&c[7].x); glVertex3fv(&c[1].x);
        glVertex3fv(&c[3].x); glVertex3fv(&c[5].x); glVertex3fv(&c[4].x); glVertex3fv(&c[2].x);
        glVertex3fv(&c[0].x); glVertex3fv(&c[6].x); glVertex3fv(&c[5].x); glVertex3fv(&c[3].x);
        glVertex3fv(&c[2].x); glVertex3fv(&c[4].x); glVertex3fv(&c[7].x); glVertex3fv(&c[1].x);
        glEnd();
        if (b[i].m_mat && (b[i].m_mat->m_flags & 1))
            glPolygonMode(0x408, 0x1B02);
    }
}

struct SpriteVertex
{
    Vector3 m_pos;
    float m_uv[2];
    u8 m_color[4];
};

// FUNCTION: PMR 0x004C15E0 // PSP: Gfx::ShaderManager_PSP::_Draw3DSprites(const unsigned short*, const Gfx::Sprite*, unsigned int)
void Gfx::ShaderManager_GL::_Draw3DSprites(const u16* heads, const Sprite* sprites, u32 count)
{
    SpriteVertex v[4];
    int tex = -1;
    glPushMatrix();
    glLoadMatrixf(&Matrix_Base::m_identity.m[0][0]);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
    int i = 0;
    const u16* head = heads;
    for (int n = 700; n != 0; n--, i++, head++) {
        u16 idx = *head;
        bool first = true;
        bool begun = false;
        if (idx < 0xFFFF) {
            do {
                const Sprite* s = &sprites[idx];
                idx = s->m_next;
                if (s->m_view == 0 || s->m_view == GFX_Base::m_pDisplay->m_currentView) {
                    Vector_Base pos;
                    pos = s->m_pos;
                    pos *= GFX_Base::m_pView->m_view;
                    if (tex != s->m_tex) {
                        tex = s->m_tex;
                        if (!first) {
                            glEnd();
                            GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)tex);
                            glBegin(7);
                        } else
                            GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)tex);
                    }
                    if (first) {
                        GFX_Base::m_pRenderStateManager->SetTextureHandle(i);
                        first = false;
                    }
                    v[0].m_pos.z = v[1].m_pos.z = v[2].m_pos.z = v[3].m_pos.z = pos.z;
                    float half = s->m_size * 0.5f;
                    float x = pos.x;
                    float y = pos.y;
                    if (s->m_angle == 0.0f) {
                        v[0].m_pos.x = v[1].m_pos.x = x - half;
                        v[2].m_pos.x = v[3].m_pos.x = x + half;
                        v[0].m_pos.y = v[3].m_pos.y = y - half;
                        v[1].m_pos.y = v[2].m_pos.y = y + half;
                    } else {
                        float sn, cs;
                        SinCos(225.0f - s->m_angle, &sn, &cs);
                        half *= 1.4142137f;
                        sn *= half;
                        cs *= half;
                        v[0].m_pos.x = cs + x;
                        v[0].m_pos.y = sn + y;
                        v[2].m_pos.x = x - cs;
                        v[2].m_pos.y = y - sn;
                        v[1].m_pos.x = sn + x;
                        v[1].m_pos.y = y - cs;
                        v[3].m_pos.x = x - sn;
                        v[3].m_pos.y = cs + y;
                    }
                    if (!begun) {
                        glBegin(7);
                        begun = true;
                    }
                    glColor4ubv(s->m_color);
                    glTexCoord2f(1.0f, 1.0f);
                    glVertex3fv(&v[3].m_pos.x);
                    glTexCoord2f(1.0f, 0.0f);
                    glVertex3fv(&v[2].m_pos.x);
                    glTexCoord2f(0.0f, 0.0f);
                    glVertex3fv(&v[1].m_pos.x);
                    glTexCoord2f(0.0f, 1.0f);
                    glVertex3fv(&v[0].m_pos.x);
                    if (tex == 6) {
                        glEnd();
                        GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
                        GFX_Base::m_pRenderStateManager->EnableColorWrite(false);
                        glAlphaFunc(0x204, 0.7f);
                        glEnable(0xBC0);
                        glBegin(7);
                        glColor4ubv(s->m_color);
                        glTexCoord2f(1.0f, 1.0f);
                        glVertex3fv(&v[3].m_pos.x);
                        glTexCoord2f(1.0f, 0.0f);
                        glVertex3fv(&v[2].m_pos.x);
                        glTexCoord2f(0.0f, 0.0f);
                        glVertex3fv(&v[1].m_pos.x);
                        glTexCoord2f(0.0f, 1.0f);
                        glVertex3fv(&v[0].m_pos.x);
                        glEnd();
                        GFX_Base::m_pRenderStateManager->EnableColorWrite(true);
                        glDisable(0xBC0);
                        GFX_Base::m_pRenderStateManager->EnableZBufferWrite(false);
                        begun = false;
                    }
                }
            } while (idx < 0xFFFF);
            if (begun)
                glEnd();
        }
    }
    glPopMatrix();
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_5);
    GFX_Base::m_pRenderStateManager->EnableZBufferWrite(true);
}

// FUNCTION: PMR 0x004C19F0 // PSP: Gfx::ShaderManager_PSP::_Draw_Base(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_Base(const Entry& e)
{
    const DrawCmd* mat = e.m_cmd;
    if (mat->TestFlag(1))
        _PushTextureMatrix(mat);
    if (mat->m_flags & DrawCmd::mask[1]) {
        glColor4ubv(&mat->m_color.r);
        _SetArrays(e, 2);
        DrawWithAlphaTest(e);
        glColor4ubv(&Color::white.r);
    } else {
        _SetArrays(e, 6);
        DrawWithAlphaTest(e);
    }
    if (mat->TestFlag(1)) {
        glMatrixMode(0x1702);
        glPopMatrix();
        glMatrixMode(0x1700);
    }
}

// FUNCTION: PMR 0x004C1B60 // PSP: Gfx::ShaderManager_PSP::_Draw_Light(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_Light(const Entry& e)
{
    const DrawCmd* mat = e.m_cmd;
    if (mat->TestFlag(1))
        _PushTextureMatrix(mat);
    GFX_Base::m_pLightManager->SetLightRenderState(((const State*)e.m_state)->m_lightState, true);
    if (mat->m_flags & DrawCmd::mask[1]) {
        glEnable(0xB57);                    // GL_COLOR_MATERIAL
        glColorMaterial(0x404, 0x1602);     // GL_FRONT, GL_AMBIENT_AND_DIFFUSE
        glColor4ubv(&mat->m_color.r);
        _SetArrays(e, 3);
        DrawWithAlphaTest(e);
        glColor4ubv(&Color::white.r);
        glDisable(0xB57);
    } else {
        _SetArrays(e, 7);
        DrawWithAlphaTest(e);
    }
    GFX_Base::m_pRenderStateManager->EnableLighting(false);
    if (mat->TestFlag(1)) {
        glMatrixMode(0x1702);
        glPopMatrix();
        glMatrixMode(0x1700);
    }
}

// FUNCTION: PMR 0x004C1D50 // PSP: Gfx::ShaderManager_PSP::_Draw_SphereMap(const Gfx::ShaderManager::Entry&)
void Gfx::ShaderManager_GL::_Draw_SphereMap(const Entry& e)
{
    const Prim* arrays = e.m_prim;
    const DrawCmd* mat = e.m_cmd;
    const SphereMapState* rec = GFX_Base::m_pDrawCmdManager->GetSphereMap(((const State*)e.m_state)->m_sphereMap);
    if (mat->TestFlag(4))
        _Draw_Light(e);
    else
        _Draw_Base(e);
    if (!arrays->m_normals)
        return;
    Matrix m;
    m = GFX_Base::m_pView->m_view;
    m.m[0][1] = -m.m[0][1];
    m.m[1][1] = -m.m[1][1];
    m.m[2][1] = -m.m[2][1];
    if (rec->m_flags & 1) {
        float su = rec->m_scaleU;
        if (su == 0.0f)
            su = 1.0f;
        m.m[3][0] = ((const State*)e.m_state)->m_matrix->m[3][0] / su;
        float sv = rec->m_scaleV;
        if (sv == 0.0f)
            sv = 1.0f;
        m.m[3][1] = ((const State*)e.m_state)->m_matrix->m[3][2] / sv;
    }
    int mode = 2;
    if (mat->TestFlag(9)) {
        if (mat->m_envColor.a >= 0xE6) {
            mode = 0;
            GFX_Base::m_pRenderStateManager->SetTextureHandle(rec->m_textureAlpha);
        } else {
            GFX_Base::m_pRenderStateManager->SetTextureHandle(rec->m_texture);
        }
    } else if (mat->TestFlag(10)) {
        GFX_Base::m_pRenderStateManager->SetTextureHandle(rec->m_textureAlt);
    }
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(true);
    GFX_Base::m_pRenderStateManager->SetBlendMode((BlendMode)mode);
    GFX_Base::m_pRenderStateManager->SetZBufferCmp(ZCMP_LESS);
    glColor4ubv(&mat->m_envColor.r);
    glMatrixMode(0x1702);
    glTexGeni(0x2000, 0x2500, 0x2402);      // GL_S, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP
    glTexGeni(0x2001, 0x2500, 0x2402);
    glEnable(0xC60);
    glEnable(0xC61);
    glPushMatrix();
    glLoadMatrixf(&m.m[0][0]);
    const Prim* a = e.m_prim;
    glEnableClientState(0x8074);
    glVertexPointer(3, 0x1406, 0xC, a->m_positions);
    glDisableClientState(0x8078);
    glDisableClientState(0x8076);
    if (a->m_normals) {
        glEnableClientState(0x8075);
        glNormalPointer(0x1406, 0xC, a->m_normals);
    } else {
        glDisableClientState(0x8075);
    }
    DrawWithAlphaTest(e);
    glPopMatrix();
    glDisable(0xC60);
    glDisable(0xC61);
    glMatrixMode(0x1700);
    glColor4ubv(&Color::white.r);
    GFX_Base::m_pRenderStateManager->SetZBufferCmp(ZCMP_ALWAYS);
    GFX_Base::m_pRenderStateManager->EnableAlphaBlend(false);
    GFX_Base::m_pRenderStateManager->SetTextureHandle(mat->m_texture);
    GFX_Base::m_pRenderStateManager->SetBlendMode(BLEND_5);
}

// FUNCTION: PMR 0x004C1FF0
void Gfx::ShaderManager_GL::_DrawShadowVolume(const void* world, const float* positions, const float* normals, u32 count)
{
}
// FUNCTION: PMR 0x004C2000 sym=??_GShaderManager_GL@Gfx@@UAEPAXI@Z
