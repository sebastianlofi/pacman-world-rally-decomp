// C entry points: PMR.exe's opengl32 imports (all 67) plus the procs its caps probe fetches, and the few
// entry points our own code asks for by name (GLU, the overlays of gfx/PromptGlyphDraw.h, the movie output).
// Each forwards to the current GlContext; with no context they do nothing (and queries return zeros).
#include "gfx/glshim/GlShim.h"

#include <cstring>

#include "gfx/GlContext.h"

namespace pmr::gfx {
namespace {
GlContext* g_ctx = nullptr;
}
void SetShimContext(GlContext* ctx) { g_ctx = ctx; }
GlContext* ShimContext() { return g_ctx; }
}  // namespace pmr::gfx

namespace gl = pmr::gfx::gl;

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLuint;
typedef unsigned char GLubyte;
typedef float GLfloat;
typedef double GLdouble;
typedef void* HDC;
typedef void* HGLRC;
typedef void (*PROC)();

#define CTX pmr::gfx::ShimContext()
#define CALL(expr) do { if (pmr::gfx::GlContext* shimCtx_ = CTX) shimCtx_->expr; } while (0)

extern "C" {

// ---- opengl32.dll: state
PMR_GLAPI void glEnable(GLenum cap) { CALL(Enable(cap)); }
PMR_GLAPI void glDisable(GLenum cap) { CALL(Disable(cap)); }
PMR_GLAPI void glBlendFunc(GLenum s, GLenum d) { CALL(BlendFunc(s, d)); }
PMR_GLAPI void glDepthFunc(GLenum f) { CALL(DepthFunc(f)); }
PMR_GLAPI void glDepthMask(GLboolean f) { CALL(DepthMask(f != 0)); }
PMR_GLAPI void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { CALL(ColorMask(r != 0, g != 0, b != 0, a != 0)); }
PMR_GLAPI void glAlphaFunc(GLenum f, GLfloat ref) { CALL(AlphaFunc(f, ref)); }
PMR_GLAPI void glStencilFunc(GLenum f, GLint ref, GLuint mask) { CALL(StencilFunc(f, ref, mask)); }
PMR_GLAPI void glStencilOp(GLenum a, GLenum b, GLenum c) { CALL(StencilOp(a, b, c)); }
PMR_GLAPI void glCullFace(GLenum m) { CALL(CullFace(m)); }
PMR_GLAPI void glPolygonMode(GLenum face, GLenum mode) { CALL(PolygonMode(face, mode)); }
PMR_GLAPI void glShadeModel(GLenum m) { CALL(ShadeModel(m)); }
PMR_GLAPI void glHint(GLenum t, GLenum m) { CALL(Hint(t, m)); }
PMR_GLAPI void glPixelStorei(GLenum p, GLint v) { CALL(PixelStorei(p, v)); }
PMR_GLAPI void glFogi(GLenum p, GLint v) { CALL(Fogi(p, v)); }
PMR_GLAPI void glFogf(GLenum p, GLfloat v) { CALL(Fogf(p, v)); }
PMR_GLAPI void glFogfv(GLenum p, const GLfloat* v) { CALL(Fogfv(p, v)); }
PMR_GLAPI void glLightfv(GLenum l, GLenum p, const GLfloat* v) { CALL(Lightfv(l, p, v)); }
PMR_GLAPI void glLightModelfv(GLenum p, const GLfloat* v) { CALL(LightModelfv(p, v)); }
PMR_GLAPI void glColorMaterial(GLenum face, GLenum mode) { CALL(ColorMaterial(face, mode)); }
PMR_GLAPI void glTexGeni(GLenum c, GLenum p, GLint v) { CALL(TexGeni(c, p, v)); }
PMR_GLAPI void glTexEnvf(GLenum t, GLenum p, GLfloat v) { CALL(TexEnvf(t, p, v)); }

// ---- textures
PMR_GLAPI void glGenTextures(GLsizei n, GLuint* names) { CALL(GenTextures(n, names)); }
PMR_GLAPI void glDeleteTextures(GLsizei n, const GLuint* names) { CALL(DeleteTextures(n, names)); }
PMR_GLAPI void glBindTexture(GLenum t, GLuint name) { CALL(BindTexture(t, name)); }
PMR_GLAPI void glTexParameteri(GLenum t, GLenum p, GLint v) { CALL(TexParameteri(t, p, v)); }
PMR_GLAPI void glTexImage2D(GLenum t, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint border, GLenum fmt,
                            GLenum type, const void* px)
{
    CALL(TexImage2D(t, level, ifmt, w, h, border, fmt, type, px));
}

// ---- matrices
PMR_GLAPI void glMatrixMode(GLenum m) { CALL(MatrixMode(m)); }
PMR_GLAPI void glLoadIdentity() { CALL(LoadIdentity()); }
PMR_GLAPI void glLoadMatrixf(const GLfloat* m) { CALL(LoadMatrixf(m)); }
PMR_GLAPI void glMultMatrixf(const GLfloat* m) { CALL(MultMatrixf(m)); }
PMR_GLAPI void glPushMatrix() { CALL(PushMatrix()); }
PMR_GLAPI void glPopMatrix() { CALL(PopMatrix()); }
PMR_GLAPI void glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) { CALL(Ortho(l, r, b, t, n, f)); }
PMR_GLAPI void glGetFloatv(GLenum p, GLfloat* out)
{
    if (CTX) CTX->GetFloatv(p, out); else if (out) out[0] = 0;
}
PMR_GLAPI void glGetIntegerv(GLenum p, GLint* out)
{
    if (CTX) CTX->GetIntegerv(p, out); else if (out) out[0] = 0;
}
PMR_GLAPI const GLubyte* glGetString(GLenum name) { return CTX ? (const GLubyte*)CTX->GetString(name) : nullptr; }

