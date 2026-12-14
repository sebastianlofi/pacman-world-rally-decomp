#include "gfx/PromptGlyphDraw.h"

namespace pmr { namespace enh {

namespace {
enum : unsigned
{
    kAllAttribBits = 0x000FFFFF, kProjection = 0x1701, kModelview = 0x1700, kTexture2D = 0x0DE1,
    kBlend = 0x0BE2, kDepthTest = 0x0B71, kCullFace = 0x0B44, kAlphaTest = 0x0BC0, kLighting = 0x0B50,
    kFog = 0x0B60, kStencilTest = 0x0B90, kScissorTest = 0x0C11, kSrcAlpha = 0x0302, kOneMinusSrcAlpha = 0x0303,
    kTexMinFilter = 0x2801, kTexMagFilter = 0x2800, kLinear = 0x2601, kTexWrapS = 0x2802, kTexWrapT = 0x2803,
    kClampToEdge = 0x812F, kTextureEnv = 0x2300, kTextureEnvMode = 0x2200, kModulate = 0x2100,
    kUnpackAlignment = 0x0CF5, kRgba = 0x1908, kUnsignedByte = 0x1401, kQuads = 0x0007,
};

template <typename F> bool Load(void* (*getProc)(const char*), const char* name, F* f)
{
    *f = (F)getProc(name);
    return *f != nullptr;
}
}

bool LoadPromptGlyphGl(void* (*getProc)(const char* name), PromptGlyphGl* gl)
{
    PromptGlyphGl t;
    bool ok = getProc != nullptr;
    if (ok) {
        ok &= Load(getProc, "glPushAttrib", &t.PushAttrib);
        ok &= Load(getProc, "glPopAttrib", &t.PopAttrib);
        ok &= Load(getProc, "glMatrixMode", &t.MatrixMode);
        ok &= Load(getProc, "glPushMatrix", &t.PushMatrix);
        ok &= Load(getProc, "glPopMatrix", &t.PopMatrix);
        ok &= Load(getProc, "glLoadIdentity", &t.LoadIdentity);
        ok &= Load(getProc, "glOrtho", &t.Ortho);
        ok &= Load(getProc, "glViewport", &t.Viewport);
        ok &= Load(getProc, "glEnable", &t.Enable);
        ok &= Load(getProc, "glDisable", &t.Disable);
        ok &= Load(getProc, "glBlendFunc", &t.BlendFunc);
        ok &= Load(getProc, "glGenTextures", &t.GenTextures);
        ok &= Load(getProc, "glBindTexture", &t.BindTexture);
        ok &= Load(getProc, "glTexParameteri", &t.TexParameteri);
        ok &= Load(getProc, "glTexEnvf", &t.TexEnvf);
        ok &= Load(getProc, "glPixelStorei", &t.PixelStorei);
        ok &= Load(getProc, "glTexImage2D", &t.TexImage2D);
        ok &= Load(getProc, "glBegin", &t.Begin);
        ok &= Load(getProc, "glEnd", &t.End);
        ok &= Load(getProc, "glColor4ub", &t.Color4ub);
        ok &= Load(getProc, "glTexCoord2f", &t.TexCoord2f);
        ok &= Load(getProc, "glVertex2f", &t.Vertex2f);
    }
    *gl = ok ? t : PromptGlyphGl();
    return ok;
}

void PromptGlyphRenderer::Draw(const PromptGlyphGl& gl, const GlyphAtlas& atlas, const std::vector<PromptArtQuad>& quads,
                               int width, int height)
{
    if (quads.empty() || !gl.PushAttrib || !atlas.HasImage() || width <= 0 || height <= 0)
        return;
    // Everything below is undone by PopAttrib (enables, blend, texture binding and environment,
    // viewport, pixel store is client state: set back by hand) and the matrix pops.
    gl.PushAttrib(kAllAttribBits);
    if (!m_texture) {
        gl.GenTextures(1, &m_texture);
        gl.BindTexture(kTexture2D, m_texture);
        gl.TexParameteri(kTexture2D, kTexMinFilter, (int)kLinear);
        gl.TexParameteri(kTexture2D, kTexMagFilter, (int)kLinear);
        gl.TexParameteri(kTexture2D, kTexWrapS, (int)kClampToEdge);
        gl.TexParameteri(kTexture2D, kTexWrapT, (int)kClampToEdge);
        gl.PixelStorei(kUnpackAlignment, 4);   // rows of RGBA8 are always 4-aligned
        gl.TexImage2D(kTexture2D, 0, (int)kRgba, atlas.Width(), atlas.Height(), 0, kRgba, kUnsignedByte, atlas.rgba.data());
        gl.PixelStorei(kUnpackAlignment, 1);   // the game's setting (Display4BF480::Init)
    }
    gl.Viewport(0, 0, width, height);
    gl.MatrixMode(kProjection);
    gl.PushMatrix();
    gl.LoadIdentity();
    gl.Ortho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);
    gl.MatrixMode(kModelview);
    gl.PushMatrix();
    gl.LoadIdentity();
    for (unsigned cap : { kDepthTest, kCullFace, kAlphaTest, kLighting, kFog, kStencilTest, kScissorTest })
        gl.Disable(cap);
    gl.Enable(kTexture2D);
    gl.Enable(kBlend);
    gl.BlendFunc(kSrcAlpha, kOneMinusSrcAlpha);
    gl.BindTexture(kTexture2D, m_texture);
    gl.TexEnvf(kTextureEnv, kTextureEnvMode, (float)kModulate);
    gl.Color4ub(255, 255, 255, 255);
    gl.Begin(kQuads);
    for (const PromptArtQuad& q : quads) {
        gl.TexCoord2f(q.u0, q.v0);
        gl.Vertex2f(q.x0, q.y0);
        gl.TexCoord2f(q.u1, q.v0);
        gl.Vertex2f(q.x1, q.y0);
        gl.TexCoord2f(q.u1, q.v1);
        gl.Vertex2f(q.x1, q.y1);
        gl.TexCoord2f(q.u0, q.v1);
        gl.Vertex2f(q.x0, q.y1);
    }
    gl.End();
    gl.PopMatrix();   // modelview
    gl.MatrixMode(kProjection);
    gl.PopMatrix();
    gl.PopAttrib();   // also the matrix mode (transform bit) and the texture binding
}

} }
