// Renderer core tests without a GPU: GL 1.x state semantics of the tracker, primitive assembly, GLU
// helpers, pipeline keys / uniforms, and the software reference on the reference scenes.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "gfx/FFPipeline.h"
#include "gfx/GlContext.h"
#include "gfx/GlMath.h"
#include "gfx/RefRaster.h"
#include "gfx/ShaderSource.h"
#include "gfx_scenes.h"

using namespace pmr::gfx;
namespace G = pmr::gfx::gl;

static int g_failed = 0, g_checks = 0;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        g_checks++;                                                                 \
        if (!(cond)) {                                                              \
            g_failed++;                                                             \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
        }                                                                           \
    } while (0)
#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((double)(a) - (double)(b)) <= (eps))

// Records what the tracker hands a backend.
struct Capture : IBackend {
    std::vector<FFState> states;
    std::vector<std::vector<Vertex>> draws;
    int clears = 0;
    void Clear(const ClearOp&) override { clears++; }
    void Draw(const FFState& s, const Vertex* v, uint32_t n) override
    {
        states.push_back(s);
        draws.emplace_back(v, v + n);
    }
};

static void TestColorMaterialPersists()
{
    Capture cap;
    GlContext gl(&cap);
    CHECK_NEAR(gl.Material().diffuse.x, 0.8f, 1e-6);   // GL default material
    gl.Color4ub(255, 0, 0, 255);
    gl.ColorMaterial(G::FRONT, G::AMBIENT_AND_DIFFUSE);
    gl.Enable(G::COLOR_MATERIAL);          // enabling copies the current colour at once
    CHECK_NEAR(gl.Material().diffuse.x, 1.0f, 1e-6);
    CHECK_NEAR(gl.Material().ambient.y, 0.0f, 1e-6);
    gl.Color4ub(255, 255, 255, 255);       // _Draw_Light 0x004C1B60: white while still enabled
    gl.Disable(G::COLOR_MATERIAL);
    gl.Color4ub(10, 20, 30, 255);          // no longer tracked
    CHECK_NEAR(gl.Material().ambient.x, 1.0f, 1e-6);
    CHECK_NEAR(gl.Material().diffuse.z, 1.0f, 1e-6);
    gl.Begin(G::TRIANGLES);
    gl.Vertex3f(0, 0, 0); gl.Vertex3f(1, 0, 0); gl.Vertex3f(0, 1, 0);
    gl.End();
    CHECK(cap.states.size() == 1 && cap.states[0].material.diffuse.y == 1.0f && !cap.states[0].colorMaterial);
}

static void TestLights()
{
    Capture cap;
    GlContext gl(&cap);
    const float t[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 5, 6, 7, 1};
    gl.LoadMatrixf(t);
    const float p[4] = {1, 2, 3, 1};
    gl.Lightfv(G::LIGHT0 + 2, G::POSITION, p);   // stored in eye space
    const float att[2] = {0.0f, 0.25f};
    gl.Lightfv(G::LIGHT0 + 2, G::LINEAR_ATTENUATION, att);   // only att[0] is read (as in 0x004C2B30)
    gl.Enable(G::LIGHT0 + 2);
    const FFState& s = gl.ResolveState(Prim::Triangles);
    CHECK_NEAR(s.lights[2].position.x, 6.0f, 1e-6);
    CHECK_NEAR(s.lights[2].position.z, 10.0f, 1e-6);
    CHECK(s.lights[2].k1 == 0.0f);
    CHECK(s.lights[2].enabled && !s.lights[0].enabled);
    CHECK(s.lights[0].diffuse.x == 1.0f && s.lights[1].diffuse.x == 0.0f);   // LIGHT0 defaults to white
    // glLightf takes the scalar parameters only (a vector one would read past the float).
    gl.Lightf(G::LIGHT0 + 2, G::QUADRATIC_ATTENUATION, 0.5f);
    CHECK(gl.GetError() == G::NO_ERROR);
    gl.Lightf(G::LIGHT0 + 2, G::POSITION, 1.0f);
    CHECK(gl.GetError() == G::INVALID_ENUM);
    CHECK(gl.ResolveState(Prim::Triangles).lights[2].k2 == 0.5f);
    CHECK_NEAR(gl.ResolveState(Prim::Triangles).lights[2].position.x, 6.0f, 1e-6);
}

