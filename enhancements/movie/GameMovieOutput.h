// The movie output inside the running game (movie-player hook, hooks/16-movie-player.patch).
//
// The game draws with OpenGL 1.x on the SDL3 window's context, so the picture cannot go to an
// SDL_Renderer texture like the standalone player (movie/sdl3/MovieOutputSDL3.h). Instead:
//   - ShowFrame converts the due picture to RGBA (movie/Yuv.h) and keeps it;
//   - Draw, called from hooks::Present right before the swap, uploads it to a texture of its own
//     and draws it over the finished frame: black over the whole drawable, then the picture as
//     large as fits with its aspect (FitPicture), through the same GL 1.x entry-point table as the
//     prompt glyphs (gfx/PromptGlyphDraw.h), every state it touches restored;
//   - sound goes to another output (`sound`: the SDL3 audio stream of MovieOutputSDL3 with no
//     renderer), which is then the movie's clock; without one the movie runs on the caller's clock,
//     silent.
// No SDL here, so tests record the GL calls.
#pragma once

#include "gfx/PromptGlyphDraw.h"
#include "movie/MoviePlayer.h"

#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace movie {

class GameMovieOutput : public IMovieOutput
{
public:
    explicit GameMovieOutput(IMovieOutput* sound = nullptr) : m_sound(sound) {}

    bool Open(const MovieInfo& info) override;
    void Close() override;
    void ShowFrame(const VideoFrame& f) override;
    bool HasAudio() const override { return m_soundOpen && m_sound->HasAudio(); }
    void QueueAudio(const int16_t* pcm, int frames) override;
    int64_t AudioQueuedFrames() const override;
    int64_t AudioPlayedFrames() const override;
    void PauseAudio(bool paused) override;

    // True between Open and Close: the movie covers the frame (black until the first picture).
    bool Active() const { return m_open; }
    // Draws over the finished frame (drawable pixels). Nothing when not Active.
    void Draw(const PromptGlyphGl& gl, int width, int height);
    // The GL context went away: upload into a new texture next time.
    void ResetGl() { m_texture = 0; m_uploaded = false; }

    const std::vector<uint8_t>& Rgba() const { return m_rgba; }
    int FrameWidth() const { return m_w; }
    int FrameHeight() const { return m_h; }

private:
    IMovieOutput* m_sound;
    bool m_soundOpen = false;
    bool m_open = false;
    MovieInfo m_info;
    std::vector<uint8_t> m_rgba;
    int m_w = 0, m_h = 0;
    bool m_have = false;        // a picture has been shown
    bool m_uploaded = false;    // m_rgba is in the texture
    unsigned m_texture = 0;
};

} } }
