// Tests for the in-game movie output (movie/GameMovieOutput.h, the movie-player hook): picture to
// RGBA in a power-of-two buffer, sound forwarded to another output, a missing movie shows nothing.
// Synthetic data only.
#include "game/HookApi.h"
#include "game/IntroSkip.h"
#include "movie/GameMovieOutput.h"
#include "movie/MoviePlayer.h"

#include "movie_fakes.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using namespace pmr::enh;
using namespace pmr::enh::movie;
using movie_test::FakeOutput;
using movie_test::SyntheticDecoder;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

// The in-game output (movie-player hook): picture to RGBA in a power-of-two buffer, sound forwarded.
static void TestGameMovieOutput()
{
    FakeOutput sound;
    sound.audio = true;
    GameMovieOutput out(&sound);
    MovieInfo info;
    info.width = 480;
    info.height = 272;
    info.audioRate = 44100;
    info.audioChannels = 2;
    CHECK(!out.Active() && out.Open(info) && out.Active() && sound.open && out.HasAudio());
    CHECK(out.FrameWidth() == 512 && out.FrameHeight() == 512 && out.Rgba().size() == 512u * 512u * 4u);
    std::vector<uint8_t> y(480 * 272, 255), u(240 * 136, 128), v(240 * 136, 128);
    VideoFrame f;
    f.width = 480;
    f.height = 272;
    f.y = y.data();
    f.u = u.data();
    f.v = v.data();
    f.strideY = 480;
    f.strideU = f.strideV = 240;
    out.ShowFrame(f);
    CHECK(out.Rgba()[0] == 255 && out.Rgba()[3] == 255 && out.Rgba()[(479 * 4)] == 255 && out.Rgba()[480 * 4] == 0);
    int16_t pcm[4] = { 1, 2, 3, 4 };
    out.QueueAudio(pcm, 2);
    CHECK(sound.pcm.size() == 2 && out.AudioQueuedFrames() == 2);
    PromptGlyphGl none;   // no GL table: nothing drawn, no crash
    out.Draw(none, 640, 480);
    out.Close();
    CHECK(!out.Active() && !sound.open);
    // Silent movie: no sound output opened, the caller's clock runs it.
    info.audioRate = 0;
    info.audioChannels = 0;
    CHECK(out.Open(info) && !out.HasAudio() && !sound.open);
    out.Close();
    // Through EnhancedFMVideo: a missing movie shows nothing (the output never opens).
    uint64_t now = 0;
    GameMovieOutput game(nullptr);
    EnhancedFMVideo fm([](const std::string&) { return std::unique_ptr<IMovieDecoder>(); }, &game, [&]() { return now; });
    CHECK(fm.InitMovie("Intro", 0.0f, 1, 0) && fm.Heartbeat() == 3 && !game.Active());
}

// State_Movie (0x0041C600 / 0x0041C740 / 0x0041C7C0 / 0x0041C640) as the enhanced build compiles it: the movie-skip hook
// (any button through hooks::SkipRequested joins Interface Accept) and the movie-player hooks (FMVideo is
// EnhancedFMVideo; ReleaseMovie stops it). The movie list is the game's comma-separated SetMovieToPlay string.
struct StateMovie
{
    EnhancedFMVideo* fm;
    std::vector<std::string> list;
    size_t listPos = 0;
    unsigned char m_wait = 0;   // u8, as in the game
    bool done = false;
    int frames = 0;

    const char* Next() { return listPos < list.size() ? list[listPos++].c_str() : nullptr; }
    void Initialize()
    {
        listPos = 0;
        fm->InitMovie(Next(), 1.0f, 1, 0);
        m_wait = 0;
    }
    void Heartbeat(bool accept)
    {
        if (done)
            return;
        frames++;
        bool skip = accept || hooks::SkipRequested(3, (unsigned)(size_t)this);
        int st = fm->Heartbeat();
        bool settled = st == 3 || st == 0;
        if (!settled) {
            if (skip) {
                if (m_wait <= 10) {
                    m_wait = 0;
                    return;
                }
            } else {
                m_wait++;
                return;
            }
        }
        const char* movie = Next();
        fm->ReleaseMovie();   // the movie-player hook's MovieRelease
        if (movie) {
            m_wait = 0;
            fm->InitMovie(movie, 1.0f, 1, 0);
            return;
        }
        done = true;   // ShowError: back to the state it came from
    }
};