// ---- framebuffer
PMR_GLAPI void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { CALL(Viewport(x, y, w, h)); }
PMR_GLAPI void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { CALL(Scissor(x, y, w, h)); }
PMR_GLAPI void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { CALL(ClearColor(r, g, b, a)); }
PMR_GLAPI void glClearDepth(GLdouble d) { CALL(ClearDepth(d)); }
PMR_GLAPI void glClear(GLbitfield m) { CALL(Clear(m)); }

// ---- immediate mode
PMR_GLAPI void glBegin(GLenum m) { CALL(Begin(m)); }
PMR_GLAPI void glEnd() { CALL(End()); }
PMR_GLAPI void glVertex2f(GLfloat x, GLfloat y) { CALL(Vertex2f(x, y)); }
PMR_GLAPI void glVertex2fv(const GLfloat* v) { CALL(Vertex2fv(v)); }
PMR_GLAPI void glVertex2i(GLint x, GLint y) { CALL(Vertex2i(x, y)); }
PMR_GLAPI void glVertex3fv(const GLfloat* v) { CALL(Vertex3fv(v)); }
PMR_GLAPI void glVertex3i(GLint x, GLint y, GLint z) { CALL(Vertex3i(x, y, z)); }
PMR_GLAPI void glColor3ubv(const GLubyte* c) { CALL(Color3ubv(c)); }
PMR_GLAPI void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) { CALL(Color4ub(r, g, b, a)); }
PMR_GLAPI void glColor4ubv(const GLubyte* c) { CALL(Color4ubv(c)); }
PMR_GLAPI void glTexCoord2f(GLfloat s, GLfloat t) { CALL(TexCoord2f(s, t)); }
PMR_GLAPI void glTexCoord2fv(const GLfloat* v) { CALL(TexCoord2fv(v)); }

// ---- arrays
PMR_GLAPI void glEnableClientState(GLenum a) { CALL(EnableClientState(a)); }
PMR_GLAPI void glDisableClientState(GLenum a) { CALL(DisableClientState(a)); }
PMR_GLAPI void glVertexPointer(GLint size, GLenum type, GLsizei stride, const void* p) { CALL(VertexPointer(size, type, stride, p)); }
PMR_GLAPI void glColorPointer(GLint size, GLenum type, GLsizei stride, const void* p) { CALL(ColorPointer(size, type, stride, p)); }
PMR_GLAPI void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void* p) { CALL(TexCoordPointer(size, type, stride, p)); }
PMR_GLAPI void glNormalPointer(GLenum type, GLsizei stride, const void* p) { CALL(NormalPointer(type, stride, p)); }
PMR_GLAPI void glDrawArrays(GLenum m, GLint first, GLsizei n) { CALL(DrawArrays(m, first, n)); }
PMR_GLAPI void glDrawElements(GLenum m, GLsizei n, GLenum type, const void* idx) { CALL(DrawElements(m, n, type, idx)); }

