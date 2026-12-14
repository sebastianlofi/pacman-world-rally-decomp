// GL 1.x state tracker and command recorder: the OpenGL subset PMR.exe calls (67 opengl32 + 5 glu32
// entry points and the NV_vertex_program procs it fetches with wglGetProcAddress), with OpenGL 1.x
// semantics, turned into FFState snapshots + object-space vertex lists for an IBackend.
//
// What it does the way GL does (and the game relies on):
//   - state is sticky and global (texture environment, current colour, material),
//   - GL_COLOR_MATERIAL copies the current colour into the material while enabled, and the material keeps
//     the last value after it is disabled (ShaderManager_GL::_Draw_Light 0x004C1B60 depends on this),
//   - light positions / spot directions are transformed by the modelview at glLight time,
//   - texture filter / wrap are per texture object; texture env is per unit; incomplete textures
//     disable texturing for the draw,
//   - disabled client arrays take the current attribute,
//   - quads, strips and fans become triangle lists in GL's vertex order (quad = (0,1,2), (0,2,3)),
//   - glPushAttrib / glPopAttrib save and restore the server state groups it tracks (the game itself never
//     calls them; our overlays drawn before the frame is presented do: gfx/PromptGlyphDraw.h).
// See gfx/README.md for the inventory of calls and where each one comes from in the decomp.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "gfx/FFState.h"
#include "gfx/GlMath.h"

namespace pmr::gfx {

class GlContext {
public:
    explicit GlContext(IBackend* backend);
    ~GlContext();
    GlContext(const GlContext&) = delete;
    GlContext& operator=(const GlContext&) = delete;

    void SetBackend(IBackend* backend) { backend_ = backend; }
    void SetMipRounding(MipRounding r) { mipRounding_ = r; }
    // Strings glGetString returns (the caps probe 0x004B8200 parses the extension list).
    void SetStrings(std::string vendor, std::string renderer, std::string version, std::string extensions);

    // ---- capabilities and per-fragment state
    void Enable(gl::Enum cap);
    void Disable(gl::Enum cap);
    bool IsEnabled(gl::Enum cap) const;
    void BlendFunc(gl::Enum src, gl::Enum dst);
    void DepthFunc(gl::Enum func);
    void DepthMask(bool flag);
    void ColorMask(bool r, bool g, bool b, bool a);
    void AlphaFunc(gl::Enum func, float ref);
    void StencilFunc(gl::Enum func, int ref, uint32_t mask);
    void StencilOp(gl::Enum fail, gl::Enum zfail, gl::Enum zpass);
    void StencilMask(uint32_t mask);
    void CullFace(gl::Enum mode);
    void FrontFace(gl::Enum mode);
    void PolygonMode(gl::Enum face, gl::Enum mode);
    void PolygonOffset(float factor, float units);
    void ShadeModel(gl::Enum mode);
    void Hint(gl::Enum target, gl::Enum mode);
    void PixelStorei(gl::Enum pname, int param);
    // The attribute stack (16 deep, GL's minimum): the groups of `mask` it tracks are restored by PopAttrib -
    // current colour / texcoord / normal, enables, colour buffer (blend, alpha test, colour mask, clear colour),
    // depth and stencil state, lighting and material, fog, polygon state, viewport, scissor, the matrix mode and
    // the texture binding / environment / texgen. Matrices are not attribute state (glPushMatrix).
    void PushAttrib(uint32_t mask);
    void PopAttrib();

    // ---- fog, lighting, material
    void Fogi(gl::Enum pname, int param);
    void Fogf(gl::Enum pname, float param);
    void Fogfv(gl::Enum pname, const float* params);
    void Lightf(gl::Enum light, gl::Enum pname, float param);
    void Lightfv(gl::Enum light, gl::Enum pname, const float* params);
    void LightModelfv(gl::Enum pname, const float* params);
    void Materialfv(gl::Enum face, gl::Enum pname, const float* params);
    void ColorMaterial(gl::Enum face, gl::Enum mode);

    // ---- texturing
    void GenTextures(int n, uint32_t* names);
    void DeleteTextures(int n, const uint32_t* names);
    void BindTexture(gl::Enum target, uint32_t name);
    void TexParameteri(gl::Enum target, gl::Enum pname, int param);
    void TexImage2D(gl::Enum target, int level, int internalFormat, int width, int height, int border,
                    gl::Enum format, gl::Enum type, const void* pixels);
    void TexEnvf(gl::Enum target, gl::Enum pname, float param);
    void TexEnvfv(gl::Enum target, gl::Enum pname, const float* params);
    void TexGeni(gl::Enum coord, gl::Enum pname, int param);
    void TexGenfv(gl::Enum coord, gl::Enum pname, const float* params);

