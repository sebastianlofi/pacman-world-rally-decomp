// The SDL_GPU backend against the software GL 1.x reference: each reference scene is rendered both ways
// headless and compared pixel by pixel; the z-fighting checks run on the GPU output as well. One scene is
// also driven through the C shim (glBegin / glVertex2f ...), the way the game's code calls it.
// Exit code 77 (ctest SKIP_RETURN_CODE) when no GPU device can run this build's shaders.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "gfx/GlContext.h"
#include "gfx/RefRaster.h"
#include "gfx/glshim/GlShim.h"
#include "gfx/sdlgpu/GpuBackend.h"
#include "gfx_scenes.h"

using namespace pmr::gfx;
namespace G = pmr::gfx::gl;

extern "C" {
PMR_GLAPI void glBegin(unsigned int);
PMR_GLAPI void glEnd();
PMR_GLAPI void glColor4ubv(const unsigned char*);
PMR_GLAPI void glTexCoord2fv(const float*);
PMR_GLAPI void glVertex2f(float, float);
PMR_GLAPI void glEnable(unsigned int);
PMR_GLAPI void glDisable(unsigned int);
PMR_GLAPI void glBlendFunc(unsigned int, unsigned int);
PMR_GLAPI void glMatrixMode(unsigned int);
PMR_GLAPI void glLoadIdentity();
PMR_GLAPI void glOrtho(double, double, double, double, double, double);
PMR_GLAPI void glViewport(int, int, int, int);
PMR_GLAPI void glClearColor(float, float, float, float);
PMR_GLAPI void glClear(unsigned int);
}

static int g_failed = 0;

static void WritePpm(const std::string& name, const std::vector<uint8_t>& rgba)
{
    FILE* f = std::fopen(name.c_str(), "wb");
    if (!f)
        return;
    std::fprintf(f, "P6\n%d %d\n255\n", gfxtest::kW, gfxtest::kH);
    for (size_t i = 0; i < rgba.size(); i += 4)
        std::fwrite(&rgba[i], 1, 3, f);
    std::fclose(f);
}

struct Result {
    std::vector<uint8_t> ref, gpu;
};

static Result Render(GpuBackend& gpu, void (*scene)(GlContext&))
{
    Result r;
    RefRaster ref(gfxtest::kW, gfxtest::kH);
    {
        GlContext gl(&ref);
        scene(gl);
    }
    r.ref = ref.ColorTopDown();
    {
        GlContext gl(&gpu);
        scene(gl);
        gpu.ReadPixels(&r.gpu);
    }
    return r;
}

static void Compare(const char* name, const Result& r, double maxOver3, double maxOver32)
{
    const gfxtest::DiffStats d = gfxtest::Diff(r.ref, r.gpu);
    const double n = gfxtest::kW * gfxtest::kH;
    const bool ok = d.over3 <= maxOver3 * n && d.over32 <= maxOver32 * n;
    std::printf("%-22s diff>3: %5d px (%.2f%%), diff>32: %4d px (%.2f%%), max %3d  %s\n", name, d.over3,
                100.0 * d.over3 / n, d.over32, 100.0 * d.over32 / n, d.maxDiff, ok ? "ok" : "FAIL");
    if (!ok || std::getenv("PMR_GFX_DUMP")) {
        WritePpm(std::string("gfx_") + name + "_ref.ppm", r.ref);
        WritePpm(std::string("gfx_") + name + "_gpu.ppm", r.gpu);
    }
    if (!ok)
        g_failed++;
}

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            g_failed++;                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                 \
    } while (0)

// The HUD quads of SceneAlphaHud's first part, once through GlContext methods and once through the C shim.
static void HudQuadMethods(GlContext& gl)
{
    gl.Viewport(0, 0, gfxtest::kW, gfxtest::kH);
    gl.ClearColor(0.2f, 0.1f, 0.3f, 0);
    gl.Clear(G::COLOR_BUFFER_BIT);
    gl.MatrixMode(G::PROJECTION);
    gl.LoadIdentity();
    gl.Ortho(0, gfxtest::kW, gfxtest::kH, 0, 0, 100);
    gl.MatrixMode(G::MODELVIEW);
    gl.LoadIdentity();
    gl.Enable(G::BLEND);
    gl.BlendFunc(G::SRC_ALPHA, G::ONE_MINUS_SRC_ALPHA);
    const uint8_t c0[4] = {255, 200, 0, 255}, c1[4] = {0, 120, 255, 90};
    const float uv[2] = {0, 0};
    gl.Begin(G::TRIANGLE_FAN);   // DrawFan 0x004BFF30
    gl.Color4ubv(c0); gl.TexCoord2fv(uv); gl.Vertex2f(64.5f, 64.5f);
    gl.Color4ubv(c1); gl.Vertex2f(10.5f, 20.5f);
    gl.Vertex2f(118.5f, 30.5f);
    gl.Color4ubv(c0); gl.Vertex2f(100.5f, 120.5f);
    gl.Vertex2f(20.5f, 110.5f);
    gl.End();
    gl.Disable(G::BLEND);
}