// The embedded byte code (gfx/ShaderBlobs.inc) was compiled from the current shader text; after editing
// ShaderSource.cpp run the pmr_enh_ffgl_shaders target (SDL_shadercross) to regenerate it.
static void TestEmbeddedShaders()
{
    CHECK(EmbeddedShadersMatchSource());
    const ShaderSet* spirv = EmbeddedShaders(ShaderFormat::Spirv);
    const ShaderSet* dxil = EmbeddedShaders(ShaderFormat::Dxil);
    const ShaderSet* msl = EmbeddedShaders(ShaderFormat::Msl);
    CHECK(spirv != nullptr && dxil != nullptr && msl != nullptr && EmbeddedSpirv() == spirv);
    if (!spirv || !dxil || !msl)
        return;
    for (const ShaderCode* c : {&spirv->vs, &spirv->fs, &spirv->fsExact}) {
        uint32_t magic = 0;
        std::memcpy(&magic, c->code, 4);
        CHECK(c->size > 20 && c->size % 4 == 0 && magic == 0x07230203u && c->entry[0] != 0);
    }
    // DXIL container: "DXBC", then the 16-byte validator hash, which is zero when the container is unsigned
    // (Direct3D 12 refuses unsigned DXIL).
    for (const ShaderCode* c : {&dxil->vs, &dxil->fs, &dxil->fsExact}) {
        CHECK(c->size > 36 && std::memcmp(c->code, "DXBC", 4) == 0);
        bool signedHash = false;
        for (int i = 4; i < 20; i++)
            signedHash = signedHash || c->code[i] != 0;
        CHECK(signedHash);
    }
    const char* stages[3] = {"vertex ", "fragment ", "fragment "};
    const ShaderCode* m[3] = {&msl->vs, &msl->fs, &msl->fsExact};
    for (int i = 0; i < 3; i++) {
        const std::string text((const char*)m[i]->code, m[i]->size);
        CHECK(m[i]->code[m[i]->size] == 0 && text.find("#include <metal_stdlib>") == 0);
        CHECK(text.find(std::string(stages[i])) != std::string::npos &&
              text.find(std::string(" ") + m[i]->entry + "(") != std::string::npos);
    }
}

static void TestPrimitiveAssembly()
{
    Capture cap;
    GlContext gl(&cap);
    gl.Begin(G::QUADS);
    for (int i = 0; i < 4; i++)
        gl.Vertex3f((float)i, 0, 0);
    gl.End();
    CHECK(cap.draws.size() == 1 && cap.draws[0].size() == 6);
    const int quadOrder[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6 && cap.draws.size() == 1; i++)
        CHECK(cap.draws[0][i].pos[0] == (float)quadOrder[i]);
    gl.Begin(G::TRIANGLE_STRIP);
    for (int i = 0; i < 5; i++)
        gl.Vertex3f((float)i, 0, 0);
    gl.End();
    const int stripOrder[9] = {0, 1, 2, 2, 1, 3, 2, 3, 4};
    CHECK(cap.draws.size() == 2 && cap.draws[1].size() == 9);
    for (int i = 0; i < 9 && cap.draws.size() == 2; i++)
        CHECK(cap.draws[1][i].pos[0] == (float)stripOrder[i]);
    gl.Begin(G::LINE_LOOP);
    for (int i = 0; i < 3; i++)
        gl.Vertex3f((float)i, 0, 0);
    gl.End();
    CHECK(cap.states.back().prim == Prim::Lines && cap.draws.back().size() == 6);
    // a disabled colour array takes the current colour; ubyte arrays are taken as they are
    static const float pos[6] = {0, 0, 0, 1, 1, 1};
    gl.Color4ub(9, 8, 7, 6);
    gl.EnableClientState(G::VERTEX_ARRAY);
    gl.VertexPointer(3, G::FLOAT, 0, pos);
    gl.DrawArrays(G::LINES, 0, 2);
    CHECK(cap.draws.back()[1].color[0] == 9 && cap.draws.back()[1].color[3] == 6 && cap.draws.back()[1].pos[2] == 1);
    static const uint16_t idx[3] = {1, 0, 1};
    gl.DrawElements(G::POINTS, 3, G::UNSIGNED_SHORT, idx);
    CHECK(cap.draws.back().size() == 3 && cap.draws.back()[0].pos[0] == 1 && cap.draws.back()[1].pos[0] == 0);
}

