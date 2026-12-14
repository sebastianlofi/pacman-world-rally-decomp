// Draws the queued prompt glyph images (game/PromptArt.h) over the finished frame, right before it
// is presented (hooks::Present). Through a table of GL 1.x entry points loaded from the platform's
// context (like gfx/Glu.h), so this needs no GL headers and tests can record the calls.
//
// The game keeps its own copy of the GL state (RenderStateCache), so every state touched here is
// restored: glPushAttrib(GL_ALL_ATTRIB_BITS) / glPopAttrib and the projection / modelview stacks.
// Pixel store is client state (not in GL_ALL_ATTRIB_BITS): an upload sets GL_UNPACK_ALIGNMENT back to 1
// by hand, the game's only value (Display4BF480::Init; GLU's gluBuild2DMipmaps restores its own).
// Without glPushAttrib the table does not load and the prompts fall back to text labels
// (PromptArt::SetDrawerReady(false)). The native builds' opengl32 shim (gfx/glshim) has it since
// There the images go through GlContext into the GPU backend, like "Keep these settings?".
#pragma once

#include "game/PromptArt.h"
#include "gfx/Glu.h"   // PMR_GL_APIENTRY

#include <vector>

namespace pmr { namespace enh {

struct PromptGlyphGl
{
    void (PMR_GL_APIENTRY* PushAttrib)(unsigned mask) = nullptr;
    void (PMR_GL_APIENTRY* PopAttrib)() = nullptr;
    void (PMR_GL_APIENTRY* MatrixMode)(unsigned mode) = nullptr;
    void (PMR_GL_APIENTRY* PushMatrix)() = nullptr;
    void (PMR_GL_APIENTRY* PopMatrix)() = nullptr;
    void (PMR_GL_APIENTRY* LoadIdentity)() = nullptr;
    void (PMR_GL_APIENTRY* Ortho)(double l, double r, double b, double t, double n, double f) = nullptr;
    void (PMR_GL_APIENTRY* Viewport)(int x, int y, int w, int h) = nullptr;
    void (PMR_GL_APIENTRY* Enable)(unsigned cap) = nullptr;
    void (PMR_GL_APIENTRY* Disable)(unsigned cap) = nullptr;
    void (PMR_GL_APIENTRY* BlendFunc)(unsigned src, unsigned dst) = nullptr;
    void (PMR_GL_APIENTRY* GenTextures)(int n, unsigned* names) = nullptr;
    void (PMR_GL_APIENTRY* BindTexture)(unsigned target, unsigned name) = nullptr;
    void (PMR_GL_APIENTRY* TexParameteri)(unsigned target, unsigned pname, int param) = nullptr;
    void (PMR_GL_APIENTRY* TexEnvf)(unsigned target, unsigned pname, float param) = nullptr;
    void (PMR_GL_APIENTRY* PixelStorei)(unsigned pname, int param) = nullptr;
    void (PMR_GL_APIENTRY* TexImage2D)(unsigned target, int level, int internalFormat, int width, int height, int border,
                                       unsigned format, unsigned type, const void* pixels) = nullptr;
    void (PMR_GL_APIENTRY* Begin)(unsigned mode) = nullptr;
    void (PMR_GL_APIENTRY* End)() = nullptr;
    void (PMR_GL_APIENTRY* Color4ub)(unsigned char r, unsigned char g, unsigned char b, unsigned char a) = nullptr;
    void (PMR_GL_APIENTRY* TexCoord2f)(float s, float t) = nullptr;
    void (PMR_GL_APIENTRY* Vertex2f)(float x, float y) = nullptr;
};

// Fills `gl` through `getProc` (SDL_GL_GetProcAddress). False if an entry point is missing.
bool LoadPromptGlyphGl(void* (*getProc)(const char* name), PromptGlyphGl* gl);

class PromptGlyphRenderer
{
public:
    // Uploads the atlas once (a texture of its own, linear filtering), then draws `quads` as
    // alpha-blended textured quads in drawable pixels (width x height, origin top-left).
    void Draw(const PromptGlyphGl& gl, const GlyphAtlas& atlas, const std::vector<PromptArtQuad>& quads, int width, int height);
    // The GL context went away (window re-created): upload again next time.
    void Reset() { m_texture = 0; }
    unsigned Texture() const { return m_texture; }

private:
    unsigned m_texture = 0;
};

} }