    // ---- matrices
    void MatrixMode(gl::Enum mode);
    void LoadIdentity();
    void LoadMatrixf(const float* m);
    void MultMatrixf(const float* m);
    void MultMatrixd(const double* m);
    void PushMatrix();
    void PopMatrix();
    void Ortho(double l, double r, double b, double t, double n, double f);
    void Frustum(double l, double r, double b, double t, double n, double f);   // (gluPerspective's call)
    void GetFloatv(gl::Enum pname, float* out) const;
    void GetIntegerv(gl::Enum pname, int* out) const;
    const char* GetString(gl::Enum name) const;
    gl::Enum GetError();

    // ---- framebuffer
    void Viewport(int x, int y, int w, int h);
    void Scissor(int x, int y, int w, int h);
    void ClearColor(float r, float g, float b, float a);
    void ClearDepth(double d);
    void ClearStencil(int s);
    void Clear(uint32_t mask);

    // ---- immediate mode
    void Begin(gl::Enum mode);
    void End();
    void Vertex4f(float x, float y, float z, float w);
    void Vertex2f(float x, float y) { Vertex4f(x, y, 0, 1); }
    void Vertex2i(int x, int y) { Vertex4f((float)x, (float)y, 0, 1); }
    void Vertex3f(float x, float y, float z) { Vertex4f(x, y, z, 1); }
    void Vertex3i(int x, int y, int z) { Vertex4f((float)x, (float)y, (float)z, 1); }
    void Vertex2fv(const float* v) { Vertex4f(v[0], v[1], 0, 1); }
    void Vertex3fv(const float* v) { Vertex4f(v[0], v[1], v[2], 1); }
    void Color4ub(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
    void Color4ubv(const uint8_t* c) { Color4ub(c[0], c[1], c[2], c[3]); }
    void Color3ubv(const uint8_t* c) { Color4ub(c[0], c[1], c[2], 255); }
    void Color4f(float r, float g, float b, float a);
    void TexCoord4f(float s, float t, float r, float q);
    void TexCoord2f(float s, float t) { TexCoord4f(s, t, 0, 1); }
    void TexCoord2fv(const float* v) { TexCoord4f(v[0], v[1], 0, 1); }
    void Normal3f(float x, float y, float z);

    // ---- vertex arrays
    void EnableClientState(gl::Enum array);
    void DisableClientState(gl::Enum array);
    void VertexPointer(int size, gl::Enum type, int stride, const void* p);
    void ColorPointer(int size, gl::Enum type, int stride, const void* p);
    void TexCoordPointer(int size, gl::Enum type, int stride, const void* p);
    void NormalPointer(gl::Enum type, int stride, const void* p);
    void DrawArrays(gl::Enum mode, int first, int count);
    void DrawElements(gl::Enum mode, int count, gl::Enum type, const void* indices);

    // ---- NV_vertex_program (the shadow-volume program only)
    void GenProgramsNV(int n, uint32_t* ids);
    void LoadProgramNV(gl::Enum target, uint32_t id, int len, const uint8_t* program);
    void BindProgramNV(gl::Enum target, uint32_t id);
    void ProgramParameter4fNV(gl::Enum target, uint32_t index, float x, float y, float z, float w);
    void TrackMatrixNV(gl::Enum target, uint32_t address, gl::Enum matrix, gl::Enum transform);
    void VertexAttribPointerNV(uint32_t index, int size, gl::Enum type, int stride, const void* p);

    // ---- GLU (the game build links the shared GLU replacement gfx/Glu.h, which draws through the shim's
    //      gl* functions; these are the same algorithms for direct use and the tests)
    void Perspective(double fovy, double aspect, double zNear, double zFar);
    int Build2DMipmaps(gl::Enum target, int components, int width, int height, gl::Enum format, gl::Enum type,
                       const void* data);
    void Sphere(double radius, int slices, int stacks);   // gluSphere, GLU_FILL / GLU_SMOOTH / no texture

    // ---- inspection (tests, debugging)
    const MaterialState& Material() const { return material_; }
    const float* CurrentMatrix(gl::Enum mode) const;
    const TextureObject* Texture(uint32_t name) const;
    uint32_t BoundTexture() const { return boundTexture_; }
    gl::Enum MatrixModeNow() const { return matrixMode_; }
    const FFState& TrackedState() const { return s_; }   // as last set (draw-time fields resolved by ResolveState)
    size_t AttribDepth() const { return attribStack_.size(); }
    const float* CurrentColor() const { return curColor_; }
    // The state a draw issued now would use (texture completeness and program resolved).
    const FFState& ResolveState(Prim prim);
    uint64_t DrawCount() const { return drawCount_; }
    // Programs the shim knows: 1 = the shadow-volume extrusion program of ShaderManager_GL_NV.
    static int ClassifyProgramNV(const uint8_t* text, int len);
    // Tests: give a program id a known kind without its text (the text is game code, not in this folder).
    void DefineProgramNV(uint32_t id, int kind) { programs_[id] = kind; }

private:
    struct ArrayPtr {
        bool enabled = false;
        int size = 4;
        gl::Enum type = gl::FLOAT;
        int stride = 0;
        const void* ptr = nullptr;
    };
    void Error(gl::Enum e);
    float* Top(gl::Enum mode);
    void MatrixChanged();
    void ApplyColorMaterial();
    void FetchArrayVertex(int index, Vertex* out) const;
    void EmitPrimitives(gl::Enum mode, const std::vector<Vertex>& in);
    void Submit(Prim prim, const std::vector<Vertex>& v);
    TextureObject* BoundObject();

    // One glPushAttrib: the mask and everything the tracked groups hold.
    struct AttribSnapshot {
        uint32_t mask = 0;
        FFState s;
        bool texture2D = false, lightEnabled[8] = {}, polygonOffsetFill = false, polygonOffsetLine = false,
             polygonOffsetPoint = false, texGenS = false, texGenT = false, vertexProgramEnabled = false;
        gl::Enum texGenModeS = 0, texGenModeT = 0, matrixMode = 0;
        Vec4 objPlaneS, objPlaneT, eyePlaneS, eyePlaneT, clearColor;
        MaterialState material;
        float curColor[4] = {}, curTex[4] = {}, curNormal[3] = {};
        uint8_t curColorUb[4] = {};
        double clearDepth = 1.0;
        int clearStencil = 0;
        uint32_t boundTexture = 0;
    };
    std::vector<AttribSnapshot> attribStack_;

    IBackend* backend_;
    MipRounding mipRounding_ = MipRounding::Glu13Byte;
    gl::Enum error_ = gl::NO_ERROR;
    std::string strings_[4];

    FFState s_;                 // the trackable part, kept current
    bool texture2D_ = false;
    bool lightEnabled_[8] = {};
    bool polygonOffsetFill_ = false, polygonOffsetLine_ = false, polygonOffsetPoint_ = false;
    bool texGenS_ = false, texGenT_ = false;
    gl::Enum texGenModeS_ = gl::EYE_LINEAR, texGenModeT_ = gl::EYE_LINEAR;
    Vec4 objPlaneS_{1, 0, 0, 0}, objPlaneT_{0, 1, 0, 0}, eyePlaneS_{1, 0, 0, 0}, eyePlaneT_{0, 1, 0, 0};
    bool vertexProgramEnabled_ = false;
    MaterialState material_;

    gl::Enum matrixMode_ = gl::MODELVIEW;
    std::vector<std::vector<float>> stacks_[3];   // modelview, projection, texture; each entry 16 floats

    float curColor_[4] = {1, 1, 1, 1};
    uint8_t curColorUb_[4] = {255, 255, 255, 255};
    float curTex_[4] = {0, 0, 0, 1};
    float curNormal_[3] = {0, 0, 1};

    double clearDepth_ = 1.0;
    Vec4 clearColor_;
    int clearStencil_ = 0;
    int unpackAlignment_ = 4;

    gl::Enum beginMode_ = 0xFFFF;   // 0xFFFF = outside Begin/End
    std::vector<Vertex> immediate_;
    std::vector<Vertex> scratch_;

    ArrayPtr vertexArray_, colorArray_, texArray_, normalArray_, attrib_[2];

    std::map<uint32_t, std::unique_ptr<TextureObject>> textures_;
    uint32_t boundTexture_ = 0;
    uint32_t nextTextureName_ = 1;

    std::map<uint32_t, int> programs_;   // id -> kind
    uint32_t boundProgram_ = 0;
    uint32_t nextProgram_ = 1;
    Vec4 programParams_[96];

    uint64_t drawCount_ = 0;
};

}  // namespace pmr::gfx
