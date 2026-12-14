// SDL3 output of the movie player (movie/MoviePlayer.h): pictures go to a streaming Y'CbCr texture
// (SDL converts with the movie's colour space, BT.601 full range for the PSP intro), sound to an
// SDL audio stream on the default playback device (its own logical device, so it plays beside the
// game's mixer, audio/Mixer.h). Needs SDL_INIT_VIDEO for the texture and SDL_INIT_AUDIO for sound;
// without an audio device the movie runs on the wall clock, silent.
// In the game the sound follows the Music volume setting (SetGain: game/AudioVolume.h's gain, applied by SDL to the
// stream); MeasureLevels adds a post-mix meter on the movie's own logical device (developer log: what was played).
#pragma once

#include "movie/MoviePlayer.h"

struct SDL_Renderer;
struct SDL_Texture;
struct SDL_AudioStream;

namespace pmr { namespace enh { namespace movie {

class MovieOutputSDL3 : public IMovieOutput
{
public:
    // `renderer` may be null (sound only); `audio` = open a playback stream.
    MovieOutputSDL3(SDL_Renderer* renderer, bool audio) : m_renderer(renderer), m_wantAudio(audio) {}
    ~MovieOutputSDL3() override;

    bool Open(const MovieInfo& info) override;
    void Close() override;
    void ShowFrame(const VideoFrame& f) override;
    bool HasAudio() const override { return m_stream != nullptr; }
    void QueueAudio(const int16_t* pcm, int frames) override;
    int64_t AudioQueuedFrames() const override;
    int64_t AudioPlayedFrames() const override;
    void PauseAudio(bool paused) override;

    // Amplitude gain of the movie's sound (1.0 = as decoded, clamped to 0..1); kept across Open / Close.
    void SetGain(float gain);
    float Gain() const { return m_gain; }
    // Meter what the movie's device mixes (after the gain) from the next Open on: sum of squares, peak, samples.
    void MeasureLevels(bool on) { m_measure = on; }
    struct Levels { double sumSquares = 0; float peak = 0; long long samples = 0; };
    Levels TakeLevels();   // since the last call (or Open), then reset

    // Draws the current picture letterboxed into the renderer's output (call between the clear and
    // SDL_RenderPresent). Nothing before the first picture.
    void Render();
    SDL_Texture* Texture() const { return m_texture; }

private:
    SDL_Renderer* m_renderer;
    bool m_wantAudio;
    MovieInfo m_info;
    SDL_Texture* m_texture = nullptr;
    bool m_haveFrame = false;
    SDL_AudioStream* m_stream = nullptr;
    int m_bytesPerFrame = 0;
    int64_t m_putFrames = 0;
    float m_gain = 1.0f;
    bool m_measure = false;
    struct Meter;
    Meter* m_meter = nullptr;   // allocated on the first measured Open, lives with this object
};

// Plays a movie in `renderer`'s window until it ends or any key, mouse button or gamepad button is
// pressed (a button already held at the start does not count). Pumps SDL events itself; a quit
// request also stops. For before the game loop and for tools; in the game, State_Movie drives
// EnhancedFMVideo instead. Returns false if the movie could not start.
bool PlayMovieSDL3(SDL_Renderer* renderer, std::unique_ptr<IMovieDecoder> decoder, bool audio, bool* skipped = nullptr);

} } }
