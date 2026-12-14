// GLU replacement of the enhanced build: the five GLU functions the game imports from glu32.dll
// (gluPerspective, gluBuild2DMipmaps, gluNewQuadric, gluDeleteQuadric, gluSphere), with the
// math of the SGI GLU sample implementation (the code every GLU derives from: Windows' glu32
// "1.2.2.0 Microsoft Corporation", Mesa's libGLU, Apple's OpenGL.framework):
//   - gluPerspective: the cot(fovy / 2) matrix through glMultMatrixd (project.c; Apple's GLU goes
//     through glFrustum instead, which can differ in the last float bit and the sign of zeros);
//   - gluBuild2DMipmaps: nearest power of two (3 -> 4, 5 -> 4, 6 -> 8 ...), clamped to
//     GL_MAX_TEXTURE_SIZE; a non-power-of-two image is first box-filtered to that size
//     (scale_internal_ubyte); each next level is the 2x2 box average (a + b + c + d + 2) / 4 of
//     the previous one, a one-pixel-wide image averages pairs (a + b) / 2 (halveImage_ubyte,
//     halve1Dimage_ubyte); the caller's GL_UNPACK_ALIGNMENT / ROW_LENGTH / SKIP_* are honoured
//     and restored (mipmap.c, GL_UNSIGNED_BYTE: the only type the game passes). Kept quirk: the
//     first level GLU computes itself (level 1, or level 0 of a rescaled image) goes up tightly
//     packed under the caller's GL_UNPACK_ALIGNMENT, so its rows come out skewed when they are not a
//     multiple of it; later levels are padded. The game sets alignment 1 at start-up
//     (gs_big34.cpp), so this never shows there;
//   - gluSphere: GLU_FILL with smooth normals facing out, no texture coordinates (the quadric
//     state of gluNewQuadric; the game imports no gluQuadric* setter): triangle fans at the poles
//     and quad strips between, the same sin/cos caches and vertex order as quad.c.
// The functions draw through a table of GL entry points (GLFunctions) loaded from the platform's
// GL context, so this code needs no GL headers or libraries and tests can record the calls.
// gfx/GluApi.cpp exports them under the GLU names for the game (library pmr_enh_glu).
#pragma once

#include <cstdint>
#include <vector>

#if defined(_WIN32)
#define PMR_GL_APIENTRY __stdcall
#else
#define PMR_GL_APIENTRY
#endif

namespace pmr { namespace enh { namespace glu {

struct GLFunctions
{
    void (PMR_GL_APIENTRY* MultMatrixd)(const double* m) = nullptr;
    void (PMR_GL_APIENTRY* GetIntegerv)(unsigned pname, int* params) = nullptr;
    void (PMR_GL_APIENTRY* PixelStorei)(unsigned pname, int param) = nullptr;
    void (PMR_GL_APIENTRY* TexImage2D)(unsigned target, int level, int internalFormat, int width, int height, int border,
                                       unsigned format, unsigned type, const void* pixels) = nullptr;
    void (PMR_GL_APIENTRY* Begin)(unsigned mode) = nullptr;
    void (PMR_GL_APIENTRY* End)() = nullptr;
    void (PMR_GL_APIENTRY* Normal3f)(float x, float y, float z) = nullptr;
    void (PMR_GL_APIENTRY* Vertex3f)(float x, float y, float z) = nullptr;
};

// Fills `gl` through `getProc` (e.g. SDL_GL_GetProcAddress). False if an entry point is missing.
bool LoadGLFunctions(void* (*getProc)(const char* name), GLFunctions* gl);
// The table the exported GLU functions (gfx/GluApi.cpp) draw with; the SDL3 runtime loads it
// when it creates the GL context.
GLFunctions& ActiveGL();

// GLU error codes returned by Build2DMipmaps.
enum { GLU_INVALID_ENUM = 100900, GLU_INVALID_VALUE = 100901, GLU_OUT_OF_MEMORY = 100902 };

// ---- gluPerspective --------------------------------------------------------------------------
// The column-major matrix gluPerspective multiplies onto the current one. False (and no call) when
// zFar == zNear, sin(fovy / 2) == 0 or aspect == 0, as GLU.
bool PerspectiveMatrix(double fovy, double aspect, double zNear, double zFar, double m[16]);
void Perspective(const GLFunctions& gl, double fovy, double aspect, double zNear, double zFar);

// ---- gluBuild2DMipmaps -----------------------------------------------------------------------
int NearestPower(unsigned value);   // GLU's nearestPower
int ComputeLog(unsigned value);     // log2 of a power of two, -1 otherwise

// Pixel unpacking state of the source image (the GL_UNPACK_* values GLU reads).
struct Unpack
{
    int alignment = 4;
    int rowLength = 0;
    int skipRows = 0;
    int skipPixels = 0;
};

struct MipLevel
{
    int width = 0, height = 0;
    std::vector<uint8_t> pixels;   // tightly packed (alignment 1); level 0 of a power-of-two
                                   // image is the caller's data and is left empty here
};

// Components per pixel of an unsigned-byte `format` (GL_RGB 3, GL_RGBA 4, ...); 0 = not supported.
int ComponentsOf(unsigned format);
// The levels GLU uploads for a GL_UNSIGNED_BYTE image (level 0 at `width x height` rounded to
// powers of two and clamped to `maxSize`).
std::vector<MipLevel> BuildMipmapLevels(const uint8_t* data, int width, int height, int components,
                                        const Unpack& unpack, int maxSize);
int Build2DMipmaps(const GLFunctions& gl, unsigned target, int internalFormat, int width, int height, unsigned format,
                   unsigned type, const void* data);

// The two box filters (exposed for tests). `ysize` = bytes per source row.
void HalveImageUbyte(int components, int width, int height, const uint8_t* in, uint8_t* out, int ysize);
void ScaleImageUbyte(int components, int widthIn, int heightIn, const uint8_t* in, int widthOut, int heightOut,
                     uint8_t* out, int ysize);

// ---- quadrics, gluSphere ---------------------------------------------------------------------
struct Quadric
{
    int drawStyle = 100012;     // GLU_FILL
    int normals = 100000;       // GLU_SMOOTH
    int orientation = 100020;   // GLU_OUTSIDE
    bool textureCoords = false;
};
Quadric* NewQuadric();
void DeleteQuadric(Quadric* q);
void Sphere(const GLFunctions& gl, Quadric* q, double radius, int slices, int stacks);

} } }
