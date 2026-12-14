// Platform layer: everything the game takes from the OS, behind one interface.
//
// Replaces, in the enhanced build only (PMR_ENHANCED):
//   window + message loop   WinMain_47CF20 (0x0047CF20), RegisterWindowClass_47CE70 (0x0047CE70),
//                           WndProc_47CBC0 (0x0047CBC0), CreateWindows_47CAB0 (0x0047CAB0)
//   GL context / swap       Display4BF480::Init (0x004BF480: ChangeDisplaySettingsA, ChoosePixelFormat,
//                           wglCreateContext), GLDisplay4BF350 (SwapBuffers), wglGetProcAddress
//   timing                  timeGetTime, QueryPerformanceCounter, Sleep
//   files                   SHGetSpecialFolderPathA(CSIDL_PERSONAL) save root
//   audio device            FMOD 3 output (src/lib4ad/sound_fmod.cpp); the mixer sits on top of OpenAudio()
//   message boxes, cursor   MessageBoxA, ShowCursor
// Gamepads are in input/ (input/sdl3/GamepadsSDL3.h); keyboard comes through PollEvent().
//
// The renderer keeps using OpenGL 1.x fixed function: Windows/Linux get a compatibility-profile
// context, macOS the legacy 2.1 context.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace platform {

enum class WindowMode
{
    Windowed = 0,             // framed, resizable
    Fullscreen = 1,           // exclusive display mode
    BorderlessWindow = 2,     // frameless, covers the display at the desktop mode
};

struct DisplayMode
{
    int width = 0;            // pixels
    int height = 0;
    float refreshHz = 0.0f;
    float pixelDensity = 1.0f;
};

struct WindowDesc
{
    std::string title = "Pac-Man World Rally";
    int width = 1280;         // windowed: logical size; fullscreen: mode size in pixels
    int height = 720;
    WindowMode mode = WindowMode::Windowed;
    int display = 0;          // index into GetDisplays()
    bool resizable = true;
    bool highDpi = true;
};

struct GLContextDesc
{
    int major = 2;            // fixed-function: 2.1 legacy on macOS, compatibility profile elsewhere
    int minor = 1;
    bool compatibilityProfile = true;
    int colorBits = 24;       // the original asks for 24 colour / 8 alpha / 8 stencil in 32-bit mode
    int alphaBits = 8;
    int depthBits = 24;
    int stencilBits = 8;
    int msaaSamples = 0;
    // The window only, no GL context: the SDL_GPU renderer (gfx/sdlgpu) draws into it (native game build).
    bool noContext = false;
};

enum class EventType
{
    None,
    Quit,
    WindowResized,            // logical size: a, b
    DrawableResized,          // pixel size: a, b (drives the resize path, see game/DisplayHooks.h)
    DisplayScaleChanged,      // f = new scale
    WindowModeChanged,        // a = WindowMode
    FocusGained,
    FocusLost,
    KeyDown,                  // a = KeyCode (USB HID usage, SDL scancode values), b = repeat
    KeyUp,
    MouseMotion,              // a, b = position in pixels
    MouseButtonDown,          // a = button
    MouseButtonUp,
};

struct Event
{
    EventType type = EventType::None;
    int32_t a = 0;
    int32_t b = 0;
    float f = 0.0f;
};

struct AudioSpec
{
    int sampleRate = 44100;
    int channels = 2;         // interleaved float32 samples
};
// Called from the audio thread: write `frames` frames of interleaved float32 to `out`.
typedef void (*AudioCallback)(void* user, float* out, int frames);

class IPlatform
{
public:
    virtual ~IPlatform() {}

    virtual bool Init(const char* org, const char* app) = 0;
    virtual void Shutdown() = 0;

    // --- displays and window ---
    virtual int GetDisplayCount() const = 0;
    virtual std::vector<DisplayMode> GetFullscreenModes(int display) const = 0;
    virtual DisplayMode GetDesktopMode(int display) const = 0;
    virtual bool CreateWindowAndContext(const WindowDesc& window, const GLContextDesc& gl) = 0;
    virtual void DestroyWindow() = 0;
    // Switch mode and/or size while running; the GL context stays valid. For Fullscreen, width and
    // height pick the closest display mode; for BorderlessWindow they are ignored.
    virtual bool SetWindowMode(WindowMode mode, int width, int height) = 0;
    virtual WindowMode GetWindowMode() const = 0;
    virtual void GetWindowSize(int* w, int* h) const = 0;      // logical units
    virtual void GetDrawableSize(int* w, int* h) const = 0;    // pixels (use for glViewport)
    virtual float GetDisplayScale() const = 0;
    virtual void SetWindowTitle(const char* title) = 0;

    // --- GL ---
    virtual void SwapBuffers() = 0;
    virtual bool SetSwapInterval(int interval) = 0;            // 0 off, 1 vsync, -1 adaptive
    virtual void* GetGLProcAddress(const char* name) = 0;
    virtual bool HasGLExtension(const char* name) = 0;

    // --- events ---
    virtual bool PollEvent(Event* out) = 0;
    // Current keyboard state indexed by USB HID usage (SDL_Scancode); `count` = array size.
    virtual const bool* KeyboardState(int* count) const = 0;
    // Modifier state of the last key event: bit 0 shift, 1 ctrl, 2 alt, 3 gui (Cmd / Win).
    virtual unsigned KeyModifiers() const = 0;

    // --- time ---
    virtual uint64_t TicksNs() const = 0;
    virtual void SleepNs(uint64_t ns) = 0;
    // Drop-in for timeGetTime() (milliseconds, wraps like the original).
    uint32_t TimeGetTimeMs() const { return (uint32_t)(TicksNs() / 1000000ull); }

    // --- files ---
    virtual std::string BasePath() const = 0;      // the game's install folder (user-provided data)
    virtual std::string UserDataPath() const = 0;  // per-app writable folder (SDL_GetPrefPath)
    // The user's documents folder: the original's save root (SHGetSpecialFolderPathA CSIDL_PERSONAL). The
    // enhanced build keeps its files in the user data folder (common/Paths.h SaveLayout) and only copies the
    // saves found here on its first start. Empty if the OS has none.
    virtual std::string DocumentsPath() const = 0;

    // --- audio ---
    virtual bool OpenAudio(const AudioSpec& spec, AudioCallback cb, void* user) = 0;
    virtual void PauseAudio(bool paused) = 0;
    virtual void CloseAudio() = 0;

    // --- misc ---
    virtual void ShowMessageBox(const char* title, const char* text) = 0;
    virtual void SetCursorVisible(bool visible) = 0;
};

// Backend factory. Returns nullptr if the backend was not compiled in.
IPlatform* CreateSDL3Platform();

} }