// ---- glu32.dll: not here. The five GLU functions come from the shared GLU replacement (gfx/Glu.h,
// library pmr_enh_glu), which draws through a table of gl* entry points: fill it with
// glu::LoadGLFunctions(pmr::gfx::ShimGetProcAddress, &glu::ActiveGL()). The entry points that table needs
// beyond the game's own imports are glNormal3f, glVertex3f and glMultMatrixd (gluPerspective multiplies its
// SGI cot(fovy / 2) matrix with it). Without glMultMatrixd,
// LoadGLFunctions fails and gluPerspective multiplies nothing: the projection that
// Viewport_PC::_SetProjectionMatrix (0x004C4B20) reads back stays the identity (z row negated);
// with it, it is gluPerspective's matrix (the boot view in a 1280x720 window: 0.75,
// 1.3333, -1.00013, -1, -2.00013), as glu32 gives the Windows builds. glFrustum (Apple's GLU's form
// of gluPerspective, tests) stays:
PMR_GLAPI void glFrustum(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) { CALL(Frustum(l, r, b, t, n, f)); }
PMR_GLAPI void glNormal3f(GLfloat x, GLfloat y, GLfloat z) { CALL(Normal3f(x, y, z)); }
PMR_GLAPI void glVertex3f(GLfloat x, GLfloat y, GLfloat z) { CALL(Vertex3f(x, y, z)); }
PMR_GLAPI void glMultMatrixd(const GLdouble* m) { CALL(MultMatrixd(m)); }   // gluPerspective's matrix

// ---- not imported by the game: the overlays drawn over the finished frame (gfx/PromptGlyphDraw.h,
// gfx/OverlayText.h, movie/GameMovieOutput.h) save and restore the game's state with these, and the
// developer frame capture reads glGetError.
PMR_GLAPI void glPushAttrib(GLbitfield mask) { CALL(PushAttrib(mask)); }
PMR_GLAPI void glPopAttrib() { CALL(PopAttrib()); }
PMR_GLAPI GLenum glGetError() { return CTX ? CTX->GetError() : 0u; }

// ---- NV_vertex_program procs (returned by wglGetProcAddress; static: not exported names)
static PMR_GLAPI void shim_glBindProgramNV(GLenum t, GLuint id) { CALL(BindProgramNV(t, id)); }
static PMR_GLAPI void shim_glExecuteProgramNV(GLenum, GLuint, const GLfloat*) {}
static PMR_GLAPI void shim_glGenProgramsNV(GLsizei n, GLuint* ids) { CALL(GenProgramsNV(n, ids)); }
static PMR_GLAPI void shim_glLoadProgramNV(GLenum t, GLuint id, GLsizei len, const GLubyte* p) { CALL(LoadProgramNV(t, id, len, p)); }
static PMR_GLAPI void shim_glProgramParameter4fNV(GLenum t, GLuint i, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
    CALL(ProgramParameter4fNV(t, i, x, y, z, w));
}
static PMR_GLAPI void shim_glTrackMatrixNV(GLenum t, GLuint a, GLenum m, GLenum x) { CALL(TrackMatrixNV(t, a, m, x)); }
static PMR_GLAPI void shim_glVertexAttribPointerNV(GLuint i, GLint size, GLenum type, GLsizei stride, const void* p)
{
    CALL(VertexAttribPointerNV(i, size, type, stride, p));
}

// ---- opengl32.dll: WGL (the platform layer owns the window and the device; these keep the probe
// 0x004B8200 and Display init 0x004BF480 running if they are ever reached unpatched)
static int g_fakeContext;
PMR_GLAPI HGLRC wglCreateContext(HDC) { return &g_fakeContext; }
PMR_GLAPI int wglMakeCurrent(HDC, HGLRC) { return 1; }
PMR_GLAPI int wglDeleteContext(HGLRC) { return 1; }
PMR_GLAPI HDC wglGetCurrentDC() { return nullptr; }
PMR_GLAPI PROC wglGetProcAddress(const char* name)
{
    struct Entry { const char* name; PROC proc; };
    static const Entry kProcs[] = {
        {"glBindProgramNV", (PROC)&shim_glBindProgramNV},
        {"glExecuteProgramNV", (PROC)&shim_glExecuteProgramNV},
        {"glGenProgramsNV", (PROC)&shim_glGenProgramsNV},
        {"glLoadProgramNV", (PROC)&shim_glLoadProgramNV},
        {"glProgramParameter4fNV", (PROC)&shim_glProgramParameter4fNV},
        {"glTrackMatrixNV", (PROC)&shim_glTrackMatrixNV},
        {"glVertexAttribPointerNV", (PROC)&shim_glVertexAttribPointerNV},
    };
    // Everything else the probe asks for (register combiners, multitexture, ARB pixel format / multisample,
    // texture compression, the WGL extension strings) is reported missing: the game then uses its
    // single-texture, CPU-decompressed, no-multisample paths, which are the ones it draws with anyway.
    for (const Entry& e : kProcs)
        if (name && std::strcmp(name, e.name) == 0)
            return e.proc;
    return nullptr;
}

}  // extern "C"

