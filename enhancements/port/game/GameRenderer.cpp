// The native game build's renderer (pmr_game): the game's OpenGL 1.x calls go to the GL shim
// (gfx/glshim, linked instead of the system's OpenGL), which records them in one GlContext; at the end of each
// frame the SDL_GPU backend (gfx/sdlgpu/GpuBackend: Metal on macOS, Vulkan on Linux) draws them into its
// off-screen target and blits that into the window (gfx/README.md 2.1: the gfx-device / gfx-present hooks).
//
// The GlContext exists from static initialisation on, before any window: the GL caps probe
// (GLCaps4B8200::Probe 0x004B8200, reached from Gfx::GFX_PSP's constructor) asks glGetString for the renderer,
// vendor, version and extension strings while the game has no window yet. Draws before the window are
// dropped (no backend). The SDL3 runtime creates the window without a GL context and attaches us
// (platform/sdl3/GameRendererSDL3.h).
//
// Headless runs (SDL_VIDEO_DRIVER=dummy): the GPU device cannot claim the dummy window, so the backend draws
// off screen only; frame captures (PMR_ENH_SNAPSHOT, developer builds) still read the frames back.
//
// Linked into pmr_game as an object (not through a static library), so its static initialiser always runs.
#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "gfx/GlContext.h"
#include "gfx/glshim/GlShim.h"
#include "gfx/sdlgpu/GpuBackend.h"
#include "platform/sdl3/GameRendererSDL3.h"

namespace {

namespace gfx = pmr::gfx;

struct State {
    std::unique_ptr<gfx::GlContext> ctx;
    SDL_GPUDevice* device = nullptr;
    std::unique_ptr<gfx::GpuBackend> backend;
    SDL_Window* claimed = nullptr;   // the window the device presents to (nullptr: off screen only)
    bool vsync = true;
    unsigned long frames = 0;
};

State& S()
{
    static State* s = new State();   // never destroyed: the game may draw during exit
    return *s;
}

void Log(const char* fmt, const char* a = "", const char* b = "")
{
    std::fprintf(stderr, "pmr_game renderer: ");
    std::fprintf(stderr, fmt, a, b);
    std::fprintf(stderr, "\n");
}

void ApplyPresentMode()
{
    State& s = S();
    if (!s.claimed)
        return;
    SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
    if (!s.vsync) {
        if (SDL_WindowSupportsGPUPresentMode(s.device, s.claimed, SDL_GPU_PRESENTMODE_IMMEDIATE))
            mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
        else if (SDL_WindowSupportsGPUPresentMode(s.device, s.claimed, SDL_GPU_PRESENTMODE_MAILBOX))
            mode = SDL_GPU_PRESENTMODE_MAILBOX;
    }
    SDL_SetGPUSwapchainParameters(s.device, s.claimed, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
}

bool Attach(SDL_Window* window, int width, int height)
{
    State& s = S();
    // PMR_ENH_NO_GPU (developer runs, e.g. under a debugger with SDL_VIDEO_DRIVER=dummy): no GPU device at all; the
    // GL shim records and drops every frame (no backend), the game runs as with a window.
    if (std::getenv("PMR_ENH_NO_GPU")) {
        Log("PMR_ENH_NO_GPU: no GPU device, frames are dropped");
        return true;
    }
    if (!s.device) {
        s.device = SDL_CreateGPUDevice(gfx::GpuBackend::ShaderFormats(), std::getenv("PMR_GPU_DEBUG") != nullptr, nullptr);
        if (!s.device) {
            Log("SDL_CreateGPUDevice failed: %s", SDL_GetError());
            return false;
        }
    }
    // PMR_ENH_HIDDEN (developer runs): the window stays hidden and unclaimed; the backend draws off screen.
    if (window && !std::getenv("PMR_ENH_HIDDEN") && SDL_ClaimWindowForGPUDevice(s.device, window))
        s.claimed = window;
    else
        Log("no swapchain for the window (%s): drawing off screen only", SDL_GetError());
    gfx::GpuBackend::Config cfg;
    cfg.width = width > 0 ? width : 640;
    cfg.height = height > 0 ? height : 480;
    std::string err;
    s.backend = gfx::GpuBackend::Create(s.device, cfg, &err);
    if (!s.backend) {
        Log("GpuBackend::Create failed: %s", err.c_str());
        return false;
    }
    s.ctx->SetBackend(s.backend.get());
    ApplyPresentMode();
    std::fprintf(stderr, "pmr_game renderer: SDL_GPU %s (%s), %dx%d%s\n", s.backend->DriverName(),
                 s.backend->ShaderKind(), cfg.width, cfg.height, s.claimed ? "" : ", off screen");
    return true;
}

void Detach()
{
    State& s = S();
    s.ctx->SetBackend(nullptr);
    s.backend.reset();
    if (s.claimed) {
        SDL_ReleaseWindowFromGPUDevice(s.device, s.claimed);
        s.claimed = nullptr;
    }
}

// GLU, the overlays drawn over the frame (prompt glyphs, "Keep these settings?", the intro movie) and the frame
// capture fetch their gl* entry points by name: every function of the shim (gfx/glshim/GlShim.h).
void* GlProc(const char* name)
{
    return gfx::ShimGetProcAddress(name);
}

void Present(SDL_Window* window)
{
    State& s = S();
    if (!s.backend)
        return;
    ++s.frames;
    if (s.claimed && s.claimed == window)
        s.backend->Present(window);
    else
        s.backend->Flush();
}

void Resize(int width, int height)
{
    State& s = S();
    if (s.backend && width > 0 && height > 0 && (width != s.backend->Width() || height != s.backend->Height()))
        s.backend->Resize(width, height);
}

bool ReadPixels(int* width, int* height, std::vector<unsigned char>* rgba)
{
    State& s = S();
    if (!s.backend)
        return false;
    *width = s.backend->Width();
    *height = s.backend->Height();
    s.backend->MakeOpaque();   // the frame as the window shows it (Present does the same)
    return s.backend->ReadPixels(rgba);
}

void SetVsync(bool on)
{
    S().vsync = on;
    ApplyPresentMode();
}

// GlContext::DrawCount: the draws that reached the backend (none without one, PMR_ENH_NO_GPU).
unsigned long long DrawCount()
{
    return S().ctx->DrawCount();
}

const pmr::enh::hooks::GameRenderer kRenderer = {&Attach, &Detach, &GlProc, &Present, &Resize, &ReadPixels, &SetVsync,
                                                 &DrawCount};

struct Install {
    Install()
    {
        State& s = S();
        s.ctx.reset(new gfx::GlContext(nullptr));
        gfx::SetShimContext(s.ctx.get());
        pmr::enh::hooks::SetGameRenderer(&kRenderer);
    }
} g_install;

}  // namespace