// The PSP intro (16-movie-player) during boot and after it, with the runtime's frame order: the input pump's
// IntroSkip::Update first (RuntimeSDL3 PumpEvents), then the game tick (State_Movie::Heartbeat). A 10 s synthetic
// movie (no PSP extras needed) behind the same EnhancedFMVideo set-up as RuntimeSDL3 FMVideo(): the boot latch as
// its skip-at-start test.
static void TestIntroMovieSkip()
{
    IntroSkip& skip = GetIntroSkip();
    uint64_t now = 0;
    int opened = 0;
    auto opener = [&](const std::string& name) -> std::unique_ptr<IMovieDecoder> {
        opened++;
        if (name != "Intro" && name != "Intro2")
            return nullptr;
        return std::unique_ptr<IMovieDecoder>(new SyntheticDecoder(16, 8, 300, 30, 1, 0, 0));
    };
    FakeOutput out;
    EnhancedFMVideo fm(opener, &out, [&]() { return now; }, [&]() { return skip.BootSkipLatched(); });
    unsigned id = 0;
    auto frame = [&](StateMovie& m, bool down) {
        now += 16666667;   // 60 Hz
        skip.Update(down, &id);
        m.Heartbeat(false);
    };

    // 1. No press during boot: both movies play to their end (10 s each), nothing is cut.
    skip = IntroSkip();
    {
        StateMovie m{ &fm, { "Intro", "Intro2" } };
        m.Initialize();
        CHECK(fm.Playing() && out.open);
        for (int i = 0; i < 1300 && !m.done; i++)
            frame(m, false);
        CHECK(m.done && out.opens == 2 && out.shownY.size() == 600 && !out.open && !skip.BootSkipLatched());
    }
    // 2. A press during the logos, before the movie state starts: the movies are not opened at all (no picture, no
    //    sound for State_Movie's first 11 frames) and the state ends on its first two frames, one per list entry.
    skip = IntroSkip();
    out = FakeOutput();
    opened = 0;
    {
        StateMovie m{ &fm, { "Intro", "Intro2" } };
        for (bool down : { false, true, false })   // the logo screens: arm, press (latch), release
            skip.Update(down, &id);
        CHECK(skip.BootSkipLatched());
        m.Initialize();
        CHECK(!fm.Playing() && fm.Heartbeat() == 3);
        for (int i = 0; i < 20 && !m.done; i++)
            frame(m, false);
        CHECK(m.done && m.frames == 2 && opened == 0 && out.opens == 0 && out.shownY.empty());
    }
    // 3. A press while the movie plays (boot, nothing latched before): it latches; State_Movie takes the skip after its
    //    10-frame guard, so the first movie ends 12 frames after the press and the second is never opened.
    skip = IntroSkip();
    out = FakeOutput();
    opened = 0;
    {
        StateMovie m{ &fm, { "Intro", "Intro2" } };
        m.Initialize();
        for (int i = 0; i < 30; i++)
            frame(m, false);
        CHECK(fm.Playing() && !m.done);
        frame(m, true);   // the press
        CHECK(skip.BootSkipLatched());
        int after = 1;
        for (; after < 40 && !m.done; after++)
            frame(m, after < 4);   // held for a few frames, then released
        CHECK(m.done && after <= 14 && opened == 1 && out.opens == 1 && out.closes == 1 && !out.open);
        CHECK(out.shownY.size() < 30 * 30 / 60 + 14);   // the first second at most: not the 10 s movie
    }
    // 4. After the title screen (boot over): a press in the movie's first 10 frames is the original's ignored skip; a
    //    later press ends the movie playing then, the next one of the list plays (nothing is latched after boot).
    skip = IntroSkip();
    skip.OnTitleScreen();
    out = FakeOutput();
    opened = 0;
    {
        StateMovie m{ &fm, { "Intro", "Intro2" } };
        m.Initialize();
        for (int i = 0; i < 3; i++)
            frame(m, false);
        frame(m, true);   // frame 4: m_wait <= 10, the skip only restarts State_Movie's count
        frame(m, false);
        CHECK(fm.Playing() && opened == 1 && !skip.BootSkipLatched());
        for (int i = 0; i < 20; i++)
            frame(m, false);
        frame(m, true);   // ends "Intro"
        frame(m, false);
        CHECK(fm.Playing() && opened == 2 && out.opens == 2 && !m.done);   // "Intro2" plays
        for (int i = 0; i < 1000 && !m.done; i++)
            frame(m, false);
        CHECK(m.done && !out.open);
    }
    skip = IntroSkip();
}

int main()
{
    TestGameMovieOutput();
    TestIntroMovieSkip();
    std::printf("pmr_enh_movie_game_tests: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
