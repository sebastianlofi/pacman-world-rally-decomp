// SDL3 implementation of IPlatform: window with a fixed-function GL context, window modes and
// sizes switched at run time, events, keyboard state, time, paths and an audio stream. Used by
// platform/sdl3/RuntimeSDL3.cpp, which the game's hook points call (game/HookApi.h).
#include "platform/sdl3/PlatformSDL3.h"

#include "input/sdl3/GamepadsSDL3.h"   // ConfigureGamepadHints

#if PMR_ENH_DEVELOPER
#include "input/sdl3/ScriptedInputSDL3.h"   // kScriptKeyboardId
#endif

#include <SDL3/SDL.h>

#include <cstdlib>
#include <cstring>

namespace pmr { namespace platform {

PlatformSDL3::PlatformSDL3() {}

PlatformSDL3::~PlatformSDL3()
{
    Shutdown();
}

bool PlatformSDL3::Init(const char* org, const char* app)
{
    m_org = org ? org : "";
    m_app = app ? app : "";
    SDL_SetAppMetadata(m_app.c_str(), nullptr, nullptr);
    // Developer runs without a visible window (PMR_ENH_HIDDEN set): no Dock icon / menu bar on macOS; the window
    // below is created but never shown, and the native game's renderer draws off screen (frame captures still work).
    if (std::getenv("PMR_ENH_HIDDEN"))
        SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    // Gamepads are opened by input/sdl3/GamepadsSDL3; the subsystem is started here so the
    // HIDAPI drivers (Xbox, PlayStation, Switch Pro, Steam Controller) see devices from the start.
    enh::ConfigureGamepadHints();   // the Valve controllers' HIDAPI drivers, before SDL_Init
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD | SDL_INIT_HAPTIC)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    return true;
}

void PlatformSDL3::Shutdown()
{
    CloseAudio();
    DestroyWindow();
    if (SDL_WasInit(0))
        SDL_Quit();
}

unsigned PlatformSDL3::DisplayId(int index) const
{
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    unsigned id = 0;
    if (ids) {
        id = (index >= 0 && index < count) ? ids[index] : (count > 0 ? ids[0] : 0);
        SDL_free(ids);
    }
    return id ? id : SDL_GetPrimaryDisplay();
}

int PlatformSDL3::GetDisplayCount() const
{
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_free(ids);
    return count;
}

static DisplayMode Convert(const SDL_DisplayMode* m)
{
    DisplayMode d;
    if (m) {
        d.width = m->w;
        d.height = m->h;
        d.refreshHz = m->refresh_rate;
        d.pixelDensity = m->pixel_density;
    }
    return d;
}

std::vector<DisplayMode> PlatformSDL3::GetFullscreenModes(int display) const
{
    std::vector<DisplayMode> out;
    int count = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(DisplayId(display), &count);
    if (modes) {
        for (int i = 0; i < count; i++)
            out.push_back(Convert(modes[i]));
        SDL_free(modes);
    }
    return out;
}

DisplayMode PlatformSDL3::GetDesktopMode(int display) const
{
    return Convert(SDL_GetDesktopDisplayMode(DisplayId(display)));
}

bool PlatformSDL3::CreateWindowAndContext(const WindowDesc& desc, const GLContextDesc& gl)
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, gl.major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, gl.minor);
#if defined(__APPLE__)
    // macOS only offers fixed-function GL in the legacy 2.1 context: no profile mask.
    (void)gl.compatibilityProfile;
#else
    if (gl.compatibilityProfile)
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
#endif
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, gl.colorBits / 3);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, gl.colorBits / 3);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, gl.colorBits / 3);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, gl.alphaBits);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, gl.depthBits);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, gl.stencilBits);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    if (gl.msaaSamples > 0) {
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, gl.msaaSamples);
    }

    SDL_WindowFlags flags = (gl.noContext ? 0 : SDL_WINDOW_OPENGL) | SDL_WINDOW_HIDDEN;
    if (desc.resizable)
        flags |= SDL_WINDOW_RESIZABLE;
    if (desc.highDpi)
        flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    m_windowedW = desc.width;
    m_windowedH = desc.height;
    m_window = SDL_CreateWindow(desc.title.c_str(), desc.width, desc.height, flags);
    if (!m_window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }
    unsigned id = DisplayId(desc.display);
    SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED_DISPLAY(id), SDL_WINDOWPOS_CENTERED_DISPLAY(id));
    if (!gl.noContext) {
        m_gl = SDL_GL_CreateContext(m_window);
        if (!m_gl) {
            SDL_Log("SDL_GL_CreateContext failed: %s", SDL_GetError());
            DestroyWindow();
            return false;
        }
        SDL_GL_MakeCurrent(m_window, m_gl);
    }
    if (!SetWindowMode(desc.mode, desc.width, desc.height)) {
        // An unsupported exclusive mode falls back to borderless (the original quit with a
        // message box in Display4BF480::Init).
        SetWindowMode(WindowMode::BorderlessWindow, 0, 0);
    }
    if (!std::getenv("PMR_ENH_HIDDEN"))
        SDL_ShowWindow(m_window);
    return true;
}