static void TestTextures()
{
    Capture cap;
    GlContext gl(&cap);
    uint32_t t = 0;
    gl.GenTextures(1, &t);
    gl.BindTexture(G::TEXTURE_2D, t);
    std::vector<uint8_t> px(8 * 4 * 3, 100);
    gl.TexImage2D(G::TEXTURE_2D, 0, 3, 8, 4, 0, G::RGB, G::UNSIGNED_BYTE, px.data());
    const TextureObject* o = gl.Texture(t);
    CHECK(o && o->baseFormat == G::RGB && o->levels[0].rgba[3] == 255);
    CHECK(!o->Complete());   // default min filter NEAREST_MIPMAP_LINEAR and no mip levels: incomplete
    gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MIN_FILTER, (int)G::LINEAR);
    CHECK(o->Complete() && o->LevelCount() == 1);
    gl.TexParameteri(G::TEXTURE_2D, G::TEXTURE_MIN_FILTER, (int)G::LINEAR_MIPMAP_LINEAR);
    gl.Build2DMipmaps(G::TEXTURE_2D, 3, 8, 4, G::RGB, G::UNSIGNED_BYTE, px.data());
    CHECK(o->Complete() && o->LevelCount() == 4 && o->levels.size() == 4);
    CHECK(o->levels[3].width == 1 && o->levels[3].height == 1);
    gl.Enable(G::TEXTURE_2D);
    CHECK(gl.ResolveState(Prim::Triangles).texturing);
    // stored mip chains that stop early (TexHeader::m_mipCount < log2) are incomplete in GL 1.x
    uint32_t t2 = 0;
    gl.GenTextures(1, &t2);
    gl.BindTexture(G::TEXTURE_2D, t2);
    gl.TexImage2D(G::TEXTURE_2D, 0, 4, 4, 4, 0, G::RGBA, G::UNSIGNED_BYTE, px.data());
    gl.TexImage2D(G::TEXTURE_2D, 1, 4, 2, 2, 0, G::RGBA, G::UNSIGNED_BYTE, px.data());
    CHECK(!gl.Texture(t2)->Complete());
    CHECK(!gl.ResolveState(Prim::Triangles).texturing);
}

// GLU saves the unpack alignment with GetIntegerv and restores it with PixelStorei (gluBuild2DMipmaps).
static void TestUnpackAlignment()
{
    Capture cap;
    GlContext gl(&cap);
    int a = -1;
    gl.GetIntegerv(G::UNPACK_ALIGNMENT, &a);
    CHECK(a == 4);
    gl.PixelStorei(G::UNPACK_ALIGNMENT, 1);
    gl.GetIntegerv(G::UNPACK_ALIGNMENT, &a);
    CHECK(a == 1 && gl.GetError() == G::NO_ERROR);
    gl.PixelStorei(G::UNPACK_ALIGNMENT, 0);
    CHECK(gl.GetError() == G::INVALID_VALUE);
    gl.PixelStorei(G::UNPACK_ALIGNMENT, 3);
    CHECK(gl.GetError() == G::INVALID_VALUE);
    gl.GetIntegerv(G::UNPACK_ALIGNMENT, &a);
    CHECK(a == 1);
    // 3x2 RGB at alignment 4: rows are 9 bytes padded to 12
    gl.PixelStorei(G::UNPACK_ALIGNMENT, 4);
    uint32_t t = 0;
    gl.GenTextures(1, &t);
    gl.BindTexture(G::TEXTURE_2D, t);
    std::vector<uint8_t> px(12 * 2, 0);
    px[12] = 200;   // second row, first texel, red
    gl.TexImage2D(G::TEXTURE_2D, 0, 3, 3, 2, 0, G::RGB, G::UNSIGNED_BYTE, px.data());
    const TextureObject* o = gl.Texture(t);
    CHECK(o && o->levels[0].rgba[3 * 4] == 200 && o->levels[0].rgba[0] == 0);
}

