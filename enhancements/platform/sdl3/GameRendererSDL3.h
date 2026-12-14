// The renderer the SDL3 runtime presents with, when it is not SDL's own GL context.
//
// Default (no renderer set): CreateGameWindow makes an SDL GL context and the game's GL calls go to the
// system's OpenGL (the enhanced Windows build, route B). The native game build (pmr_game)
// links the GL shim instead (gfx/glshim: the game's GL 1.x calls recorded by a GlContext and drawn
// through SDL_GPU: Metal / Vulkan / Direct3D 12) and sets a renderer here before WinMain runs: the window is
// then created without a GL context, the renderer attaches to it, and present / GL procs / frame captures /
// resizes go to the renderer.
#pragma once

#include <vector>

struct SDL_Window;

namespace pmr { namespace enh { namespace hooks {

struct GameRenderer {
    // The window exists (no GL context on it); width / height = its drawable size in pixels. A renderer
    // that cannot present to it (no GPU for the window, e.g. SDL's dummy video driver) may still draw
    // off screen; false = no renderer at all (the game window is closed again and creation fails).
    bool (*attach)(SDL_Window* window, int width, int height);
    void (*detach)();
    // gl* / wgl* entry points by name (GLU, the prompt glyph drawer, the movie output).
    void* (*glProc)(const char* name);
    // End of frame: draw what was recorded, show it in the window (if attached to it).
    void (*present)(SDL_Window* window);
    // The drawable size changed (pixels).
    void (*resize)(int width, int height);
    // The last presented frame as RGBA rows, top row first (developer frame captures); false if unavailable.
    bool (*readPixels)(int* width, int* height, std::vector<unsigned char>* rgbaTopDown);
    // Vertical sync on / off (Settings().vsync).
    void (*setVsync)(bool on);
    // GL draws handed to the GPU backend so far (developer logs: what an overlay drew); nullptr = not counted.
    unsigned long long (*drawCount)();
};

// Set before hooks::CreateGameWindow (nullptr = SDL's GL context). The table must outlive the runtime.
void SetGameRenderer(const GameRenderer* renderer);
const GameRenderer* GetGameRenderer();

}}}  // namespace pmr::enh::hooks
