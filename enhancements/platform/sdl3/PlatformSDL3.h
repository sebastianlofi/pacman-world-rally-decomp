// SDL3 backend for platform/Platform.h. Built only when find_package(SDL3) succeeds.
#pragma once

#include "platform/Platform.h"

struct SDL_Window;
struct SDL_GLContextState;
struct SDL_AudioStream;

namespace pmr { namespace platform {

class PlatformSDL3 : public IPlatform
{
public:
    PlatformSDL3();
    ~PlatformSDL3() override;

    bool Init(const char* org, const char* app) override;
    void Shutdown() override;

    int GetDisplayCount() const override;
    std::vector<DisplayMode> GetFullscreenModes(int display) const override;
    DisplayMode GetDesktopMode(int display) const override;
    bool CreateWindowAndContext(const WindowDesc& window, const GLContextDesc& gl) override;
    void DestroyWindow() override;
    bool SetWindowMode(WindowMode mode, int width, int height) override;
    WindowMode GetWindowMode() const override { return m_mode; }
    void GetWindowSize(int* w, int* h) const override;
    void GetDrawableSize(int* w, int* h) const override;
    float GetDisplayScale() const override;
    void SetWindowTitle(const char* title) override;

    void SwapBuffers() override;
    bool SetSwapInterval(int interval) override;
    void* GetGLProcAddress(const char* name) override;
    bool HasGLExtension(const char* name) override;

    bool PollEvent(Event* out) override;
    const bool* KeyboardState(int* count) const override;
    unsigned KeyModifiers() const override { return m_mods; }

    uint64_t TicksNs() const override;
    void SleepNs(uint64_t ns) override;

    std::string BasePath() const override;
    std::string UserDataPath() const override;
    std::string DocumentsPath() const override;

    bool OpenAudio(const AudioSpec& spec, AudioCallback cb, void* user) override;
    void PauseAudio(bool paused) override;
    void CloseAudio() override;

    void ShowMessageBox(const char* title, const char* text) override;
    void SetCursorVisible(bool visible) override;

    SDL_Window* Window() const { return m_window; }

private:
    unsigned DisplayId(int index) const;
    static void AudioThunk(void* user, SDL_AudioStream* stream, int additional, int total);

    SDL_Window* m_window = nullptr;
    SDL_GLContextState* m_gl = nullptr;
    SDL_AudioStream* m_audio = nullptr;
    AudioCallback m_audioCb = nullptr;
    void* m_audioUser = nullptr;
    AudioSpec m_audioSpec;
    std::vector<float> m_audioBuf;
    WindowMode m_mode = WindowMode::Windowed;
    int m_windowedW = 1280, m_windowedH = 720;   // restored when leaving fullscreen
    std::string m_org, m_app;
    unsigned m_mods = 0;
    // Developer builds: keys held by the scripted input source (input/sdl3/ScriptedInputSDL3.h), merged
    // into KeyboardState(); SDL's own key state array cannot be written by an application.
#if PMR_ENH_DEVELOPER
    bool m_scriptKeys[512] = {};
    mutable bool m_mergedKeys[512] = {};
    bool m_anyScriptKey = false;
#endif
};

} }