static void TestMipRounding()
{
    // One 2x2 block -> 1 texel. The two GLU generations round differently (gfx/README.md 2.4).
    std::vector<uint8_t> a = {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    int w, h;
    CHECK(HalveRGBA(a, 2, 2, &w, &h, MipRounding::Glu13Byte)[0] == 1);
    CHECK(HalveRGBA(a, 2, 2, &w, &h, MipRounding::Glu12Ushort)[0] == 0);
    std::vector<uint8_t> b = {255, 0, 0, 0, 254, 0, 0, 0, 254, 0, 0, 0, 254, 0, 0, 0};
    CHECK(HalveRGBA(b, 2, 2, &w, &h, MipRounding::Glu13Byte)[0] == 254);
    CHECK(HalveRGBA(b, 2, 2, &w, &h, MipRounding::Glu12Ushort)[0] == 255);
    std::vector<uint8_t> c = {10, 0, 0, 0, 13, 0, 0, 0};   // 2x1
    CHECK(HalveRGBA(c, 2, 1, &w, &h, MipRounding::Glu13Byte)[0] == 11 && w == 1 && h == 1);
}

static void TestMatrices()
{
    double m[16];
    CHECK(PerspectiveMatrix(m, 90.0, 2.0, 1.0, 3.0));
    CHECK_NEAR(m[0], 0.5, 1e-12);
    CHECK_NEAR(m[5], 1.0, 1e-12);
    CHECK_NEAR(m[10], -2.0, 1e-12);
    CHECK_NEAR(m[14], -3.0, 1e-12);
    CHECK(m[11] == -1.0 && m[15] == 0.0);
    // game projection (z row negated): z_eye = near maps to NDC -1, far to +1
    Capture cap;
    GlContext gl(&cap);
    gfxtest::GameProjection(gl, 60.0, 1.0, 1.0, 100.0);
    const float* p = gl.CurrentMatrix(G::PROJECTION);
    const float nearPt[4] = {0, 0, 1, 1}, farPt[4] = {0, 0, 100, 1};
    float a[4], b[4];
    MatTransform(a, p, nearPt);
    MatTransform(b, p, farPt);
    CHECK_NEAR(a[2] / a[3], -1.0, 1e-5);
    CHECK_NEAR(b[2] / b[3], 1.0, 1e-5);
    float nm[9];
    const float sc[16] = {2, 0, 0, 0, 0, 4, 0, 0, 0, 0, 8, 0, 1, 2, 3, 1};
    NormalMatrix(nm, sc);
    CHECK_NEAR(nm[0], 0.5, 1e-7);
    CHECK_NEAR(nm[4], 0.25, 1e-7);
    CHECK_NEAR(nm[8], 0.125, 1e-7);
}

static void TestPipelineKeys()
{
    Capture cap;
    GlContext gl(&cap);
    PipelineOptions o;
    FFState s = gl.ResolveState(Prim::Triangles);
    s.depthFunc = G::GREATER;   // ignored: depth test off
    s.blendSrc = G::SRC_ALPHA;  // ignored: blend off
    FFState s2 = gl.ResolveState(Prim::Triangles);
    CHECK(MakePipelineKey(s, o) == MakePipelineKey(s2, o));
    CHECK(MakePipelineKey(s, o).Hash() == MakePipelineKey(s2, o).Hash());
    s.blend = true;
    CHECK(!(MakePipelineKey(s, o) == MakePipelineKey(s2, o)));
    const PipelineKey k = MakePipelineKey(s, o);
    CHECK(k.blendSrc == BF_SRC_ALPHA && k.blendDst == BF_ZERO);
    s.depthTest = true;
    s.depthFunc = G::LEQUAL;
    s.depthMask = false;
    s.polygonOffset = true;
    s.offsetFactor = -1;
    s.offsetUnits = -1;
    PipelineKey kd = MakePipelineKey(s, o);
    CHECK(kd.depthTest && !kd.depthWrite && kd.depthFunc == 3 && kd.depthBias && kd.biasConstant == -1.0f);
    o.exactDepth = true;
    kd = MakePipelineKey(s, o);
    CHECK(!kd.depthBias && kd.exactDepth);   // the offset moves into the fragment shader
    VSUniforms vs;
    FSUniforms fs;
    MakeUniforms(s, o, &vs, &fs);
    CHECK(fs.depth[0] == 1.0f && fs.depth[1] == -1.0f);
    s.cullFace = true;
    s.cullFaceMode = G::FRONT_AND_BACK;
    CHECK(MakePipelineKey(s, o).cull == 3);
}

// The reference itself on the scenes: what the GPU comparison relies on.
static std::vector<uint8_t> RenderRef(void (*scene)(GlContext&))
{
    RefRaster ref(gfxtest::kW, gfxtest::kH);
    GlContext gl(&ref);
    scene(gl);
    return ref.ColorTopDown();
}

static void TestReferenceScenes()
{
    using namespace gfxtest;
    // Coplanar decal with polygon offset: every decal pixel wins against the base plane.
    const auto decalAlone = RenderRef([](GlContext& gl) { SceneCoplanar(gl, 2); });
    const auto decalOnBase = RenderRef([](GlContext& gl) { SceneCoplanar(gl, 3); });
    const int red = CountColor(decalAlone, 230, 30, 30, 0);
    CHECK(red > 300);
    CHECK(CountColor(decalOnBase, 230, 30, 30, 0) == red);
    // Without the offset the decal would lose everywhere (GL_LESS on equal depth): the test can see z-fighting.
    const auto envBase = RenderRef([](GlContext& gl) { SceneCoplanar(gl, 4); });
    const auto envBoth = RenderRef([](GlContext& gl) { SceneCoplanar(gl, 12); });
    int strip = 0, added = 0;
    for (size_t i = 0; i < envBase.size(); i += 4)
        if (envBase[i + 2] == 160 || (envBase[i] != 0 || envBase[i + 1] != 0 || envBase[i + 2] != 0)) {
            strip++;
            if (envBoth[i + 2] >= envBase[i + 2] + 10)
                added++;
        }
    CHECK(strip > 500 && added == strip);   // the LEQUAL second pass lands on every pixel of the first
    // Alpha HUD: the alpha-tested quad keeps texels with alpha > 0.7 only.
    const auto hud = RenderRef(SceneAlphaHud);
    CHECK(hud[(28 * kW + 60) * 4 + 0] >= 216 && hud[(28 * kW + 60) * 4 + 0] <= 220);   // texels 13 / 14, row 5
    CHECK(hud[(10 * kW + 66) * 4 + 0] == 26);                                   // texel (14, 0): alpha 20, a hole
    CHECK(hud[(10 * kW + 9) * 4 + 0] == 26 && hud[(10 * kW + 9) * 4 + 2] == 31);   // texel (0, 0): alpha 0
    // Stencil shadow: some pixels darkened by the 0x40 black quad, the clear colour elsewhere.
    const auto sh = RenderRef(SceneStencilShadow);
    const int ground = CountColor(sh, 90, 170, 90, 0);
    const int shadowed = CountColor(sh, 67, 128, 67, 1);
    CHECK(ground > 1000 && shadowed > 50);
    // Fogged lit scene: the culled triangle leaves the clear colour, the lit ones are not uniform.
    const auto lit = RenderRef(SceneFoggedLit);
    CHECK(CountColor(lit, 89, 115, 153, 0) > 2000);
    std::printf("reference: decal %d px, env strip %d px, shadow %d px\n", red, strip, shadowed);
}

int main()
{
    TestColorMaterialPersists();
    TestLights();
    TestPrimitiveAssembly();
    TestTextures();
    TestUnpackAlignment();
    TestMipRounding();
    TestMatrices();
    TestPipelineKeys();
    TestReferenceScenes();
    TestEmbeddedShaders();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
