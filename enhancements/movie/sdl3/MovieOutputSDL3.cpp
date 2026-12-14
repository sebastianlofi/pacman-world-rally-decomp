#include "movie/sdl3/MovieOutputSDL3.h"

#include "game/IntroSkip.h"

#include <SDL3/SDL.h>

#include <cmath>
#include <mutex>
#include <vector>

namespace pmr { namespace enh { namespace movie {

struct MovieOutputSDL3::Meter
{
    std::mutex lock;
    Levels levels;
    static void SDLCALL PostMix(void* self, const SDL_AudioSpec* spec, float* buffer, int buflen)
    {
        (void)spec;
        Meter* m = (Meter*)self;
        const int n = buflen / (int)sizeof(float);
        double sum = 0;
        float peak = 0;
        for (int i = 0; i < n; i++) {
            sum += (double)buffer[i] * buffer[i];
            peak = std::fmax(peak, std::fabs(buffer[i]));
        }
        std::lock_guard<std::mutex> g(m->lock);
        m->levels.sumSquares += sum;
        m->levels.peak = std::fmax(m->levels.peak, peak);
        m->levels.samples += n;
    }
};

MovieOutputSDL3::~MovieOutputSDL3()
{
    Close();   // destroys the stream and its logical device: no post-mix call after this
    delete m_meter;
}

void MovieOutputSDL3::SetGain(float gain)
{
    m_gain = gain < 0.0f ? 0.0f : gain > 1.0f ? 1.0f : gain;
    if (m_stream)
        SDL_SetAudioStreamGain(m_stream, m_gain);
}

MovieOutputSDL3::Levels MovieOutputSDL3::TakeLevels()
{
    if (!m_meter)
        return Levels();
    std::lock_guard<std::mutex> g(m_meter->lock);
    Levels l = m_meter->levels;
    m_meter->levels = Levels();
    return l;
}

bool MovieOutputSDL3::Open(const MovieInfo& info)
{
    Close();
    m_info = info;
    if (m_renderer) {
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_IYUV);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STREAMING);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, info.width);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, info.height);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_COLORSPACE_NUMBER,
                              info.fullRange ? SDL_COLORSPACE_JPEG : SDL_COLORSPACE_BT601_LIMITED);
        m_texture = SDL_CreateTextureWithProperties(m_renderer, props);
        SDL_DestroyProperties(props);
        if (!m_texture)
            return false;
        SDL_SetTextureScaleMode(m_texture, SDL_SCALEMODE_LINEAR);
    }
    if (m_wantAudio && info.audioRate > 0 && info.audioChannels > 0 && SDL_WasInit(SDL_INIT_AUDIO)) {
        SDL_AudioSpec spec;
        spec.format = SDL_AUDIO_S16;
        spec.channels = info.audioChannels;
        spec.freq = info.audioRate;
        m_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (m_stream) {
            m_bytesPerFrame = 2 * info.audioChannels;
            SDL_SetAudioStreamGain(m_stream, m_gain);
            if (m_measure) {
                if (!m_meter)
                    m_meter = new Meter;
                TakeLevels();
                SDL_SetAudioPostmixCallback(SDL_GetAudioStreamDevice(m_stream), &Meter::PostMix, m_meter);
            }
            SDL_ResumeAudioStreamDevice(m_stream);
        }
    }
    return true;
}

void MovieOutputSDL3::Close()
{
    if (m_texture)
        SDL_DestroyTexture(m_texture);
    m_texture = nullptr;
    m_haveFrame = false;
    if (m_stream)
        SDL_DestroyAudioStream(m_stream);
    m_stream = nullptr;
    m_putFrames = 0;
}

void MovieOutputSDL3::ShowFrame(const VideoFrame& f)
{
    if (!m_texture)
        return;
    if (SDL_UpdateYUVTexture(m_texture, nullptr, f.y, f.strideY, f.u, f.strideU, f.v, f.strideV))
        m_haveFrame = true;
}

void MovieOutputSDL3::QueueAudio(const int16_t* pcm, int frames)
{
    if (m_stream && frames > 0 && SDL_PutAudioStreamData(m_stream, pcm, frames * m_bytesPerFrame))
        m_putFrames += frames;
}

int64_t MovieOutputSDL3::AudioQueuedFrames() const
{
    if (!m_stream)
        return 0;
    int bytes = SDL_GetAudioStreamQueued(m_stream);
    return bytes > 0 ? bytes / m_bytesPerFrame : 0;
}

int64_t MovieOutputSDL3::AudioPlayedFrames() const
{
    return m_putFrames - AudioQueuedFrames();
}

void MovieOutputSDL3::PauseAudio(bool paused)
{
    if (!m_stream)
        return;
    if (paused)
        SDL_PauseAudioStreamDevice(m_stream);
    else
        SDL_ResumeAudioStreamDevice(m_stream);
}

void MovieOutputSDL3::Render()
{
    if (!m_renderer || !m_texture || !m_haveFrame)
        return;
    int w = 0, h = 0;
    if (!SDL_GetCurrentRenderOutputSize(m_renderer, &w, &h))
        return;
    FitRect r = FitPicture(m_info, w, h);
    SDL_FRect dst = { r.x, r.y, r.w, r.h };
    SDL_RenderTexture(m_renderer, m_texture, nullptr, &dst);
}

// ------------------------------------------------------------------------------------------------

namespace {

bool AnyInputHeld(const std::vector<SDL_Gamepad*>& pads)
{
    int n = 0;
    const bool* keys = SDL_GetKeyboardState(&n);
    for (int i = 0; keys && i < n; i++)
        if (keys[i])
            return true;
    if (SDL_GetMouseState(nullptr, nullptr) != 0)
        return true;
    for (SDL_Gamepad* p : pads) {
        for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; b++)
            if (SDL_GetGamepadButton(p, (SDL_GamepadButton)b))
                return true;
        if (SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000 || SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16000)
            return true;
    }
    return false;
}

} // namespace

bool PlayMovieSDL3(SDL_Renderer* renderer, std::unique_ptr<IMovieDecoder> decoder, bool audio, bool* skipped)
{
    if (skipped)
        *skipped = false;
    MovieOutputSDL3 out(renderer, audio);
    MoviePlayer player;
    if (!player.Start(std::move(decoder), &out, SDL_GetTicksNS()))
        return false;
    std::vector<SDL_Gamepad*> pads;
    if (SDL_WasInit(SDL_INIT_GAMEPAD)) {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        for (int i = 0; ids && i < count; i++)
            if (SDL_Gamepad* p = SDL_OpenGamepad(ids[i]))
                pads.push_back(p);
        SDL_free(ids);
    }
    IntroSkip skip;
    for (;;) {
        bool quit = false;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT)
                quit = true;
            else if (e.type == SDL_EVENT_GAMEPAD_ADDED && SDL_WasInit(SDL_INIT_GAMEPAD)) {
                if (SDL_Gamepad* p = SDL_OpenGamepad(e.gdevice.which))
                    pads.push_back(p);
            }
        }
        if (quit || RunMovieSkip(skip, AnyInputHeld(pads))) {
            if (skipped)
                *skipped = true;
            player.Skip();
            break;
        }
        if (player.Update(SDL_GetTicksNS()) != MovieState::Playing)
            break;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        out.Render();
        SDL_RenderPresent(renderer);
        SDL_DelayNS(2000000);
    }
    for (SDL_Gamepad* p : pads)
        SDL_CloseGamepad(p);
    return true;
}

} } }