static void HudQuadShim()
{
    glViewport(0, 0, gfxtest::kW, gfxtest::kH);
    glClearColor(0.2f, 0.1f, 0.3f, 0);
    glClear(G::COLOR_BUFFER_BIT);
    glMatrixMode(G::PROJECTION);
    glLoadIdentity();
    glOrtho(0, gfxtest::kW, gfxtest::kH, 0, 0, 100);
    glMatrixMode(G::MODELVIEW);
    glLoadIdentity();
    glEnable(G::BLEND);
    glBlendFunc(G::SRC_ALPHA, G::ONE_MINUS_SRC_ALPHA);
    const unsigned char c0[4] = {255, 200, 0, 255}, c1[4] = {0, 120, 255, 90};
    const float uv[2] = {0, 0};
    glBegin(G::TRIANGLE_FAN);
    glColor4ubv(c0); glTexCoord2fv(uv); glVertex2f(64.5f, 64.5f);
    glColor4ubv(c1); glVertex2f(10.5f, 20.5f);
    glVertex2f(118.5f, 30.5f);
    glColor4ubv(c0); glVertex2f(100.5f, 120.5f);
    glVertex2f(20.5f, 110.5f);
    glEnd();
    glDisable(G::BLEND);
}

// The whole suite on one backend: the scenes against the reference, the z-fighting checks, the shim path
// and (with msaa) the MSAA smoke test. Returns false when no device could be created.
static bool RunSuite(const GpuBackend::Config& cfg, bool msaa)
{
    std::string err;
    std::unique_ptr<GpuBackend> gpu = GpuBackend::CreateHeadless(cfg, &err);
    if (!gpu) {
        std::printf("no usable SDL_GPU device: %s\n", err.c_str());
        return false;
    }
    std::printf("SDL_GPU driver: %s, shaders %s, depth %s, exact-depth emulation %s\n", gpu->DriverName(),
                gpu->ShaderKind(), gpu->DepthFormat() == SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT ? "D24S8" : "D32F_S8",
                gpu->ExactDepth() ? "on" : "off");

    // Budgets: >3 differences come from rasterisation / filtering precision at edges and texel boundaries;
    // >32 would be a wrong surface, a missing pass or a lighting / fog formula error.
    Compare("fogged_lit", Render(*gpu, gfxtest::SceneFoggedLit), 0.005, 0.002);
    Compare("alpha_hud", Render(*gpu, gfxtest::SceneAlphaHud), 0.01, 0.004);
    Compare("coplanar", Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl); }), 0.005, 0.002);
    Compare("stencil_shadow", Render(*gpu, gfxtest::SceneStencilShadow), 0.005, 0.003);

    // No z-fighting on the GPU path: the decal covers exactly the pixels it covers alone, and the LEQUAL
    // re-draw (DrawEnvMap's second pass) lands on every pixel of the first pass.
    {
        const Result alone = Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 2); });
        const Result both = Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 3); });
        const int a = gfxtest::CountColor(alone.gpu, 230, 30, 30, 0);
        const int b = gfxtest::CountColor(both.gpu, 230, 30, 30, 0);
        const Result noOffset = Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 3 | 16); });
        const int c = gfxtest::CountColor(noOffset.gpu, 230, 30, 30, 0);
        std::printf("decal pixels: alone %d, on the coplanar base %d (without the offset: %d)\n", a, b, c);
        CHECK(a > 300 && a == b);
        CHECK(c < a);   // negative control: without the offset some decal pixels z-fight and lose
        const Result base = Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 4); });
        const Result env = Render(*gpu, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 12); });
        int strip = 0, added = 0;
        for (size_t i = 0; i < base.gpu.size(); i += 4)
            if (base.gpu[i] || base.gpu[i + 1] || base.gpu[i + 2]) {
                strip++;
                if (env.gpu[i + 2] >= base.gpu[i + 2] + 10)
                    added++;
            }
        std::printf("LEQUAL second pass: %d of %d strip pixels\n", added, strip);
        CHECK(strip > 500 && added == strip);
    }

    // The C entry points (what the game links against) give the same picture as the methods.
    {
        RefRaster ref(gfxtest::kW, gfxtest::kH);
        {
            GlContext gl(&ref);
            HudQuadMethods(gl);
        }
        Result r;
        r.ref = ref.ColorTopDown();
        GlContext gl(gpu.get());
        SetShimContext(&gl);
        HudQuadShim();
        SetShimContext(nullptr);
        gpu->ReadPixels(&r.gpu);
        Compare("shim_hud_fan", r, 0.005, 0.002);
    }

    // The frame as presented is opaque (GpuBackend::MakeOpaque, called by Present): the game clears to
    // 0,0,0,0 and its blended and additive draws leave alpha below 1; MakeOpaque sets every pixel's alpha to
    // 255 and changes no colour.
    {
        GlContext gl(gpu.get());
        HudQuadMethods(gl);
        std::vector<uint8_t> before, after;
        CHECK(gpu->ReadPixels(&before));
        gpu->MakeOpaque();
        CHECK(gpu->ReadPixels(&after));
        CHECK(!before.empty() && before.size() == after.size());
        int clear = 0, left = 0, changed = 0;
        for (size_t i = 0; i + 3 < before.size() && i + 3 < after.size(); i += 4) {
            clear += before[i + 3] != 255;
            left += after[i + 3] != 255;
            changed += before[i] != after[i] || before[i + 1] != after[i + 1] || before[i + 2] != after[i + 2];
        }
        std::printf("opaque present: %d of %zu pixels had alpha below 255, %d after MakeOpaque, %d colours changed\n", clear,
                    before.size() / 4, left, changed);
        CHECK(clear > 1000 && left == 0 && changed == 0);
    }

    std::printf("pipelines created: %zu\n", gpu->PipelineCount());
    gpu.reset();

    // Opt-in MSAA (not the original look): renders, and the decal still never loses to its base.
    if (msaa) {
        GpuBackend::Config m = cfg;
        m.sampleCount = 4;
        std::unique_ptr<GpuBackend> ms = GpuBackend::CreateHeadless(m, &err);
        CHECK(ms != nullptr);
        if (ms) {
            const Result alone = Render(*ms, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 2); });
            const Result both = Render(*ms, [](GlContext& gl) { gfxtest::SceneCoplanar(gl, 3); });
            const int a = gfxtest::CountColor(alone.gpu, 230, 30, 30, 0);
            const int b = gfxtest::CountColor(both.gpu, 230, 30, 30, 0);
            std::printf("MSAA 4x: decal interior pixels alone %d, on the base %d\n", a, b);
            CHECK(a > 300 && a == b);
        }
    }
    return true;
}