void PlatformSDL3::DestroyWindow()
{
    if (m_gl) {
        SDL_GL_DestroyContext(m_gl);
        m_gl = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
}

bool PlatformSDL3::SetWindowMode(WindowMode mode, int width, int height)
{
    if (!m_window)
        return false;
    SDL_DisplayID id = SDL_GetDisplayForWindow(m_window);
    bool ok = true;
    switch (mode) {
    case WindowMode::Windowed:
        ok = SDL_SetWindowFullscreen(m_window, false);
        SDL_SetWindowBordered(m_window, true);
        if (width > 0 && height > 0) {
            m_windowedW = width;
            m_windowedH = height;
        }
        SDL_SetWindowSize(m_window, m_windowedW, m_windowedH);
        SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED_DISPLAY(id), SDL_WINDOWPOS_CENTERED_DISPLAY(id));
        break;
    case WindowMode::Fullscreen: {
        SDL_DisplayMode m;
        if (!SDL_GetClosestFullscreenDisplayMode(id, width, height, 0.0f, true, &m))
            return false;
        ok = SDL_SetWindowFullscreenMode(m_window, &m) && SDL_SetWindowFullscreen(m_window, true);
        break;
    }
    case WindowMode::BorderlessWindow:
        // nullptr = fullscreen at the desktop mode ("borderless fullscreen window").
        ok = SDL_SetWindowFullscreenMode(m_window, nullptr) && SDL_SetWindowFullscreen(m_window, true);
        break;
    }
    SDL_SyncWindow(m_window);
    if (ok)
        m_mode = mode;
    // The resulting SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED becomes EventType::DrawableResized, which
    // the game side turns into a display resize (game/DisplayHooks.h).
    return ok;
}

void PlatformSDL3::GetWindowSize(int* w, int* h) const
{
    if (m_window)
        SDL_GetWindowSize(m_window, w, h);
}

void PlatformSDL3::GetDrawableSize(int* w, int* h) const
{
    if (m_window)
        SDL_GetWindowSizeInPixels(m_window, w, h);
}

float PlatformSDL3::GetDisplayScale() const
{
    return m_window ? SDL_GetWindowDisplayScale(m_window) : 1.0f;
}

void PlatformSDL3::SetWindowTitle(const char* title)
{
    if (m_window)
        SDL_SetWindowTitle(m_window, title);
}

void PlatformSDL3::SwapBuffers()
{
    if (m_window && m_gl)
        SDL_GL_SwapWindow(m_window);
}

bool PlatformSDL3::SetSwapInterval(int interval)
{
    return m_gl ? SDL_GL_SetSwapInterval(interval) : false;
}

void* PlatformSDL3::GetGLProcAddress(const char* name)
{
    return (void*)SDL_GL_GetProcAddress(name);
}

bool PlatformSDL3::HasGLExtension(const char* name)
{
    return SDL_GL_ExtensionSupported(name);
}

bool PlatformSDL3::PollEvent(Event* out)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        Event ev;
        switch (e.type) {
        case SDL_EVENT_QUIT:
            ev.type = EventType::Quit;
            break;
        case SDL_EVENT_WINDOW_RESIZED:
            ev.type = EventType::WindowResized;
            ev.a = e.window.data1;
            ev.b = e.window.data2;
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            ev.type = EventType::DrawableResized;
            ev.a = e.window.data1;
            ev.b = e.window.data2;
            break;
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            ev.type = EventType::DisplayScaleChanged;
            ev.f = GetDisplayScale();
            break;
        case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
            ev.type = EventType::WindowModeChanged;
            ev.a = (int)m_mode;
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            ev.type = EventType::FocusGained;
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            ev.type = EventType::FocusLost;
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            ev.type = e.type == SDL_EVENT_KEY_DOWN ? EventType::KeyDown : EventType::KeyUp;
            ev.a = (int32_t)e.key.scancode;
            ev.b = e.key.repeat ? 1 : 0;
#if PMR_ENH_DEVELOPER
            if (e.key.which == enh::kScriptKeyboardId && (int)e.key.scancode < (int)SDL_arraysize(m_scriptKeys)) {
                m_scriptKeys[e.key.scancode] = e.key.down;
                m_anyScriptKey = true;
            }
#endif
            m_mods = ((e.key.mod & SDL_KMOD_SHIFT) ? 1u : 0u) | ((e.key.mod & SDL_KMOD_CTRL) ? 2u : 0u) |
                     ((e.key.mod & SDL_KMOD_ALT) ? 4u : 0u) | ((e.key.mod & SDL_KMOD_GUI) ? 8u : 0u);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            ev.type = EventType::MouseMotion;
            ev.a = (int32_t)e.motion.x;
            ev.b = (int32_t)e.motion.y;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            ev.type = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? EventType::MouseButtonDown : EventType::MouseButtonUp;
            ev.a = e.button.button;
            break;
        default:
            // Gamepad events are consumed by input/sdl3/GamepadsSDL3 (it calls
            // GamepadsSDL3::HandleEvent from its own SDL event watch).
            continue;
        }
        *out = ev;
        return true;
    }
    return false;
}

