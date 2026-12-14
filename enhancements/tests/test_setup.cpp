// The setup screen without a display (SDL dummy video driver, software renderer): drop / pick a
// synthetic copy, import it, start; keyboard and gamepad-style navigation; the first-launch
// helpers. Synthetic data only.
#include "setup/FirstLaunch.h"
#include "setup/SetupScreen.h"

#include "import_fixtures.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

using namespace pmr::enh;
using namespace pmr::enh::import;
using namespace pmr::enh::setup;
namespace fs = std::filesystem;

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static void Pump(SetupScreen& s, int maxMs = 20000)
{
    auto start = std::chrono::steady_clock::now();
    do {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            s.HandleEvent(e);
        s.Update();
        s.Render();
        if (!s.Busy())
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    } while (std::chrono::steady_clock::now() - start < std::chrono::milliseconds(maxMs));
    s.Update();
    s.Render();
}

static SDL_Event Key(SDL_Keycode k)
{
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = k;
    e.key.down = true;
    return e;
}

static void TestFirstLaunchImport()
{
    std::string pc = fixtures::TempDir("setup_pc");
    fixtures::WriteTree(pc, fixtures::ReleaseFiles(Platform::Pc));
    std::string psp = fixtures::TempDir("setup_psp");
    fixtures::WriteTree(psp, fixtures::ReleaseFiles(Platform::Psp));
    std::string ud = fixtures::TempDir("setup_ud");

    SetupOptions opt;
    opt.userData = ud;
    SetupScreen s(opt);
    std::string err;
    bool ok = s.Init(&err);
    CHECK(ok);
    if (!ok) {
        std::printf("setup window: %s\n", err.c_str());
        return;
    }
    Pump(s);
    CHECK(s.GetState() == SetupScreen::State::Sources && s.Outcome() == SetupOutcome::Running);
    // Import is not possible yet: pressing it does nothing.
    s.Press(SetupScreen::kImport);
    CHECK(s.GetState() == SetupScreen::State::Sources);

    // A PSP folder dropped first: placed in the PSP slot, but the PC data is still needed.
    SDL_Event drop;
    SDL_zero(drop);
    drop.type = SDL_EVENT_DROP_FILE;
    drop.drop.data = psp.c_str();
    s.HandleEvent(drop);
    Pump(s);
    CHECK(s.AddedPlatforms().size() == 1 && s.AddedPlatforms()[0] == Platform::Psp);
    s.Press(SetupScreen::kImport);
    CHECK(s.GetState() == SetupScreen::State::Sources);

    // Something that is not a game: a message, no slot.
    s.AddPath(fixtures::TempDir("setup_empty"));
    Pump(s);
    CHECK(!s.Message().empty() && s.AddedPlatforms().size() == 1);
    // A GameCube copy: refused with the clear message, no slot (only PC and PSP slots exist).
    std::string gc = fixtures::TempDir("setup_gc");
    fixtures::WriteTree(gc, { { "files/Intrface.xgc", fixtures::Content("xgc") }, { "files/movies/NGC/Intro.thp", fixtures::Content("thp") } });
    s.AddPath(gc);
    Pump(s);
    CHECK(s.Message().find(import::kUnsupportedConsoleMessage) != std::string::npos && s.AddedPlatforms().size() == 1);

    // The PC folder; then Import, run to the end.
    s.AddPath(pc);
    Pump(s);
    CHECK(s.AddedPlatforms().size() == 2);
    s.Press(SetupScreen::kImport);
    CHECK(s.GetState() == SetupScreen::State::Importing);
    Pump(s);
    CHECK(s.GetState() == SetupScreen::State::Done && s.LastResult().ok);
    CHECK(s.LastResult().manifest.content.Has(ContentItem::PcBase) && s.LastResult().manifest.content.Has(ContentItem::PspLanguages));
    // No FFmpeg: the intro movie is pending and not shown at all (no line, no hint).
    CHECK(s.LastResult().manifest.content.Status(ContentItem::IntroMovie) == ItemStatus::PendingConverter && s.Hidden(ContentItem::IntroMovie));
    CHECK(!s.Hidden(ContentItem::PspLanguages));
    s.Render();
    // Enter activates the focused "Start the game".
    s.HandleEvent(Key(SDLK_RETURN));
    CHECK(s.Outcome() == SetupOutcome::StartGame);

    ImportPaths paths{ ud };
    CHECK(DecideLaunch(paths).action == LaunchAction::Game);
    // The game side: the content set is published to the hooks.
    import::Manifest m;
    CHECK(LoadContent(ud, &m) && Content::Has(ContentItem::Mappy) && !Content::Has(ContentItem::SubterraneanSpeedway));
    Content::SetCurrent(ContentSet());
}

