// macOS only: our GLU (gfx/Glu.h) against OpenGL.framework's GLU (derived from the SGI sample
// implementation like Windows' glu32) on an offscreen legacy GL context. Compares the projection
// matrix gluPerspective leaves, every mipmap level gluBuild2DMipmaps uploads (power-of-two,
// non-square, 1-D tails, RGB rows with padding, non-power-of-two sizes) and the vertices
// gluSphere draws (GL feedback mode: window positions, and lit colours, which depend on the
// normals). Exit code 77 = no GL context available (test skipped).
#include "gfx/Glu.h"

#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <OpenGL/glu.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static glu::GLFunctions RealGL()
{
    glu::GLFunctions gl;
    gl.MultMatrixd = (void (*)(const double*))&glMultMatrixd;
    gl.GetIntegerv = (void (*)(unsigned, int*))&glGetIntegerv;
    gl.PixelStorei = (void (*)(unsigned, int))&glPixelStorei;
    gl.TexImage2D = (void (*)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*))&glTexImage2D;
    gl.Begin = (void (*)(unsigned))&glBegin;
    gl.End = (void (*)())&glEnd;
    gl.Normal3f = (void (*)(float, float, float))&glNormal3f;
    gl.Vertex3f = (void (*)(float, float, float))&glVertex3f;
    return gl;
}

static std::vector<std::vector<uint8_t>> ReadLevels(GLuint tex, GLenum format, int components)
{
    std::vector<std::vector<uint8_t>> out;
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    for (int level = 0; level < 16; level++) {
        GLint w = 0, h = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_WIDTH, &w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_HEIGHT, &h);
        if (w == 0 || h == 0)
            break;
        std::vector<uint8_t> px((size_t)w * (size_t)h * (size_t)components + 2);
        px[px.size() - 2] = (uint8_t)w;
        px[px.size() - 1] = (uint8_t)h;
        glGetTexImage(GL_TEXTURE_2D, level, format, GL_UNSIGNED_BYTE, px.data());
        out.push_back(px);
    }
    return out;
}