const bool* PlatformSDL3::KeyboardState(int* count) const
{
    int n = 0;
    const bool* k = SDL_GetKeyboardState(&n);
#if PMR_ENH_DEVELOPER
    if (m_anyScriptKey && k) {
        int m = n < (int)SDL_arraysize(m_mergedKeys) ? n : (int)SDL_arraysize(m_mergedKeys);
        for (int i = 0; i < m; i++)
            m_mergedKeys[i] = k[i] || m_scriptKeys[i];
        n = m;
        k = m_mergedKeys;
    }
#endif
    if (count)
        *count = n;
    return k;
}

uint64_t PlatformSDL3::TicksNs() const
{
    return SDL_GetTicksNS();
}

void PlatformSDL3::SleepNs(uint64_t ns)
{
    SDL_DelayNS(ns);
}

std::string PlatformSDL3::BasePath() const
{
    // The executable's folder. The game data folder is the player's own install, found by
    // common/Paths FindGameDataDir (configured GameDir, PMR_GAME_DIR, working folder, this one).
    const char* p = SDL_GetBasePath();
    return p ? p : "";
}

std::string PlatformSDL3::UserDataPath() const
{
#if PMR_ENH_DEVELOPER
    // Developer builds: PMR_ENH_DATA_DIR replaces the whole user data folder (game/, content/,
    // glyphs/; saves too unless PMR_USER_DATA moves them), for test runs against a scratch import.
    if (const char* env = std::getenv("PMR_ENH_DATA_DIR"))
        if (*env) {
            SDL_CreateDirectory(env);
            std::string s = env;
            return s.back() == '/' ? s : s + "/";
        }
#endif
    char* p = SDL_GetPrefPath(m_org.c_str(), m_app.c_str());
    std::string s = p ? p : "";
    SDL_free(p);
    return s;
}

std::string PlatformSDL3::DocumentsPath() const
{
    const char* p = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
    return p ? p : "";
}

void PlatformSDL3::AudioThunk(void* user, SDL_AudioStream* stream, int additional, int /*total*/)
{
    PlatformSDL3* self = static_cast<PlatformSDL3*>(user);
    if (!self->m_audioCb || additional <= 0)
        return;
    int frameBytes = (int)sizeof(float) * self->m_audioSpec.channels;
    int frames = additional / frameBytes;
    if (frames <= 0)
        return;
    self->m_audioBuf.resize((size_t)frames * (size_t)self->m_audioSpec.channels);
    self->m_audioCb(self->m_audioUser, self->m_audioBuf.data(), frames);
    SDL_PutAudioStreamData(stream, self->m_audioBuf.data(), frames * frameBytes);
}

bool PlatformSDL3::OpenAudio(const AudioSpec& spec, AudioCallback cb, void* user)
{
    CloseAudio();
    SDL_AudioSpec s;
    s.format = SDL_AUDIO_F32;
    s.channels = spec.channels;
    s.freq = spec.sampleRate;
    m_audioSpec = spec;
    m_audioCb = cb;
    m_audioUser = user;
    m_audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &s, &PlatformSDL3::AudioThunk, this);
    if (!m_audio)
        return false;
    return SDL_ResumeAudioStreamDevice(m_audio);
}

void PlatformSDL3::PauseAudio(bool paused)
{
    if (!m_audio)
        return;
    if (paused)
        SDL_PauseAudioStreamDevice(m_audio);
    else
        SDL_ResumeAudioStreamDevice(m_audio);
}

void PlatformSDL3::CloseAudio()
{
    if (m_audio) {
        SDL_DestroyAudioStream(m_audio);
        m_audio = nullptr;
    }
    m_audioCb = nullptr;
}

void PlatformSDL3::ShowMessageBox(const char* title, const char* text)
{
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, text, m_window);
}

void PlatformSDL3::SetCursorVisible(bool visible)
{
    if (visible)
        SDL_ShowCursor();
    else
        SDL_HideCursor();
}

IPlatform* CreateSDL3Platform()
{
    return new PlatformSDL3();
}

} }
