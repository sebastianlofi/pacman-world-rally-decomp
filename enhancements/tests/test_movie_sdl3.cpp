// SDL3 output of the movie player: texture upload and colour conversion through a software
// renderer, the audio stream, and the blocking play loop (run with SDL_VIDEO_DRIVER=dummy,
// SDL_AUDIO_DRIVER=dummy, SDL_RENDER_DRIVER=software). Synthetic frames only.
#include "movie/Yuv.h"
#include "movie/sdl3/MovieOutputSDL3.h"

#include "movie_fakes.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace pmr::enh::movie;
using movie_test::SyntheticDecoder;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool Near(int a, int b, int tol) { return std::abs(a - b) <= tol; }

// Reads the pixel at (x, y) of the current render target.
static bool ReadPixel(SDL_Renderer* r, int x, int y, uint8_t rgb[3])
{
    SDL_Rect rc = { x, y, 1, 1 };
    SDL_Surface* s = SDL_RenderReadPixels(r, &rc);
    if (!s)
        return false;
    bool ok = SDL_ReadSurfacePixel(s, 0, 0, &rgb[0], &rgb[1], &rgb[2], nullptr);
    SDL_DestroySurface(s);
    return ok;
}

static void TestTexture(SDL_Renderer* r, bool fullRange)
{
    MovieOutputSDL3 out(r, false);
    SyntheticDecoder dec(32, 16, 2, 30, 1, 0, 0);   // Y = 16 + index, Cb 90, Cr 200
    dec.MutableInfo().fullRange = fullRange;
    CHECK(out.Open(dec.Info()));
    CHECK(out.Texture() != nullptr && !out.HasAudio());
    VideoFrame f;
    CHECK(dec.NextFrame(&f));
    CHECK(dec.NextFrame(&f));   // picture 1: Y = 17
    out.ShowFrame(f);
    SDL_SetRenderDrawColor(r, 0, 0, 255, 255);
    SDL_RenderClear(r);
    out.Render();
    // 32x16 (2:1) in a 128x96 output: 128x64 at y = 16, blue bars above and below.
    uint8_t c[3], expect[3];
    YuvPixelToRgb(17, 90, 200, fullRange, expect);
    CHECK(ReadPixel(r, 64, 48, c));
    CHECK(Near(c[0], expect[0], 4) && Near(c[1], expect[1], 4) && Near(c[2], expect[2], 4));
    if (!(Near(c[0], expect[0], 4) && Near(c[1], expect[1], 4) && Near(c[2], expect[2], 4)))
        std::printf("  %s range: SDL %d %d %d, ours %d %d %d\n", fullRange ? "full" : "limited", c[0], c[1], c[2],
                    expect[0], expect[1], expect[2]);
    CHECK(ReadPixel(r, 64, 4, c) && c[0] == 0 && c[1] == 0 && c[2] == 255);
    CHECK(ReadPixel(r, 64, 92, c) && c[2] == 255 && c[0] == 0);
    out.Close();
    CHECK(out.Texture() == nullptr);
}

static void TestAudio()
{
    MovieOutputSDL3 out(nullptr, true);
    SyntheticDecoder dec(16, 16, 1, 30, 1, 44100, 4410);
    CHECK(out.Open(dec.Info()));
    CHECK(out.HasAudio());
    if (out.HasAudio()) {
        int16_t pcm[2 * 1000];
        int n = dec.ReadAudio(pcm, 1000);
        out.QueueAudio(pcm, n);
        CHECK(out.AudioQueuedFrames() + out.AudioPlayedFrames() == 1000);
        CHECK(out.AudioPlayedFrames() >= 0 && out.AudioQueuedFrames() <= 1000);
        out.PauseAudio(true);
        out.PauseAudio(false);
    }
    out.Close();
    CHECK(!out.HasAudio() && out.AudioQueuedFrames() == 0);
}

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        std::printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* w = nullptr;
    SDL_Renderer* r = nullptr;
    CHECK(SDL_CreateWindowAndRenderer("movie test", 128, 96, 0, &w, &r));
    if (r) {
        TestTexture(r, true);
        TestTexture(r, false);

        // The blocking loop plays a short silent movie to its end (nothing held, nothing pressed).
        bool skipped = true;
        uint64_t t0 = SDL_GetTicksNS();
        CHECK(PlayMovieSDL3(r, std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(32, 16, 6, 100, 1, 0, 0)), false, &skipped));
        CHECK(!skipped);
        CHECK(SDL_GetTicksNS() - t0 >= 50000000ull);   // six pictures at 100 fps: 60 ms
        // A movie that cannot open reports false.
        CHECK(!PlayMovieSDL3(r, std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(0, 0, 1, 30, 1, 0, 0)), false, &skipped));
    }
    TestAudio();
    if (r)
        SDL_DestroyRenderer(r);
    if (w)
        SDL_DestroyWindow(w);
    SDL_Quit();
    std::printf("pmr_enh_movie_sdl3_tests: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