void* pmr::gfx::ShimGetProcAddress(const char* name)
{
    // Every gl* function above (the NV procs come from wglGetProcAddress below).
    struct Entry { const char* name; void* proc; };
#define PMR_SHIM_PROC(f) {#f, (void*)&f}
    static const Entry kProcs[] = {
        PMR_SHIM_PROC(glEnable), PMR_SHIM_PROC(glDisable), PMR_SHIM_PROC(glBlendFunc), PMR_SHIM_PROC(glDepthFunc),
        PMR_SHIM_PROC(glDepthMask), PMR_SHIM_PROC(glColorMask), PMR_SHIM_PROC(glAlphaFunc), PMR_SHIM_PROC(glStencilFunc),
        PMR_SHIM_PROC(glStencilOp), PMR_SHIM_PROC(glCullFace), PMR_SHIM_PROC(glPolygonMode), PMR_SHIM_PROC(glShadeModel),
        PMR_SHIM_PROC(glHint), PMR_SHIM_PROC(glPixelStorei), PMR_SHIM_PROC(glFogi), PMR_SHIM_PROC(glFogf),
        PMR_SHIM_PROC(glFogfv), PMR_SHIM_PROC(glLightfv), PMR_SHIM_PROC(glLightModelfv), PMR_SHIM_PROC(glColorMaterial),
        PMR_SHIM_PROC(glTexGeni), PMR_SHIM_PROC(glTexEnvf),
        PMR_SHIM_PROC(glGenTextures), PMR_SHIM_PROC(glDeleteTextures), PMR_SHIM_PROC(glBindTexture),
        PMR_SHIM_PROC(glTexParameteri), PMR_SHIM_PROC(glTexImage2D),
        PMR_SHIM_PROC(glMatrixMode), PMR_SHIM_PROC(glLoadIdentity), PMR_SHIM_PROC(glLoadMatrixf),
        PMR_SHIM_PROC(glMultMatrixf), PMR_SHIM_PROC(glPushMatrix), PMR_SHIM_PROC(glPopMatrix), PMR_SHIM_PROC(glOrtho),
        PMR_SHIM_PROC(glGetFloatv), PMR_SHIM_PROC(glGetIntegerv), PMR_SHIM_PROC(glGetString),
        PMR_SHIM_PROC(glViewport), PMR_SHIM_PROC(glScissor), PMR_SHIM_PROC(glClearColor), PMR_SHIM_PROC(glClearDepth),
        PMR_SHIM_PROC(glClear),
        PMR_SHIM_PROC(glBegin), PMR_SHIM_PROC(glEnd), PMR_SHIM_PROC(glVertex2f), PMR_SHIM_PROC(glVertex2fv),
        PMR_SHIM_PROC(glVertex2i), PMR_SHIM_PROC(glVertex3fv), PMR_SHIM_PROC(glVertex3i), PMR_SHIM_PROC(glColor3ubv),
        PMR_SHIM_PROC(glColor4ub), PMR_SHIM_PROC(glColor4ubv), PMR_SHIM_PROC(glTexCoord2f), PMR_SHIM_PROC(glTexCoord2fv),
        PMR_SHIM_PROC(glEnableClientState), PMR_SHIM_PROC(glDisableClientState), PMR_SHIM_PROC(glVertexPointer),
        PMR_SHIM_PROC(glColorPointer), PMR_SHIM_PROC(glTexCoordPointer), PMR_SHIM_PROC(glNormalPointer),
        PMR_SHIM_PROC(glDrawArrays), PMR_SHIM_PROC(glDrawElements),
        PMR_SHIM_PROC(glFrustum), PMR_SHIM_PROC(glNormal3f), PMR_SHIM_PROC(glVertex3f), PMR_SHIM_PROC(glMultMatrixd),
        PMR_SHIM_PROC(glPushAttrib), PMR_SHIM_PROC(glPopAttrib), PMR_SHIM_PROC(glGetError),
    };
#undef PMR_SHIM_PROC
    for (const Entry& e : kProcs)
        if (name && std::strcmp(name, e.name) == 0)
            return e.proc;
    return (void*)wglGetProcAddress(name);
}
