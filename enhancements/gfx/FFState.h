// The fixed-function state a draw needs, as the GL 1.x tracker (GlContext) resolves it at draw time,
// plus the vertex format and the backend interface. Two backends consume it:
//   - GpuBackend (sdlgpu/): SDL_GPU pipelines + the fixed-function-equivalent shaders,
//   - RefRaster: a software implementation of the GL 1.x pipeline math (the test oracle).
// Everything here is plain data: no SDL, no GL headers.
#pragma once

#include <cstdint>
#include <vector>

#include "gfx/GlEnums.h"

namespace pmr::gfx {

struct Vec4 {
    float x = 0, y = 0, z = 0, w = 0;
};

// One vertex as the recorder hands it to a backend: object-space attributes, current values filled in
// where the game did not supply an array (GL semantics). 48 bytes, the GPU vertex buffer layout.
struct Vertex {
    float pos[4];       // object-space position (w = 1 unless glVertex4 / size-4 arrays)
    float tex[4];       // s, t, r, q before texgen / texture matrix
    float normal[3];
    uint8_t color[4];   // RGBA8 (glColor4ub, colour arrays); float colours are converted like GL does
};
static_assert(sizeof(Vertex) == 48, "Vertex must stay 48 bytes (GPU vertex layout)");

enum class Prim : uint8_t { Points, Lines, Triangles };

struct LightState {
    bool enabled = false;
    Vec4 ambient{0, 0, 0, 1};
    Vec4 diffuse{0, 0, 0, 1};
    Vec4 specular{0, 0, 0, 1};
    Vec4 position{0, 0, 1, 0};      // eye space (transformed by the modelview at glLight time)
    Vec4 spotDirection{0, 0, -1, 0};  // eye space, xyz
    float spotExponent = 0;
    float spotCutoff = 180;         // degrees; 180 = no spot
    float k0 = 1, k1 = 0, k2 = 0;   // attenuation
};

struct MaterialState {
    Vec4 ambient{0.2f, 0.2f, 0.2f, 1};
    Vec4 diffuse{0.8f, 0.8f, 0.8f, 1};
    Vec4 specular{0, 0, 0, 1};
    Vec4 emission{0, 0, 0, 1};
    float shininess = 0;
};

// One texture level, always stored as RGBA8 (GL's internal conversion of RGB / RGBA ubyte uploads).
struct TextureLevel {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
};

// A texture object: levels + its own sampling parameters (GL 1.x keeps filter and wrap per object).
struct TextureObject {
    uint32_t name = 0;
    gl::Enum baseFormat = 0;        // gl::RGB or gl::RGBA (of level 0)
    std::vector<TextureLevel> levels;
    gl::Enum minFilter = gl::NEAREST_MIPMAP_LINEAR;   // GL default
    gl::Enum magFilter = gl::LINEAR;
    gl::Enum wrapS = gl::REPEAT, wrapT = gl::REPEAT;
    uint64_t generation = 0;        // bumped on every image change (backends re-upload)
    bool MipmapFilter() const { return minFilter != gl::NEAREST && minFilter != gl::LINEAR; }
    // GL 1.x completeness: level 0 present; with a mipmap filter every level down to 1x1 present with the
    // halved size and the same base format. An incomplete texture disables texturing for the draw.
    bool Complete() const;
    int LevelCount() const;         // levels a backend uploads (1 without a mipmap filter)
};

// The full fixed-function state of a draw. The tracker resolves everything the backends need here
// (eye-space light positions, the normal matrix, texture completeness, the effective vertex program).
struct FFState {
    // Transform
    float modelview[16];            // column-major, as GL
    float projection[16];
    float texture[16];
    float normalMatrix[9];          // inverse transpose of the modelview's upper 3x3, column-major
    float mvpRows[16];              // rows of projection * modelview (NV_vertex_program tracked matrix c[4..7])
    bool normalize = false;         // GL_NORMALIZE (the game never enables it)

    // Lighting (per vertex)
    bool lighting = false;
    LightState lights[8];
    Vec4 lightModelAmbient{0.2f, 0.2f, 0.2f, 1};
    bool localViewer = false;
    MaterialState material;
    bool colorMaterial = false;
    gl::Enum colorMaterialMode = gl::AMBIENT_AND_DIFFUSE;