static void TestManageAndQuit()
{
    std::string ud = fixtures::TempDir("setup_ud_manage");
    // First launch, Escape: quits.
    {
        SetupOptions opt;
        opt.userData = ud;
        SetupScreen s(opt);
        if (!s.Init())
            return;
        s.Render();
        s.HandleEvent(Key(SDLK_ESCAPE));
        CHECK(s.Outcome() == SetupOutcome::Quit);
    }
    // Manage mode over an installed copy: "Back to game" returns to the game.
    std::string pc = fixtures::TempDir("setup_pc2");
    fixtures::WriteTree(pc, fixtures::ReleaseFiles(Platform::Pc));
    ImportPaths paths{ ud };
    CHECK(RunImport(paths, { Identify(pc) }).ok);
    {
        SetupOptions opt;
        opt.userData = ud;
        opt.mode = SetupMode::Manage;
        SetupScreen s(opt);
        if (!s.Init())
            return;
        Pump(s);
        // Keyboard navigation moves over enabled buttons only and wraps.
        for (int i = 0; i < 12; i++)
            s.HandleEvent(Key(SDLK_TAB));
        s.HandleEvent(Key(SDLK_ESCAPE));
        CHECK(s.Outcome() == SetupOutcome::StartGame);
    }
    // Closing the window in manage mode also returns to the game.
    {
        SetupOptions opt;
        opt.userData = ud;
        opt.mode = SetupMode::Manage;
        SetupScreen s(opt);
        if (!s.Init())
            return;
        SDL_Event q;
        SDL_zero(q);
        q.type = SDL_EVENT_QUIT;
        s.HandleEvent(q);
        CHECK(s.Outcome() == SetupOutcome::StartGame);
    }
}

static void TestHelpers()
{
    CHECK(SetupRequested("--setup"));
    CHECK(!SetupRequested(""));
    CHECK(!SetupRequested(nullptr));
    std::string ud = fixtures::TempDir("setup_env");
#ifdef _WIN32
    _putenv_s("PMR_USER_DATA", ud.c_str());
#else
    setenv("PMR_USER_DATA", ud.c_str(), 1);
#endif
    CHECK(DefaultUserDataPath() == ud);
#ifdef _WIN32
    _putenv_s("PMR_USER_DATA", "");
#else
    unsetenv("PMR_USER_DATA");
#endif
    // (DefaultUserDataPath without the override would create the real per-user folder; not called here.)
    CHECK(!LoadContent(fixtures::TempDir("setup_none")) && !Content::Has(ContentItem::PcBase));
}

// The intro movie converter needs the player's own FFmpeg; these tests never run the real one.
static bool NoFFmpeg(std::string* waitingFor)
{
    if (waitingFor)
        *waitingFor = "synthetic: no FFmpeg";
    return false;
}
static bool FFmpegThere(std::string*) { return true; }

static void TestMovieShownWithFFmpeg()
{
    SetupOptions opt;
    opt.userData = fixtures::TempDir("setup_ud_ffmpeg");
    {
        SetupScreen s(opt);
        CHECK(s.Hidden(ContentItem::IntroMovie));
    }
    import::SetConverterReady(ContentItem::IntroMovie, &FFmpegThere);
    {
        SetupScreen s(opt);
        CHECK(!s.Hidden(ContentItem::IntroMovie));
    }
    import::SetConverterReady(ContentItem::IntroMovie, &NoFFmpeg);
}

int main()
{
    import::SetConverterReady(ContentItem::IntroMovie, &NoFFmpeg);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    TestFirstLaunchImport();
    TestManageAndQuit();
    TestHelpers();
    TestMovieShownWithFFmpeg();
    SDL_Quit();
    fixtures::CleanUp();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