// Two shader builds on the same device give the same pictures (Metal: the shadercross MSL compiled from the
// HLSL that also becomes SPIR-V / DXIL, against the hand-written MSL).
static void CompareShaderBuilds(const GpuBackend::Config& a, const GpuBackend::Config& b)
{
    std::string err;
    std::unique_ptr<GpuBackend> ga = GpuBackend::CreateHeadless(a, &err);
    std::unique_ptr<GpuBackend> gb = GpuBackend::CreateHeadless(b, &err);
    CHECK(ga != nullptr && gb != nullptr);
    if (!ga || !gb)
        return;
    std::printf("%s against %s:\n", ga->ShaderKind(), gb->ShaderKind());
    struct {
        const char* name;
        void (*scene)(GlContext&);
    } scenes[] = {
        {"fogged_lit", gfxtest::SceneFoggedLit},
        {"alpha_hud", gfxtest::SceneAlphaHud},
        {"coplanar", [](GlContext& gl) { gfxtest::SceneCoplanar(gl); }},
        {"stencil_shadow", gfxtest::SceneStencilShadow},
    };
    for (const auto& sc : scenes) {
        Result r;
        {
            GlContext gl(ga.get());
            sc.scene(gl);
            ga->ReadPixels(&r.ref);
        }
        {
            GlContext gl(gb.get());
            sc.scene(gl);
            gb->ReadPixels(&r.gpu);
        }
        // Same device, same formulas: at most rounding differences of the two compilers.
        Compare((std::string(sc.name) + "_builds").c_str(), r, 0.0005, 0.0);
    }
}

int main()
{
    GpuBackend::Config cfg;
    cfg.width = gfxtest::kW;
    cfg.height = gfxtest::kH;
    cfg.debug = std::getenv("PMR_GFX_DEBUG") != nullptr;
    if (!RunSuite(cfg, true)) {
        std::printf("SKIP\n");
        SDL_Quit();
        return 77;
    }
    // Metal also runs the hand-written MSL: the suite again, and both builds against each other.
    {
        std::string err;
        std::unique_ptr<GpuBackend> probe = GpuBackend::CreateHeadless(cfg, &err);
        const bool metal = probe && std::string(probe->DriverName()) == "metal";
        probe.reset();
        if (metal) {
            GpuBackend::Config hand = cfg;
            hand.handWrittenMsl = true;
            CHECK(RunSuite(hand, false));
            CompareShaderBuilds(cfg, hand);
        }
    }
    // The exact-depth emulation (D32F + quantisation in the shader) also on devices with D24S8.
    {
        GpuBackend::Config exact = cfg;
        exact.forceExactDepth = true;
        std::string err;
        std::unique_ptr<GpuBackend> probe = GpuBackend::CreateHeadless(cfg, &err);
        const bool d24 = probe && probe->DepthFormat() == SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
        probe.reset();
        if (d24)
            CHECK(RunSuite(exact, false));
    }
    SDL_Quit();
    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}