    // Texturing (one unit: the game never calls glActiveTextureARB)
    bool texturing = false;         // GL_TEXTURE_2D enabled and the bound texture complete
    const TextureObject* tex = nullptr;
    gl::Enum texEnvMode = gl::MODULATE;
    Vec4 texEnvColor{0, 0, 0, 0};
    gl::Enum texGenModeS = 0, texGenModeT = 0;   // 0 = off, else EYE_LINEAR / OBJECT_LINEAR / SPHERE_MAP
    Vec4 texGenPlaneS{1, 0, 0, 0}, texGenPlaneT{0, 1, 0, 0};   // object plane or eye plane (eye: already
                                                               // multiplied by the inverse modelview)

    // Fog
    bool fog = false;
    gl::Enum fogMode = gl::EXP;     // GL default
    float fogDensity = 1, fogStart = 0, fogEnd = 1;
    Vec4 fogColor{0, 0, 0, 0};

    // Per-fragment operations
    bool alphaTest = false;
    gl::Enum alphaFunc = gl::ALWAYS;
    float alphaRef = 0;
    bool blend = false;
    gl::Enum blendSrc = gl::ONE, blendDst = gl::ZERO;
    bool depthTest = false;
    gl::Enum depthFunc = gl::LESS;
    bool depthMask = true;
    bool stencilTest = false;
    gl::Enum stencilFunc = gl::ALWAYS;
    int stencilRef = 0;
    uint32_t stencilValueMask = 0xFFFFFFFFu, stencilWriteMask = 0xFFFFFFFFu;
    gl::Enum stencilFail = gl::KEEP, stencilZFail = gl::KEEP, stencilZPass = gl::KEEP;
    bool colorMask[4] = {true, true, true, true};

    // Rasterisation
    Prim prim = Prim::Triangles;
    bool cullFace = false;
    gl::Enum cullFaceMode = gl::BACK;
    gl::Enum frontFace = gl::CCW;
    gl::Enum polygonMode = gl::FILL;    // front-and-back (the game only sets FRONT_AND_BACK)
    bool polygonOffset = false;         // the offset enable that matches the primitive / polygon mode
    float offsetFactor = 0, offsetUnits = 0;
    int viewport[4] = {0, 0, 0, 0};     // GL window coordinates (origin bottom-left)
    bool scissorTest = false;
    int scissor[4] = {0, 0, 0, 0};
    gl::Enum shadeModel = gl::SMOOTH;

    // NV_vertex_program: 0 = fixed function; 1 = the game's shadow-volume extrusion program
    // (ShaderManager_GL_NV::_InitShadowShader 0x004C2540), recognised by its text.
    int vertexProgram = 0;
    Vec4 programParam30, programParam31;   // c[30] light position (object space), c[31] (extrude, threshold)
};

// What glClear asks for, with the state glClear honours (masks, scissor).
struct ClearOp {
    uint32_t mask = 0;              // gl::COLOR_BUFFER_BIT | DEPTH_BUFFER_BIT | STENCIL_BUFFER_BIT
    Vec4 color;
    double depth = 1.0;
    int stencil = 0;
    bool colorMask[4] = {true, true, true, true};
    bool depthMask = true;
    uint32_t stencilWriteMask = 0xFFFFFFFFu;
    bool scissorTest = false;
    int scissor[4] = {0, 0, 0, 0};
};

// A backend draws what the tracker records. Vertices are object space; the backend does the transform
// (that is the point: the GPU backend in shaders, the reference on the CPU per the GL spec).
class IBackend {
public:
    virtual ~IBackend() = default;
    virtual void Clear(const ClearOp& op) = 0;
    // Triangles: count is a multiple of 3, lines of 2. The state stays valid until the call returns.
    virtual void Draw(const FFState& s, const Vertex* v, uint32_t count) = 0;
    // A texture object is about to change or be deleted (a backend that defers draws flushes them
    // if they read it).
    virtual void TextureChanging(const TextureObject& t) { (void)t; }
    virtual void TextureDeleted(uint32_t name) { (void)name; }
};

}  // namespace pmr::gfx