static void CompareMipmaps(const glu::GLFunctions& gl, int w, int h, GLenum format, int components, int alignment,
                           unsigned seed)
{
    int rowsize = w * components;
    if (rowsize % alignment)
        rowsize += alignment - rowsize % alignment;
    std::vector<uint8_t> img((size_t)rowsize * (size_t)h);
    for (uint8_t& b : img) {
        seed = seed * 1103515245u + 12345u;
        b = (uint8_t)(seed >> 16);
    }
    GLuint tex[2];
    glGenTextures(2, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glBindTexture(GL_TEXTURE_2D, tex[0]);
    int r0 = gluBuild2DMipmaps(GL_TEXTURE_2D, components, w, h, format, GL_UNSIGNED_BYTE, img.data());
    glBindTexture(GL_TEXTURE_2D, tex[1]);
    int r1 = glu::Build2DMipmaps(gl, GL_TEXTURE_2D, components, w, h, format, GL_UNSIGNED_BYTE, img.data());
    GLint align = 0;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
    CHECK(align == alignment);
    CHECK(r0 == 0 && r1 == 0);
    std::vector<std::vector<uint8_t>> a = ReadLevels(tex[0], format, components);
    std::vector<std::vector<uint8_t>> b = ReadLevels(tex[1], format, components);
    bool same = a == b && !a.empty();
    if (!same) {
        std::printf("  mipmaps differ: %dx%d comps %d align %d (levels %zu / %zu)\n", w, h, components, alignment,
                    a.size(), b.size());
        for (size_t l = 0; l < a.size() && l < b.size(); l++) {
            if (a[l] == b[l])
                continue;
            size_t n = 0;
            for (size_t i = 0; i + 2 < a[l].size() && i < b[l].size(); i++)
                n += a[l][i] != b[l][i];
            std::printf("    level %zu: %zu bytes differ\n", l, n);
        }
    }
    CHECK(same);
    glDeleteTextures(2, tex);
}

// The distinct vertices (window position, and colour when lit) of everything gluSphere draws.
// Apple's gluSphere is not SGI's quad.c (it draws the poles as degenerate quad strips and joins the
// strips), so primitives and order differ; the vertices (positions, normals through the lighting)
// must be the same.
static std::set<std::vector<GLfloat>> SphereVertices(bool ours, const glu::GLFunctions& gl, int slices, int stacks,
                                                     GLenum type, int floatsPerVertex)
{
    std::vector<GLfloat> buf(1 << 20);
    glFeedbackBuffer((GLsizei)buf.size(), type, buf.data());
    glRenderMode(GL_FEEDBACK);
    if (ours) {
        glu::Quadric* q = glu::NewQuadric();
        glu::Sphere(gl, q, 0.75, slices, stacks);
        glu::DeleteQuadric(q);
    } else {
        GLUquadric* q = gluNewQuadric();
        gluSphere(q, 0.75, slices, stacks);
        gluDeleteQuadric(q);
    }
    GLint n = glRenderMode(GL_RENDER);
    std::set<std::vector<GLfloat>> out;
    for (GLint i = 0; i < n;) {
        GLint token = (GLint)buf[(size_t)i++];
        if (token != GL_POLYGON_TOKEN)
            break;
        GLint count = (GLint)buf[(size_t)i++];
        for (GLint v = 0; v < count; v++, i += floatsPerVertex)
            out.insert(std::vector<GLfloat>(buf.begin() + i, buf.begin() + i + floatsPerVertex));
    }
    return out;
}

// Every vertex of `b` has one in `a` at the same window position (to 1e-4 pixel: Apple's GL
// transforms in a slightly different order run to run and with lighting on) with the same lit
// colour (to 1e-6; Apple repeats the south pole once per slice with normals that differ in the last
// bit, sin(pi) not being 0 in float, where SGI's fan sends it once).
static bool Covers(const std::set<std::vector<GLfloat>>& a, const std::set<std::vector<GLfloat>>& b, int n)
{
    for (const std::vector<GLfloat>& v : b) {
        bool found = false;
        for (const std::vector<GLfloat>& w : a) {
            bool same = true;
            for (int k = 0; k < n && same; k++)
                same = std::fabs(v[(size_t)k] - w[(size_t)k]) <= (k < 3 ? 1e-4f : 1e-6f);
            if (same) {
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }
    return true;
}

int main()
{
    CGLPixelFormatAttribute attrs[] = { kCGLPFAColorSize, (CGLPixelFormatAttribute)24, kCGLPFAAlphaSize,
                                        (CGLPixelFormatAttribute)8, kCGLPFAAllowOfflineRenderers,
                                        (CGLPixelFormatAttribute)0 };
    CGLPixelFormatObj pix = nullptr;
    GLint npix = 0;
    if (CGLChoosePixelFormat(attrs, &pix, &npix) != kCGLNoError || !pix) {
        std::printf("no OpenGL pixel format: skipped\n");
        return 77;
    }
    CGLContextObj ctx = nullptr;
    if (CGLCreateContext(pix, nullptr, &ctx) != kCGLNoError || !ctx) {
        std::printf("no OpenGL context: skipped\n");
        return 77;
    }
    CGLSetCurrentContext(ctx);
    glu::GLFunctions gl = RealGL();
    // a framebuffer to draw into (the context has no drawable): feedback mode needs one
    GLuint fbo = 0, rb = 0;
    glGenFramebuffersEXT(1, &fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
    glGenRenderbuffersEXT(1, &rb);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, rb);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_RGBA8, 512, 512);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT, rb);
    CHECK(glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT);

    // gluPerspective (the game: fovy from the view, aspect, near, far)
    const double cases[][4] = { { 60.0, 4.0 / 3.0, 1.0, 1000.0 }, { 114.59155 * 0.6, 0.75, 0.5, 30000.0 },
                                { 45.0, 16.0 / 9.0, 0.1, 100.0 } };
    for (const auto& c : cases) {
        GLdouble a[16], b[16];
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(c[0], c[1], c[2], c[3]);
        glGetDoublev(GL_PROJECTION_MATRIX, a);
        glLoadIdentity();
        glu::Perspective(gl, c[0], c[1], c[2], c[3]);
        glGetDoublev(GL_PROJECTION_MATRIX, b);
        // Apple's GLU goes through glFrustum (SGI's sample code, which we follow, through
        // glMultMatrixd): equal to the last bit of the GL's float matrix, signed zeros aside.
        bool close = true;
        for (int i = 0; i < 16; i++)
            close = close && std::fabs(a[i] - b[i]) <= std::fabs(a[i]) * 1.2e-7;
        CHECK(close);
    }
    glLoadIdentity();

    // gluBuild2DMipmaps (the game: GL_RGB / GL_RGBA, GL_UNSIGNED_BYTE)
    CompareMipmaps(gl, 64, 64, GL_RGBA, 4, 4, 1);
    CompareMipmaps(gl, 256, 32, GL_RGBA, 4, 4, 2);
    CompareMipmaps(gl, 8, 128, GL_RGB, 3, 4, 3);
    CompareMipmaps(gl, 2, 2, GL_RGB, 3, 4, 4);
    CompareMipmaps(gl, 1, 16, GL_RGB, 3, 4, 5);
    CompareMipmaps(gl, 32, 1, GL_RGBA, 4, 1, 6);
    CompareMipmaps(gl, 16, 16, GL_RGB, 3, 1, 7);
    CompareMipmaps(gl, 6, 10, GL_RGBA, 4, 4, 8);
    CompareMipmaps(gl, 3, 3, GL_RGB, 3, 4, 9);
    CompareMipmaps(gl, 100, 60, GL_RGBA, 4, 4, 10);
    CompareMipmaps(gl, 640, 480, GL_RGB, 3, 4, 11);
    // level 1 with the caller's alignment (GLU's quirk): skewed rows when not a multiple of it
    CompareMipmaps(gl, 4, 4, GL_RGB, 3, 4, 12);
    // (2x8 GL_RGB with alignment 4 is left out: Apple's GLU, not SGI's code there, computes level 1
    // differently.)
    CompareMipmaps(gl, 4, 4, GL_LUMINANCE, 1, 4, 14);
    CompareMipmaps(gl, 8, 2, GL_LUMINANCE_ALPHA, 2, 8, 15);
    CompareMipmaps(gl, 4, 8, GL_RGB, 3, 2, 16);
    CompareMipmaps(gl, 5, 4, GL_RGB, 3, 4, 17);

    // gluSphere: positions (lighting off) and lit colours (normals) through feedback
    glViewport(0, 0, 512, 512);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(30.0f, 1.0f, 0.5f, 0.0f);
    const int spheres[][2] = { { 16, 16 }, { 8, 4 }, { 3, 2 }, { 30, 20 }, { 2, 1 } };
    for (const auto& s : spheres) {
        glDisable(GL_LIGHTING);
        std::set<std::vector<GLfloat>> a = SphereVertices(false, gl, s[0], s[1], GL_3D, 3);
        std::set<std::vector<GLfloat>> b = SphereVertices(true, gl, s[0], s[1], GL_3D, 3);
        CHECK(b.size() > 2 || s[1] == 1);
        CHECK(Covers(a, b, 3) && Covers(b, a, 3));
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        GLfloat pos[4] = { 1.0f, 2.0f, 3.0f, 0.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, pos);
        a = SphereVertices(false, gl, s[0], s[1], GL_3D_COLOR, 7);
        b = SphereVertices(true, gl, s[0], s[1], GL_3D_COLOR, 7);
        CHECK(Covers(a, b, 7) && Covers(b, a, 7));
        glDisable(GL_LIGHTING);
    }

    CGLSetCurrentContext(nullptr);
    CGLDestroyContext(ctx);
    CGLDestroyPixelFormat(pix);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
