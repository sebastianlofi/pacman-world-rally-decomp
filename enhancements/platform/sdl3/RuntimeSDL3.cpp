// Platform part of game/HookApi.h: what the game's hook points call when it runs on SDL3.
//
// One runtime per process: the SDL3 platform (window, GL, events, time, paths), the gamepads,
// the enhancement settings and the files they live in. Start-up order (hooks::Startup, called by
// WinMain_47CF20 in place of its D3D8 / colour-depth / sticky-keys checks):
//   1. SDL3; the game's files go to the user data folder (common/Paths.h SaveLayout; saves from the
//      documents folder, where the original keeps them, are copied over on the first start);
//   2. enhancements.ini (next to Settings.ini) -> Settings();
//   3. the player's game folder (GameDir, PMR_GAME_DIR, working folder, executable folder) becomes
//      the working folder, as the original expects;
//   4. Settings.ini: [Display Settings] and all [ButtonMap ...] sections written from the settings
//      (there is no launcher), other content kept;
//   5. gamepads, resolution list for the Options menu, frame cap.
#include "game/HookApi.h"

#include "audio/Fsound.h"
#include "common/Ini.h"
#include "common/Paths.h"
#include "display/Resolution.h"
#include "game/DisplayConfirm.h"
#include "game/DisplayHooks.h"
#include "game/AudioVolume.h"
#include "game/Content.h"
#include "game/ControlsScreen.h"
#include "game/DevLog.h"
#include "game/FrameTiming.h"
#include "game/HookState.h"
#include "game/HudHooks.h"
#include "display/HudLayout.h"
#include "game/Interpolation.h"
#include "game/IntroSkip.h"
#include "game/OptionsMenu.h"
#include "game/OptionsPages.h"
#include "game/PadJoin.h"
#include "game/Settings.h"
#include "gfx/Glu.h"
#include "gfx/LightFont.h"
#include "gfx/OverlayCanvas.h"
#include "gfx/OverlayText.h"
#include "gfx/PromptGlyphDraw.h"
#include "input/EngineInput.h"
#include "input/GlyphAtlasLoad.h"
#include "input/PromptText.h"
#include "input/sdl3/GamepadsSDL3.h"
#if PMR_ENH_DEVELOPER
#include "input/sdl3/ScriptedInputSDL3.h"
#include "audio/WavCapture.h"
#endif
#include "movie/GameMovieOutput.h"
#include "movie/MovieFile.h"
#include "movie/sdl3/MovieOutputSDL3.h"
#include "platform/sdl3/GameRendererSDL3.h"
#include "platform/sdl3/PlatformSDL3.h"
#include "setup/FirstLaunch.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh {

static_assert((int)SDL_SCANCODE_RETURN == 40 && (int)SDL_SCANCODE_ESCAPE == 41 && (int)SDL_SCANCODE_KP_ENTER == 88 &&
              (int)SDL_SCANCODE_LCTRL == 224 && (int)SDL_SCANCODE_RGUI == 231,
              "input/EngineInput.cpp key table uses USB HID usages = SDL_Scancode values");

namespace {

const char* const kGameFolder = "Pac-Man World Rally";   // the original's folder under the save root

struct Runtime
{
    platform::PlatformSDL3 platform;
    GamepadsSDL3 pads;
    bool started = false;
    bool windowOpen = false;
    std::string saveRoot;          // the user data folder's parent (what SetSaveRoot_4762D0 receives)
    std::string configDir;         // <saveRoot>/Pac-Man World Rally = the user data folder
    std::string enhancementsIni;
    std::string settingsIni;
    MsAccumulator frameMs;
    FrameLimiter limiter;
    uint64_t frameStart = 0;
    // Fixed logic step (Frame Rate Limit Off / above 60, FrameTiming.h LogicClock): the logic clock, whether it runs,
    // its step (Game +0x19C) and whether this loop's frame runs the logic (Game::Loop's game-loop hook asks).
    LogicClock logic;
    bool fixedLogic = false;
    uint64_t logicTickNs = 17000000ull;
    bool logicFrame = true;
    uint32_t logicStep = 0;                 // logic frames so far (the fixed step), for game/Interpolation.h
    bool presented = false;        // a frame was presented since the last PumpEvents (HUD anchors count drawn frames)
    SaveDebouncer saver;
    bool keyboardAnyDown = false;
    bool skipAnyDown = false;               // any key / button down since IntroSkip was updated last
    CaptureRelease captureRelease; // after a rebinding / device capture: no menu input until every key is up
    PadRouting routing;            // which pad slot feeds which player's engine pad device
    GlyphAtlas glyphAtlas;         // <user data>/glyphs/atlas.png (glyph-resolve)
    PromptGlyphGl promptGl;
    PromptGlyphRenderer promptDraw;
    OverlayTextRenderer overlayDraw;   // "Keep these settings?" (game/DisplayConfirm.h)
    OverlayCanvasRenderer canvasDraw;  // the Controls screen (game/ControlsScreen.h)
    OverlayCanvas canvas;
    std::vector<std::pair<int, bool>> screenKeys;   // this frame's key presses (scancode, repeat) for the Controls screen
    controls::HoldRepeat padRepeat[kMaxPadSlots][4];   // its D-pad / stick directions per controller
    std::string controlsLogged, controlsEventLogged;  // the developer menu log's last layout / event line
    OverlayCanvas toastCanvas;         // the controller toasts (game/PadJoin.h)
    unsigned joinEventsLogged = 0;     // their developer menu log: events, live menu pages, toasts drawn
    size_t menusLogged = (size_t)-1;
    uint64_t menuSince = 0;            // since when a menu page is live (0 = none)
    std::string toastsLogged;
    std::string popupLogged;           // its countdown line last written to the developer menu log
    // The button images last written to the developer menu log: their count and first image's corner, and that
    // corner on the previous frame (a line when the count changes and when the images come to rest).
    size_t glyphsLogged = 0;
    float glyphLoggedAt[2] = {}, glyphPrevAt[2] = {};
    // movie-player: the intro movie behind the game's FMVideo (sound on its own SDL audio stream,
    // the picture drawn over the frame in Present).
    movie::MovieOutputSDL3 movieSound{ nullptr, true };
    movie::GameMovieOutput movieOut{ &movieSound };
    std::unique_ptr<movie::EnhancedFMVideo> fmv;
    int moviePresents = 0;         // frames the movie-player presented for the movie playing now
    long long movieSoundFrames = 0;    // sound frames the movie's audio stream played (its clock), for the log
    uint64_t movieStartNs = 0;
#if PMR_ENH_DEVELOPER
    ScriptedInputSDL3 script;      // PMR_ENH_INPUT_SCRIPT (developer builds only)
#endif
};

Runtime& R()
{
    static Runtime r;
    return r;
}

uint64_t NowMs()
{
    return SDL_GetTicks();
}

void SaveAll()
{
    Runtime& r = R();
    Ini enh;
    enh.Load(r.enhancementsIni);
    SaveSettings(Settings(), &enh);
    enh.Save(r.enhancementsIni);
    Ini game;
    game.Load(r.settingsIni);
    MirrorToGameSettingsIni(Settings(), &game);
    game.Save(r.settingsIni);
}

// An explicitly configured game folder (GameDir in enhancements.ini, PMR_GAME_DIR): developer
// use, skips the setup screen.
std::string ExplicitGameDir()
{
    std::vector<std::string> c;
    if (!Settings().gameDir.empty())
        c.push_back(Settings().gameDir);
    if (const char* env = std::getenv("PMR_GAME_DIR"))
        c.push_back(env);
    return FindGameDataDir(c);
}

// The game data: the configured folder, else the first-launch flow (setup/FirstLaunch.h): on the
// first start the "Add your game" setup screen imports the player's copy into the user-data
// folder; later starts go straight on with <user data>/game. Empty if the player quit.
std::string FindGameDir(const char* cmdLine)
{
    Runtime& r = R();
    std::string dir = ExplicitGameDir();
    if (!dir.empty()) {
        if (!setup::LoadContent(r.platform.UserDataPath())) {
            ContentSet pcOnly;   // no manifest: the PC data alone
            pcOnly.SetPcBase(ItemStatus::Ready);
            Content::SetCurrent(pcOnly);
        }
        return dir;
    }
    setup::FirstLaunchResult first = setup::RunFirstLaunch(r.platform.UserDataPath(), cmdLine);
    return first.startGame ? FindGameDataDir({ first.gameDir }) : std::string();
}

// The pads of all players (PadState per slot, for RoutePads).
void PadStates(PadState out[kMaxLocalPlayers])
{
    Runtime& r = R();
    for (int i = 0; i < kMaxLocalPlayers; i++)
        out[i] = i < kMaxPadSlots ? r.pads.State(i) : PadState();
}

void UpdateRouting()
{
    PadState pads[kMaxLocalPlayers];
    PadStates(pads);
    R().routing = RoutePads(Settings().devices, pads, &R().routing);   // Auto players keep their controllers
}

void UpdatePromptGlyphs()
{
    Runtime& r = R();
    const EnhancedSettings& s = Settings();
    for (int p = 0; p < hookstate::kMaxPromptPlayers && p < kMaxLocalPlayers; p++) {
        // A player with a connected controller sees its buttons, else their own keys; a player without usable keys
        // (players 2-4 start unbound) sees the buttons of the controller they may plug in (input/Bindings.h).
        int slot = r.routing.slot[p];
        if (slot >= 0) {
            hookstate::SetPromptGlyphs(p, PromptGlyphsForPad(s.gamepad[p], r.pads.State(slot), s.nintendoLayout));
        } else if (PromptsShowController(s.devices[p], s.keyboard[p], false)) {
            PadState generic;
            generic.info.family = ControllerFamily::Xbox;
            hookstate::SetPromptGlyphs(p, PromptGlyphsForPad(s.gamepad[p], generic, s.nintendoLayout));
        } else {
            hookstate::SetPromptGlyphs(p, PromptGlyphsForKeyboard(s.keyboard[p]));
        }
    }
}

void SetVsync(int interval);

// Options > Enhancements > Game Files (options::kManageContent, front end): the game-files screen in its own window
// (setup/FirstLaunch.h ManageGameContent: shows what is installed, adds a PSP copy later). The game waits: its window
// is hidden and its sound paused until the screen closes; then the content set and what start-up derives from it
// (the PSP languages and font sheets, hookstate::SetContentRoot) are loaded again.
void ManageContent()
{
    Runtime& r = R();
    // Developer runs with a hidden window (PMR_ENH_HIDDEN) keep it hidden.
    SDL_Window* w = std::getenv("PMR_ENH_HIDDEN") ? nullptr : r.platform.Window();
    r.platform.PauseAudio(true);
    if (w)
        SDL_HideWindow(w);
    bool changed = setup::ManageGameContent(r.platform.UserDataPath());
    std::string root = hookstate::ContentRoot();
    hookstate::SetContentRoot(std::string());   // the language tables and font sheets are read again
    hookstate::SetContentRoot(root);
    if (w) {
        SDL_ShowWindow(w);
        SDL_RaiseWindow(w);
    }
    r.platform.PauseAudio(false);
    SDL_Log("pmr: game files screen closed (%s)", changed ? "content changed" : "no change");
}

void ApplyPending()
{
    Runtime& r = R();
    options::Pending p = options::TakePending();
    EnhancedSettings& s = Settings();
    if (p.manageContent && r.windowOpen)
        ManageContent();
    if (p.controlsScreen && r.windowOpen && !controls::Screen().IsOpen()) {
        controls::Screen().Open(NowMs());
        options_pages::MenuLog("controls: screen opened");
    }
    if (p.display && r.windowOpen) {
        GetDisplayHooks().ApplyWindowMode(r.platform, s.windowMode, s.width, s.height);
        GetDisplayHooks().Reapply();   // projection and 2D scales follow settings, not only the size
        // Window mode, resolution, HUD size: "Keep these settings?" (reverts after 15 s).
        GetDisplayConfirm().Applied(DisplaySnapshot::From(s), NowMs());
    }
    if (p.vsync)
        SetVsync(s.vsync);
    if (p.frameCap)
        r.limiter.SetCap(s.frameCap);
    r.pads.SetFaceMapping(s.nintendoLayout);
    if (p.devices)
        UpdateRouting();
    if (p.bindings || p.dirty || p.devices)
        UpdatePromptGlyphs();
    if (p.dirty || p.bindings)
        r.saver.MarkDirty(NowMs());
    // Rebound controls reach the engine's button maps within a quarter second: hook set 14's Game::Loop
    // check (hooks::TakeButtonMapReload, game/SplitScreen.cpp) reloads them when the bindings change.
    if (r.saver.ShouldSave(NowMs()))
        SaveAll();
}

void FeedGamepadCapture()
{
    Runtime& r = R();
    const options::CaptureTarget& t = options::CurrentCapture();
    if (!t.active || t.device != DeviceKind::Gamepad)
        return;
    int slot = r.routing.slot[t.set];   // the controller of the player being rebound
    if (slot < 0)
        return;
    const PadState& s = r.pads.State(slot);
    if (!s.connected)
        return;
    Binding b;
    for (int i = 0; i < kPadButtonCount; i++)
        if (r.pads.NewlyPressed(slot, (PadButton)i)) {
            // Store the binding in Xbox positions: undo the face mapping of this pad.
            PadButton logical = (PadButton)i;
            for (int f = 0; f < 4; f++)
                if (ApplyFaceMapping((PadButton)f, s.info.family, r.pads.GetFaceMapping()) == (PadButton)i)
                    logical = (PadButton)f;
            if (options::Capture().OnButton(logical, &b)) {
                options::FinishCapture(b);
                return;
            }
        }
    for (int a = 0; a < (int)PadAxis::LeftTrigger; a++) {
        float now = s.axes[a], before = r.pads.Previous(slot).axes[a];
        if ((now > 0.6f || now < -0.6f) && before > -0.6f && before < 0.6f && options::Capture().OnAxis((PadAxis)a, now, &b)) {
            options::FinishCapture(b);
            return;
        }
    }
}

// What the Controls screen knows about the controllers this frame.
controls::DeviceView ScreenDevices()
{
    Runtime& r = R();
    controls::DeviceView dv;
    for (int i = 0; i < kMaxLocalPlayers && i < kMaxPadSlots; i++) {
        const PadState& p = r.pads.State(i);
        dv.pads[i].connected = p.connected;
        dv.pads[i].name = p.name;
        dv.pads[i].info = p.info;
        for (int f = 0; f < 4; f++)
            dv.pads[i].faceLabels[f] = p.faceLabels[f];
        dv.routed[i] = r.routing.slot[i];
    }
    dv.faceMapping = r.pads.GetFaceMapping();
    return dv;
}

// The pressed physical button in Xbox positions (the face mapping undone, as bindings store it).
PadButton XboxPosition(int slot, PadButton physical)
{
    Runtime& r = R();
    for (int f = 0; f < 4; f++)
        if (ApplyFaceMapping((PadButton)f, r.pads.State(slot).info.family, r.pads.GetFaceMapping()) == physical)
            return (PadButton)f;
    return physical;
}

// The Controls screen (game/ControlsScreen.h): this frame's keys and controller presses drive it while it is open
// (the game gets none of them: PollKeyboard / PollJoystick), its changes apply at once.
void FeedControlsScreen()
{
    Runtime& r = R();
    controls::ControlsScreen& cs = controls::Screen();
    std::vector<std::pair<int, bool>> keys;
    keys.swap(r.screenKeys);
    if (!cs.IsOpen())
        return;
    EnhancedSettings& s = Settings();
    const controls::DeviceView dv = ScreenDevices();
    const uint64_t now = NowMs();
    for (const std::pair<int, bool>& k : keys) {
        const char* dik = DikName(DikFromScancode(k.first));
        if (cs.Listening() != controls::Listen::None) {
            if (!k.second)
                cs.OnKey(dik, now, &s);
            continue;
        }
        controls::Nav n;
        if (controls::NavFromKey(dik, &n) &&
            (!k.second || n == controls::Nav::Up || n == controls::Nav::Down || n == controls::Nav::Left || n == controls::Nav::Right)) {
            cs.NoteSource(-1);
            cs.OnNav(n, now, &s, dv);
        }
    }
    for (int slot = 0; slot < kMaxPadSlots && cs.IsOpen(); slot++) {
        const PadState& p = r.pads.State(slot);
        if (!p.connected)
            continue;
        const bool listening = cs.Listening() != controls::Listen::None;
        for (int b = 0; b < kPadButtonCount && cs.IsOpen(); b++) {
            if (!r.pads.NewlyPressed(slot, (PadButton)b))
                continue;
            const PadButton x = XboxPosition(slot, (PadButton)b);
            if (cs.Listening() != controls::Listen::None) {
                cs.OnPadButton(slot, x, now, &s);
                continue;
            }
            controls::Nav n;
            const bool dpad = x == PadButton::DpadUp || x == PadButton::DpadDown || x == PadButton::DpadLeft || x == PadButton::DpadRight;
            if (!dpad && controls::NavFromPadButton(x, &n)) {
                cs.NoteSource(slot);
                cs.OnNav(n, now, &s, dv);
            }
        }
        if (listening) {   // a stick direction or a trigger while a controller binding is awaited
            for (int a = 0; a < kPadAxisCount && cs.Listening() == controls::Listen::Binding; a++) {
                const float v = p.axes[a], before = r.pads.Previous(slot).axes[a];
                if ((v > 0.6f || v < -0.6f) && before > -0.6f && before < 0.6f)
                    cs.OnPadAxis(slot, (PadAxis)a, v, now, &s);
            }
            for (controls::HoldRepeat& h : r.padRepeat[slot])
                h.Fire(false, now);
            continue;
        }
        // D-pad and left stick: move, repeating while held.
        const float lx = p.axes[(int)PadAxis::LeftX], ly = p.axes[(int)PadAxis::LeftY];
        const bool held[4] = { p.buttons[(int)PadButton::DpadUp] || ly < -0.5f, p.buttons[(int)PadButton::DpadDown] || ly > 0.5f,
                               p.buttons[(int)PadButton::DpadLeft] || lx < -0.5f, p.buttons[(int)PadButton::DpadRight] || lx > 0.5f };
        const controls::Nav dirs[4] = { controls::Nav::Up, controls::Nav::Down, controls::Nav::Left, controls::Nav::Right };
        for (int d = 0; d < 4 && cs.IsOpen(); d++)
            if (r.padRepeat[slot][d].Fire(held[d], now) && cs.Listening() == controls::Listen::None) {
                cs.NoteSource(slot);
                cs.OnNav(dirs[d], now, &s, dv);
            }
    }
    cs.Update(now);
    const controls::Changes c = cs.TakeChanges();
    if (c.devices)
        UpdateRouting();
    if (c.devices || c.bindings) {
        UpdatePromptGlyphs();
        r.saver.MarkDirty(now);   // saved like a menu change (enhancements.ini, Settings.ini button maps)
    }
    if (options_pages::MenuLogEnabled() && cs.LastEvent() != r.controlsEventLogged) {
        r.controlsEventLogged = cs.LastEvent();
        const PlayerDevices& d = s.devices[cs.Player()];
        options_pages::MenuLog("controls: %s | player %d row %d column %s | keyboard %s controller %s | routed %d %d %d %d",
                               cs.LastEvent().c_str(), cs.Player() + 1, cs.Row(),
                               cs.Col() == controls::Column::Keyboard ? "keyboard" : "controller", d.keyboard ? "on" : "off",
                               PadAssignName(d.pad).c_str(), r.routing.slot[0], r.routing.slot[1], r.routing.slot[2],
                               r.routing.slot[3]);
    }
}

// Controller detection and join (game/PadJoin.h): connects / disconnects become toasts, a new controller is offered to
// a player in menus, and its button answers the offer.
void FeedJoin()
{
    Runtime& r = R();
    join::PadJoin& j = join::Join();
    EnhancedSettings& s = Settings();
    join::SlotView slots[kMaxLocalPlayers];
    for (int i = 0; i < kMaxLocalPlayers && i < kMaxPadSlots; i++) {
        slots[i].connected = r.pads.State(i).connected;
        slots[i].name = r.pads.State(i).name;
    }
    const uint64_t now = NowMs();
    // A menu that stays: pages that flash by during start-up and loading do not show an offer.
    if (!join::Menus().InMenu())
        r.menuSince = 0;
    else if (!r.menuSince)
        r.menuSince = now;
    const bool offers = r.menuSince && now - r.menuSince >= 750 && !controls::Screen().IsOpen() && !GetDisplayConfirm().Active();
    j.Update(now, slots, s, r.routing.slot, offers);
    if (const join::Toast* o = j.Offer()) {
        const int slot = o->slot;
        for (int b = 0; b < kPadButtonCount; b++)
            if (r.pads.NewlyPressed(slot, (PadButton)b) && j.OnPadButton(slot, XboxPosition(slot, (PadButton)b), now, &s)) {
                UpdateRouting();
                UpdatePromptGlyphs();
                r.saver.MarkDirty(now);   // saved like a menu change (enhancements.ini [Player<n>], button maps)
                break;
            }
    }
    for (int slot = 0; slot < kMaxPadSlots; slot++) {
        bool down = false;
        for (int b = 0; b < kPadButtonCount && !down; b++)
            down = r.pads.State(slot).buttons[b];
        j.ReleaseInput(slot, down);
    }
    if (options_pages::MenuLogEnabled()) {
        if (j.Events() != r.joinEventsLogged) {
            r.joinEventsLogged = j.Events();
            options_pages::MenuLog("join: %s | players %s/%d %s/%d %s/%d %s/%d | routed %d %d %d %d | waiting %zu", j.LastEvent().c_str(),
                                   s.devices[0].keyboard ? "kb" : "-", s.devices[0].pad, s.devices[1].keyboard ? "kb" : "-",
                                   s.devices[1].pad, s.devices[2].keyboard ? "kb" : "-", s.devices[2].pad,
                                   s.devices[3].keyboard ? "kb" : "-", s.devices[3].pad, r.routing.slot[0], r.routing.slot[1],
                                   r.routing.slot[2], r.routing.slot[3], j.Waiting());
        }
        if (join::Menus().Count() != r.menusLogged) {
            r.menusLogged = join::Menus().Count();
            options_pages::MenuLog("join: menu pages live %zu (offers %s)", r.menusLogged, r.menusLogged ? "allowed" : "wait");
        }
    }
}

#if PMR_ENH_DEVELOPER
// PMR_ENH_AUDIO_CAPTURE=<file.wav> (developer builds, audio/WavCapture.h): every block the stream pulls from the
// mixer is also written to the file (run with SDL_AUDIO_DRIVER=dummy to hear nothing).
struct AudioTap { void (*mix)(void*, float*, int); void* user; WavCapture wav; };
static AudioTap g_audioTap;
static void TapMix(void* user, float* out, int frames)
{
    AudioTap* t = static_cast<AudioTap*>(user);
    t->mix(t->user, out, frames);
    t->wav.Write(out, frames);
}
#endif

// The FMOD replacement (audio/Fsound.cpp) plays through the platform's audio stream.
bool OpenAudioOutput(void*, int rate, void (*mix)(void*, float*, int), void* mixUser)
{
    platform::AudioSpec spec;
    spec.sampleRate = rate;
    spec.channels = 2;
#if PMR_ENH_DEVELOPER
    if (const char* cap = std::getenv("PMR_ENH_AUDIO_CAPTURE"))
        if (*cap && g_audioTap.wav.Open(cap, rate, 2)) {
            g_audioTap.mix = mix;
            g_audioTap.user = mixUser;
            return R().platform.OpenAudio(spec, &TapMix, &g_audioTap);
        }
#endif
    return R().platform.OpenAudio(spec, mix, mixUser);
}

void CloseAudioOutput(void*)
{
    R().platform.CloseAudio();
}

const audio::OutputDevice kAudioOutput = { nullptr, &OpenAudioOutput, &CloseAudioOutput };

// "Keep these settings?" (game/DisplayConfirm.h): confirm keeps, back or 15 s without an answer
// puts the previous window mode, resolution and HUD size back.
void UpdateDisplayConfirm(bool confirmKey, bool backKey)
{
    Runtime& r = R();
    DisplayConfirm& c = GetDisplayConfirm();
    if (!c.Active()) {
        if (c.BlocksInput()) {   // answered: the game gets input again once every key and button is up
            int n = 0;
            const bool* keys = r.platform.KeyboardState(&n);
            bool down = false;
            for (int i = 0; keys && i < n && !down; i++)
                down = keys[i];
            for (int s = 0; s < kMaxPadSlots && !down; s++)
                for (int b = 0; b < kPadButtonCount && !down; b++)
                    down = r.pads.State(s).buttons[b];
            c.ReleaseInput(down);
        }
        return;
    }
    bool confirm = confirmKey, back = backKey;
    for (int s = 0; s < kMaxPadSlots; s++) {
        if (!r.pads.State(s).connected)
            continue;
        ControllerFamily fam = r.pads.State(s).info.family;
        confirm |= r.pads.NewlyPressed(s, ApplyFaceMapping(PadButton::South, fam, r.pads.GetFaceMapping())) ||
                   r.pads.NewlyPressed(s, PadButton::Start);
        back |= r.pads.NewlyPressed(s, ApplyFaceMapping(PadButton::East, fam, r.pads.GetFaceMapping())) ||
                r.pads.NewlyPressed(s, PadButton::Back);
    }
    ConfirmResult res = c.Update(NowMs(), confirm, back);
    if (res == ConfirmResult::None)
        return;
    if (res == ConfirmResult::Revert) {
        c.Previous().ApplyTo(&Settings());
        if (r.windowOpen) {
            GetDisplayHooks().ApplyWindowMode(r.platform, Settings().windowMode, Settings().width, Settings().height);
            GetDisplayHooks().Reapply();
        }
    }
    options::ResetResolutionCandidate();   // the Resolution row shows the size in use again
    r.saver.MarkDirty(NowMs());
}

// The renderer set by the native game build (GameRendererSDL3.h); nullptr = SDL's GL context.
const hooks::GameRenderer* g_renderer = nullptr;

void* GLProc(const char* name)
{
    return g_renderer ? g_renderer->glProc(name) : R().platform.GetGLProcAddress(name);
}

void SetVsync(int interval)   // Settings().vsync: 0 off, 1 on, -1 adaptive
{
    if (g_renderer)
        g_renderer->setVsync(interval != 0);
    else
        R().platform.SetSwapInterval(interval);
}

void DrawableResized(int w, int h)
{
    if (g_renderer)
        g_renderer->resize(w, h);
    GetDisplayHooks().OnDrawableResized(w, h);
    // Windowed, the window's size is the resolution: a window the player resizes (or the system
    // fits to the screen) is the size that is shown in Options and saved; the Resolution row shows the drawable.
    options::NoteWindowSize(w, h);
    Runtime& r = R();
    if (r.windowOpen && Settings().windowMode == platform::WindowMode::Windowed &&
        r.platform.GetWindowMode() == platform::WindowMode::Windowed) {
        int ww = 0, wh = 0;
        r.platform.GetWindowSize(&ww, &wh);
        if (ww > 0 && wh > 0 && (ww != Settings().width || wh != Settings().height)) {
            options_pages::MenuLog("window resized: %dx%d (drawable %dx%d) is the resolution now (was %dx%d)", ww, wh, w, h,
                                   Settings().width, Settings().height);
            Settings().width = ww;
            Settings().height = wh;
            options::ResetResolutionCandidate();
            r.saver.MarkDirty(NowMs());
        }
    }
}

} // namespace

namespace hooks {

void SetGameRenderer(const GameRenderer* renderer)
{
    g_renderer = renderer;
}

const GameRenderer* GetGameRenderer()
{
    return g_renderer;
}

bool Startup(const char* cmdLine)
{
    Runtime& r = R();
    if (r.started)
        return true;
    // The game's own files (Settings.ini, enhancements.ini, profiles / saves) live in the user data folder, not in
    // the documents folder: the game appends "\\Pac-Man World Rally" to the save root,
    // so the root is the user data folder's parent (common/Paths.h SaveLayoutFor).
    SaveLayout layout = SaveLayoutFor(setup::DefaultUserDataPath());
    r.saveRoot = layout.saveRoot;
    r.configDir = layout.gameDir;
    std::error_code ec;
    std::filesystem::create_directories(r.configDir, ec);
    // input.log next to Settings.ini, before SDL_Init so SDL's HIDAPI device lines are in it (input/InputLog.h).
    OpenInputLog(r.configDir);
    if (!r.platform.Init("", kGameFolder))
        return false;
    // First start with this layout: copy (never move) the documents folder's saves (the original game's and
    // earlier enhanced builds' folder).
    std::string docs = r.platform.DocumentsPath();
    if (!docs.empty())
        if (int n = MigrateSaves(JoinPath(docs, kGameFolder), r.configDir))
            SDL_Log("pmr: copied %d save / settings files from %s", n, JoinPath(docs, kGameFolder).c_str());
    r.enhancementsIni = JoinPath(r.configDir, "enhancements.ini");
    r.settingsIni = JoinPath(r.configDir, "Settings.ini");

    Ini enh;
    if (enh.Load(r.enhancementsIni))
        LoadSettings(enh, &Settings());

    std::string game = FindGameDir(cmdLine);
    if (game.empty()) {
        // The player closed the setup screen without adding the game.
        SaveAll();
        return false;
    }
    std::filesystem::current_path(game, ec);
    hookstate::SetDataRoot(game);
    hookstate::SetContentRoot(JoinPath(r.platform.UserDataPath(), "content"));

    // No launcher: Settings.ini always gets the display values and button maps from the settings.
    SaveAll();

    r.pads.Init();
    r.pads.SetFaceMapping(Settings().nintendoLayout);
#if PMR_ENH_DEVELOPER
    // Developer: scripted keyboard / gamepad input (input/ScriptedInput.h). After the pads, so the
    // virtual gamepads it plugs in are seen by GamepadsSDL3's event watch.
    if (const char* script = std::getenv("PMR_ENH_INPUT_SCRIPT"))
        if (*script) {
            const char* snap = std::getenv("PMR_ENH_SNAPSHOT");
            r.script.Load(script, snap && *snap ? snap : "");
        }
#endif
    std::vector<Resolution> modes;
    for (const platform::DisplayMode& m : r.platform.GetFullscreenModes(Settings().display)) {
        Resolution res;
        res.width = m.width;
        res.height = m.height;
        modes.push_back(res);
    }
    platform::DisplayMode desk = r.platform.GetDesktopMode(Settings().display);
    options::SetResolutionList(BuildResolutionList(modes, desk.width, desk.height));
    r.limiter.SetCap(Settings().frameCap);
    UpdateRouting();
    UpdatePromptGlyphs();
    audio::SetOutputDevice(&kAudioOutput);
    r.started = true;
    return true;
}

void Shutdown()
{
    Runtime& r = R();
    if (!r.started)
        return;
    if (r.saver.Flush())
        SaveAll();
    r.fmv.reset();
    r.movieOut.Close();
#if PMR_ENH_DEVELOPER
    r.script.Shutdown();
#endif
    r.pads.Shutdown();
    audio::SetOutputDevice(nullptr);
    r.platform.Shutdown();
    r.windowOpen = false;
    r.started = false;
}

const char* SaveRoot()
{
    return R().saveRoot.c_str();
}

void* CreateGameWindow(int width, int height, int bpp, bool fullscreen)
{
    Runtime& r = R();
    (void)fullscreen;   // the enhanced window mode comes from the settings (Options menu)
    platform::WindowDesc w;
    w.width = width > 0 ? width : Settings().width;
    w.height = height > 0 ? height : Settings().height;
    w.mode = Settings().windowMode;
    w.display = Settings().display;
    platform::GLContextDesc gl;
    if (bpp == 16) {
        gl.colorBits = 16;
        gl.alphaBits = 0;
        gl.depthBits = 16;
        gl.stencilBits = 0;
    }
    gl.noContext = g_renderer != nullptr;
    if (!r.platform.CreateWindowAndContext(w, gl))
        return nullptr;
    if (g_renderer) {
        int pw = 0, ph = 0;
        r.platform.GetDrawableSize(&pw, &ph);
        if (!g_renderer->attach(r.platform.Window(), pw, ph)) {
            r.platform.DestroyWindow();
            return nullptr;
        }
    }
    SetVsync(Settings().vsync);
    hookstate::SetDisplayScale(r.platform.GetDisplayScale());   // the automatic HUD size
    const bool gluGl = glu::LoadGLFunctions(&GLProc, &glu::ActiveGL());   // gluPerspective / gluBuild2DMipmaps / gluSphere
    // Prompt glyph images (glyph-resolve): the generated atlas, if the importer made one; without it
    // (or without glPushAttrib in the GL behind GLProc) the prompts are text labels.
    if (!r.glyphAtlas.HasImage()) {
        std::string err;
        if (!LoadGlyphAtlas(r.platform.UserDataPath() + "/glyphs", &r.glyphAtlas, &err))
            SDL_Log("pmr: no button glyph images: %s", err.c_str());
    }
    r.promptDraw.Reset();
    r.overlayDraw.Reset();
    r.canvasDraw.Reset();
    PromptArt& art = hookstate::GetPromptArt();
    art.SetAtlas(r.glyphAtlas.HasImage() ? &r.glyphAtlas : nullptr);
    const bool overlayGl = LoadPromptGlyphGl(&GLProc, &r.promptGl);
    // Native builds (a game renderer set) draw them through the GL shim into the GPU backend, like the popup.
    art.SetDrawerReady(overlayGl);
    if (!gluGl || !overlayGl)
        SDL_Log("pmr: GL entry points missing:%s%s", gluGl ? "" : " GLU's (gluPerspective draws nothing)",
                overlayGl ? "" : " the overlays' (no \"Keep these settings?\", no button images, no intro movie)");
    options_pages::MenuLog("window: GL entry points for GLU %s, for the overlays %s (button images %s)",
                           gluGl ? "loaded" : "MISSING", overlayGl ? "loaded" : "MISSING",
                           art.CanDraw() ? "on" : "off (text labels)");
    r.windowOpen = true;
    // The engine was told the configured size; the first frame applies the real drawable size
    // (pixels, so HiDPI windows render sharp).
    int dw = 0, dh = 0;
    r.platform.GetDrawableSize(&dw, &dh);
    DrawableResized(dw, dh);
    return r.platform.Window();
}

void DestroyGameWindow()
{
    Runtime& r = R();
    hookstate::GetPromptArt().SetDrawerReady(false);
    r.promptDraw.Reset();
    r.overlayDraw.Reset();
    r.canvasDraw.Reset();
    r.movieOut.ResetGl();
    if (g_renderer)
        g_renderer->detach();
    r.platform.DestroyWindow();
    r.windowOpen = false;
}

#if PMR_ENH_DEVELOPER
// Developer frame capture (no effect unless set): PMR_ENH_SNAPSHOT=<folder> writes the frame before every
// PMR_ENH_SNAPSHOT_EVERY-th present (default 300) as frame_<n>.bmp and appends "<n> <ms>" to presents.txt there
// (used to see a run under Wine, where no desktop screenshot is available). Developer builds only:
// a release build (PMR_ENH_DEVELOPER=0) has no capture code and never reads PMR_ENH_SNAPSHOT.
static void* DevGLProc(const char* name)
{
#ifdef _WIN32
    // The opengl32.dll exports the game calls (wglGetProcAddress does not return the GL 1.1 core functions).
    static SDL_SharedObject* gl = SDL_LoadObject("opengl32.dll");
    if (gl)
        if (void* p = (void*)SDL_LoadFunction(gl, name))
            return p;
#endif
    return GLProc(name);
}

// A scripted input source (PMR_ENH_INPUT_SCRIPT) names its own captures (`snapshot <name>` -> <name>.bmp); with a
// script the periodic captures are off unless PMR_ENH_SNAPSHOT_EVERY is set, and the folder defaults to the script's.
static void DevSnapshot(int w, int h, const char* name, const char* fallbackDir, bool scripted)
{
    static const char* envDir = std::getenv("PMR_ENH_SNAPSHOT");
    static unsigned every = 0;
    static unsigned long frame = 0;
    const char* dir = envDir && *envDir ? envDir : fallbackDir;
    if (!dir || !*dir || w <= 0 || h <= 0)
        return;
    if (!every) {
        const char* e = std::getenv("PMR_ENH_SNAPSHOT_EVERY");
        every = e && std::atoi(e) > 0 ? (unsigned)std::atoi(e) : (scripted ? ~0u : 300u);
    }
    ++frame;
    if (!name && (!envDir || !*envDir || frame % every))
        return;
    typedef void (PMR_GL_APIENTRY* ReadPixelsFn)(int, int, int, int, unsigned, unsigned, void*);
    ReadPixelsFn readPixels = (ReadPixelsFn)DevGLProc("glReadPixels");
    std::string base = std::string(dir) + "/";
    if (FILE* f = std::fopen((base + "presents.txt").c_str(), "a")) {
        typedef const unsigned char* (PMR_GL_APIENTRY* GetStringFn)(unsigned);
        typedef unsigned (PMR_GL_APIENTRY* GetErrorFn)();
        GetStringFn getString = (GetStringFn)DevGLProc("glGetString");
        GetErrorFn getError = (GetErrorFn)DevGLProc("glGetError");
        unsigned before = getError ? getError() : 0u;   // the game's last error (sticky until read)
        const unsigned char* renderer = getString ? getString(0x1F01) : nullptr;
        if (name)
            std::fprintf(f, "%s: ", name);
        std::fprintf(f, "%lu %llu %dx%d ctx %p renderer %s errors 0x%x 0x%x\n", frame, (unsigned long long)NowMs(), w, h,
                     (void*)SDL_GL_GetCurrentContext(), renderer ? (const char*)renderer : "?", before,
                     getError ? getError() : 0u);
        std::fclose(f);
    }
    std::vector<unsigned char> px;
    bool topDown = false;
    if (g_renderer) {
        // The SDL_GPU renderer: its off-screen target at its own size, rows top first.
        if (!g_renderer->readPixels(&w, &h, &px) || w <= 0 || h <= 0)
            return;
        topDown = true;
    } else {
        if (!readPixels)
            return;
        px.resize((size_t)w * h * 4);
        readPixels(0, 0, w, h, 0x1908 /* GL_RGBA */, 0x1401 /* GL_UNSIGNED_BYTE */, px.data());
    for (size_t i = 3; i < px.size(); i += 4)
        px[i] = 0xFF;   // the frame as shown (the game's destination alpha is not the picture's)
    }
    SDL_Surface* sf = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ABGR8888);
    if (!sf)
        return;
    for (int y = 0; y < h; y++)
        std::memcpy((unsigned char*)sf->pixels + (size_t)y * sf->pitch, &px[(size_t)(topDown ? y : h - 1 - y) * w * 4],
                    (size_t)w * 4);
    SDL_SaveBMP(sf, (base + (name ? std::string(name) : "frame_" + std::to_string(frame)) + ".bmp").c_str());
    SDL_DestroySurface(sf);
}
#endif

#if PMR_ENH_DEVELOPER
// Developer presented-frame log (no effect unless set): PMR_ENH_FPS_LOG=<file> appends one line per second of wall time
// with the frames presented in it, the rate, the shortest / longest gap between two presents (ms, measured before each
// present), how many gaps were longer than 1.5x that second's mean (a hitch) and longer than 25 ms (a frame the 60
// setting would also have shown late), and the Frame Rate Limit / V-Sync in use. Times are SDL_GetTicks ms (the
// clock of script.log). For hands-on frame-rate checks: the picture is judged by a person, the log says what ran.
static void DevFpsLog()
{
    static const char* path = std::getenv("PMR_ENH_FPS_LOG");
    if (!path || !*path)
        return;
    static FILE* f = std::fopen(path, "a");
    if (!f)
        return;
    static uint64_t start = 0, last = 0;
    static std::vector<uint64_t> gaps;
    const uint64_t now = SDL_GetTicksNS();
    if (!start) {
        start = last = now;
        return;
    }
    gaps.push_back(now - last);
    last = now;
    if (now - start < 1000000000ull)
        return;
    const double elapsed = (double)(now - start) / 1e6;
    const double mean = elapsed / (double)gaps.size();
    uint64_t lo = gaps[0], hi = gaps[0];
    unsigned hitches = 0, over25 = 0;
    for (uint64_t g : gaps) {
        lo = std::min(lo, g);
        hi = std::max(hi, g);
        hitches += (double)g / 1e6 > 1.5 * mean;
        over25 += g > 25000000ull;
    }
    std::fprintf(f, "%llu ms: %zu presents in %.0f ms = %.1f fps, gap min %.2f max %.2f ms, %u over 1.5x mean, "
                 "%u over 25 ms, cap %d vsync %d\n", (unsigned long long)NowMs(), gaps.size(), elapsed,
                 1000.0 * (double)gaps.size() / elapsed, (double)lo / 1e6, (double)hi / 1e6, hitches, over25,
                 Settings().frameCap, Settings().vsync);
    std::fflush(f);
    gaps.clear();
    start = now;
}
#endif

// For the developer menu log: the text sizes a drawing list uses (capital heights in pixels; the light face's are drawn
// at whole pixels, gfx/LightFont.h CapPx).
static std::string TextSizes(const OverlayCanvas& c)
{
    int light = 0, heavy = 0;
    float minLight = 0, minHeavy = 0;
    for (const OverlayCmd& k : c.Commands()) {
        if (k.kind != OverlayCmd::Text)
            continue;
        int& n = k.style == OverlayFontStyle::Light ? light : heavy;
        float& m = k.style == OverlayFontStyle::Light ? minLight : minHeavy;
        m = n++ ? std::min(m, k.size) : k.size;
    }
    char b[160];
    std::snprintf(b, sizeof b, "text: light %d (smallest %.1f px, drawn %d px), heavy %d (smallest %.1f px)", light, minLight,
                  light ? light::CapPx(minLight) : 0, heavy, minHeavy);
    return b;
}

void Present()
{
    Runtime& r = R();
    r.presented = true;
    std::vector<PromptArtQuad> glyphs = hookstate::GetPromptArt().Take();
    int w = 0, h = 0;
    r.platform.GetDrawableSize(&w, &h);
    if (r.movieOut.Active())
        r.movieOut.Draw(r.promptGl, w, h);   // the movie covers the frame; no prompts over it
    else if (!glyphs.empty()) {
        const unsigned long long before = g_renderer && g_renderer->drawCount ? g_renderer->drawCount() : 0;
        r.promptDraw.Draw(r.promptGl, r.glyphAtlas, glyphs, w, h);
        // Developer log (game/OptionsPages.h MenuLog): what the images drew, when their number changes and when they
        // come to rest (menu bars slide in from off screen).
        if (options_pages::MenuLogEnabled()) {
            const PromptArtQuad& q = glyphs[0];
            const bool resting = q.x0 == r.glyphPrevAt[0] && q.y0 == r.glyphPrevAt[1];
            if (glyphs.size() != r.glyphsLogged ||
                (resting && (q.x0 != r.glyphLoggedAt[0] || q.y0 != r.glyphLoggedAt[1]))) {
                options_pages::MenuLog("prompts: %zu button image(s) drawn %dx%d%s, first at x %.0f-%.0f y %.0f-%.0f: "
                                       "%llu GL draws%s, atlas texture %u", glyphs.size(), w, h, resting ? " (at rest)" : "",
                                       q.x0, q.x1, q.y0, q.y1,
                                       g_renderer && g_renderer->drawCount ? g_renderer->drawCount() - before : 0ull,
                                       g_renderer ? " to the GPU backend" : " (system GL)", r.promptDraw.Texture());
                r.glyphsLogged = glyphs.size();
                r.glyphLoggedAt[0] = q.x0;
                r.glyphLoggedAt[1] = q.y0;
            }
            r.glyphPrevAt[0] = q.x0;
            r.glyphPrevAt[1] = q.y0;
        }
    }
    if (glyphs.empty() || r.movieOut.Active())
        r.glyphsLogged = 0;
    if (controls::Screen().IsOpen() && !r.movieOut.Active()) {
        const EnhancedSettings& s = Settings();
        const float hud = HudScaleFactor(s.hudScale, h, hookstate::DisplayScale());
        const controls::ControlsLayout L = controls::BuildControlsScreen(controls::Screen(), s, ScreenDevices(),
                                                                         r.glyphAtlas.HasImage() ? &r.glyphAtlas : nullptr,
                                                                         w, h, hud, NowMs(), &r.canvas);
        controls::Screen().SetCapacity(L.capacity);
        const unsigned long long before = r.canvasDraw.Draws();
        r.canvasDraw.Draw(r.promptGl, r.canvas.Commands(), r.glyphAtlas.HasImage() ? &r.glyphAtlas : nullptr, w, h);
        // Developer log (game/OptionsPages.h MenuLog): the layout, when the size, the HUD size or the scrolling changes.
        if (options_pages::MenuLogEnabled()) {
            char line[768];
            std::snprintf(line, sizeof line,
                          "controls: layout %dx%d hud %.2f unit %.3f: panel %.0f,%.0f %.0fx%.0f; tabs %.0fx%.0f; table %.0f,%.0f "
                          "%.0fx%.0f, %d of %d items from %d (capacity %d, more above %d below %d); footer %.0f,%.0f %.0fx%.0f; "
                          "inside window %s, inside panel %s; %zu commands, %llu draws, images %s; %s",
                          w, h, hud, L.unit, L.panel.x, L.panel.y, L.panel.w, L.panel.h, L.tabs[0].w, L.tabs[0].h, L.table.x,
                          L.table.y, L.table.w, L.table.h, L.shownItems, controls::kTableItems, L.firstItem, L.capacity,
                          (int)L.moreAbove, (int)L.moreBelow, L.footer.x, L.footer.y, L.footer.w, L.footer.h,
                          L.insideWindow ? "yes" : "NO", L.insidePanel ? "yes" : "NO", r.canvas.Commands().size(),
                          r.canvasDraw.Draws() - before, r.glyphAtlas.HasImage() ? "on" : "off (text key caps)",
                          TextSizes(r.canvas).c_str());
            if (r.controlsLogged != line) {
                r.controlsLogged = line;
                options_pages::MenuLog("%s", line);
            }
        }
    } else
        r.controlsLogged.clear();
    if (!r.movieOut.Active() && (join::Join().Offer() || !join::Join().Infos().empty())) {
        const float hud = HudScaleFactor(Settings().hudScale, h, hookstate::DisplayScale());
        std::vector<OverlayRect> boxes;
        const int n = join::BuildToasts(join::Join(), ScreenDevices(), r.glyphAtlas.HasImage() ? &r.glyphAtlas : nullptr, w, h,
                                        hud, NowMs(), &r.toastCanvas, &boxes, hookstate::DisplayScale());
        r.canvasDraw.Draw(r.promptGl, r.toastCanvas.Commands(), r.glyphAtlas.HasImage() ? &r.glyphAtlas : nullptr, w, h);
        if (options_pages::MenuLogEnabled()) {
            std::string line = "join: " + std::to_string(n) + " toast(s) drawn " + std::to_string(w) + "x" + std::to_string(h);
            for (const OverlayRect& b : boxes) {
                char box[96];
                std::snprintf(box, sizeof box, "; %.0f,%.0f %.0fx%.0f%s", b.x, b.y, b.w, b.h,
                              b.x >= 0 && b.y >= 0 && b.Right() <= w && b.Bottom() <= h ? "" : " OUTSIDE");
                line += box;
            }
            bool textInside = true;   // every text inside one of the cards
            for (const OverlayCmd& k : r.toastCanvas.Commands()) {
                bool in = k.kind != OverlayCmd::Text;
                for (const OverlayRect& b : boxes)
                    in |= b.Contains(k.rect, 0.5f);
                textInside &= in;
            }
            line += std::string("; text inside cards ") + (textInside ? "yes" : "NO") + "; " + TextSizes(r.toastCanvas);
            if (line != r.toastsLogged) {
                r.toastsLogged = line;
                options_pages::MenuLog("%s", line.c_str());
            }
        }
    } else
        r.toastsLogged.clear();
    if (GetDisplayConfirm().Active()) {
        const std::vector<std::string> lines = GetDisplayConfirm().PromptLines(NowMs());
        const unsigned long long before = g_renderer && g_renderer->drawCount ? g_renderer->drawCount() : 0;
        r.overlayDraw.Draw(r.promptGl, lines, w, h);
        // Developer log (game/OptionsPages.h MenuLog): what the popup drew, once per countdown step.
        if (options_pages::MenuLogEnabled() && lines.size() > 1 && lines[1] != r.popupLogged) {
            r.popupLogged = lines[1];
            if (g_renderer && g_renderer->drawCount)
                options_pages::MenuLog("confirm: popup drawn %dx%d \"%s\" / \"%s\" / \"%s\": %llu GL draws to the GPU backend, "
                                       "font texture %u", w, h, lines[0].c_str(), lines[1].c_str(),
                                       lines.size() > 2 ? lines[2].c_str() : "", g_renderer->drawCount() - before,
                                       r.overlayDraw.Texture());
            else
                options_pages::MenuLog("confirm: popup drawn %dx%d \"%s\" (system GL), font texture %u", w, h,
                                       lines[1].c_str(), r.overlayDraw.Texture());
        }
    } else
        r.popupLogged.clear();
#if PMR_ENH_DEVELOPER
    std::string shot;
    bool named = r.script.TakeSnapshot(&shot);
    DevSnapshot(w, h, named ? shot.c_str() : nullptr, r.script.Active() ? r.script.ScriptDir().c_str() : nullptr,
                r.script.Active());
    DevFpsLog();
#endif
    if (g_renderer)
        g_renderer->present(r.platform.Window());
    else
        r.platform.SwapBuffers();
}

// movie-player: the PSP intro, converted at import into <user data>/content/movie (import/
// MovieConvert.h). Not installed = the PC's empty FMVideo: nothing shown, no message.
static movie::EnhancedFMVideo& FMVideo()
{
    Runtime& r = R();
    if (!r.fmv) {
        movie::MovieOpener opener;
        if (Content::Has(ContentItem::IntroMovie))
            opener = movie::InstalledMovieOpener(JoinPath(JoinPath(r.platform.UserDataPath(), "content"), "movie"));
        // A press during boot (the IntroSkip latch) skips a boot movie that starts after it entirely.
        r.fmv.reset(new movie::EnhancedFMVideo(opener, &r.movieOut, [] { return R().platform.TicksNs(); },
                                               [] { return GetIntroSkip().BootSkipLatched(); }));
    }
    return *r.fmv;
}

// The movie's sound follows the Music volume setting (game/AudioVolume.h: the same (v / 100)^2 gain the mixer gives
// the music streams). The movie plays on its own SDL stream, so the gain is set on that stream.
static int MovieMusicVolume()
{
    int v = Settings().volume.value[volume::kMusic];
    return v < 0 ? 0 : v > volume::kMax ? volume::kMax : v;
}

#if PMR_ENH_DEVELOPER
// Developer content log: the level the movie's own audio device mixed (after the gain), dBFS.
static void LogMovieLevels(const char* when)
{
    const movie::MovieOutputSDL3::Levels l = R().movieSound.TakeLevels();
    const double rms = l.samples ? std::sqrt(l.sumSquares / (double)l.samples) : 0.0;
    devlog::Printf("movie sound level (%s): %lld samples mixed, rms %.6f (%.1f dBFS), peak %.6f, stream gain %.4f",
                   when, l.samples, rms, rms > 0 ? 20.0 * std::log10(rms) : -(double)INFINITY, (double)l.peak,
                   (double)R().movieSound.Gain());
}
#else
static void LogMovieLevels(const char*) {}
#endif

bool MovieInit(const char* name, float aspect, int displayScale, int flags)
{
    Runtime& r = R();
    const int music = MovieMusicVolume();
    r.movieSound.SetGain(volume::Gain(music));
#if PMR_ENH_DEVELOPER
    r.movieSound.MeasureLevels(true);
#endif
    const bool ok = FMVideo().InitMovie(name, aspect, displayScale, flags);
    // Developer content log (game/DevLog.h): which movie State_Movie asked for and what happened to it.
    if (r.fmv->Playing()) {
        r.movieStartNs = r.platform.TicksNs();
        const char* driver = SDL_GetCurrentAudioDriver();
        devlog::Printf("movie init %s: playing, sound %s (audio driver %s), music volume %d: gain %.4f",
                       name ? name : "(none)",
                       r.movieOut.HasAudio() ? "on its own stream" : "off (the movie runs on the frame clock)",
                       driver ? driver : "none", music, (double)r.movieSound.Gain());
    } else
        devlog::Printf("movie init %s: %s", name ? name : "(none)",
                       GetIntroSkip().BootSkipLatched() ? "skipped (boot press)" : "not installed (nothing shown)");
    return ok;
}

int MovieHeartbeat()
{
    Runtime& r = R();
    const bool wasPlaying = FMVideo().Playing();
    if (!wasPlaying) {
        r.moviePresents = 0;
        r.movieSoundFrames = 0;
    }
    if (wasPlaying) {   // a changed Music volume reaches a playing movie too
        const float gain = volume::Gain(MovieMusicVolume());
        if (gain != r.movieSound.Gain())
            r.movieSound.SetGain(gain);
    }
    const int st = FMVideo().Heartbeat();
    // State_Movie runs the game's processes without rendering (the PSP's FMVideo presents its own pictures, the
    // PC has none), so nothing swaps while it waits: the movie's frame is presented here, once per game frame.
    if (r.movieOut.Active()) {
        Present();
        r.moviePresents++;
        if (r.movieOut.HasAudio())
            r.movieSoundFrames = r.movieOut.AudioPlayedFrames();
    }
    if (wasPlaying && !r.fmv->Playing())
        LogMovieLevels("ended");
    if (wasPlaying && !r.fmv->Playing())
        devlog::Printf("movie ended: %d pictures shown, %d dropped, %d frames presented, %lld sound frames played, "
                       "%.2f s", r.fmv->Player().FramesShown(), r.fmv->Player().FramesDropped(), r.moviePresents,
                       r.movieSoundFrames, (r.platform.TicksNs() - r.movieStartNs) / 1e9);
    return st;
}

void MovieRelease()
{
    const bool playing = FMVideo().Playing();
    const int shown = FMVideo().Player().FramesShown();
    FMVideo().ReleaseMovie();
    if (playing)
        LogMovieLevels("skipped");
    if (playing)
        devlog::Printf("movie released while playing (skipped): %d pictures shown, %d frames presented", shown,
                       R().moviePresents);
}

bool PumpEvents()
{
    Runtime& r = R();
    platform::Event e;
    bool confirmKey = false, backKey = false;   // newly pressed this frame (the display prompt)
#if PMR_ENH_DEVELOPER
    // Scripted input enters SDL's queue / virtual pads here, before the queue is read.
    if (r.script.Active()) {
        r.script.Tick(NowMs(), r.platform.Window() ? SDL_GetWindowID(r.platform.Window()) : 0);
        int rw = 0, rh = 0;
        if (r.script.TakeResize(&rw, &rh) && r.platform.Window())
            SDL_SetWindowSize(r.platform.Window(), rw, rh);   // the real resize path (pixel-size event)
        unsigned cvCode, cvIndex, cvValue;
        while (r.script.TakeCodeVar(&cvCode, &cvIndex, &cvValue))   // as a menu selector's SetCodeVariable
            if (!options::HandleSet(cvCode, cvIndex, cvValue))
                SDL_Log("pmr: script codevar 0x%X: not an enhancement code variable", cvCode);
        if (r.script.TakeQuit())
            return false;
    }
#endif
    while (r.platform.PollEvent(&e)) {
        switch (e.type) {
        case platform::EventType::Quit:
            return false;
        case platform::EventType::DrawableResized:
            DrawableResized(e.a, e.b);
            break;
        case platform::EventType::DisplayScaleChanged:
            hookstate::SetDisplayScale(e.f);
            break;
        case platform::EventType::KeyDown: {
            if (!e.b) {
                confirmKey |= e.a == SDL_SCANCODE_RETURN || e.a == SDL_SCANCODE_KP_ENTER || e.a == SDL_SCANCODE_SPACE;
                backKey |= e.a == SDL_SCANCODE_ESCAPE || e.a == SDL_SCANCODE_BACKSPACE;
            }
            unsigned mods = r.platform.KeyModifiers();
            bool altEnter = e.a == SDL_SCANCODE_RETURN && (mods & 4u) && !e.b;
            bool cmdCtrlF = e.a == SDL_SCANCODE_F && (mods & 8u) && (mods & 2u) && !e.b;
            if (altEnter || cmdCtrlF) {
                GetDisplayHooks().ToggleFullscreen(r.platform);
                Settings().windowMode = r.platform.GetWindowMode();
                r.saver.MarkDirty(NowMs());
                break;
            }
            // A capture takes the key: Escape cancels it (also a controller's), any other key is bound / assigned.
            if (options::AnyCaptureActive() && !e.b)
                options::CaptureKeyDown(DikName(DikFromScancode(e.a)));
            else if (controls::Screen().IsOpen())
                r.screenKeys.push_back(std::make_pair((int)e.a, e.b != 0));   // FeedControlsScreen, after the pads
            break;
        }
        default:
            break;
        }
    }
    r.pads.Update();
    {
        // Hot-plug: Auto players take newly connected controllers; prompts follow a changed controller, also one
        // swapped in the same slot on one frame (PadRouting::SamePads).
        PadRouting before = r.routing;
        UpdateRouting();
        if (!before.SamePads(r.routing))
            UpdatePromptGlyphs();
    }
    if (options::CurrentDeviceCapture().Active())
        for (int s = 0; s < kMaxPadSlots; s++)
            for (int b = 0; b < kPadButtonCount; b++)
                if (r.pads.NewlyPressed(s, (PadButton)b)) {
                    options::DeviceCapturePad(s + 1);
                    s = kMaxPadSlots;
                    break;
                }
    FeedGamepadCapture();
    FeedControlsScreen();
    FeedJoin();
    UpdateDisplayConfirm(confirmKey, backKey);
    // Intros: any key or button skips the one showing (edge-triggered in IntroSkip).
    int n = 0;
    const bool* keys = r.platform.KeyboardState(&n);
    bool any = false;
    for (int i = 0; keys && i < n && !any; i++)
        any = keys[i];
    for (int s = 0; s < kMaxPadSlots && !any; s++)
        for (int b = 0; b < kPadButtonCount && !any; b++)
            any = r.pads.State(s).buttons[b];
    r.keyboardAnyDown = any;
    r.captureRelease.Update(options::AnyCaptureActive(), any);
    controls::Screen().ReleaseInput(any);   // closed: the game gets input again once everything is up
    // IntroSkip works in game frames (a skip the game did not take on its next frame is dropped; an item its hook
    // stopped polling has ended): with the fixed logic step it is updated once after each logic frame, with every
    // press since the last update.
    r.skipAnyDown = r.skipAnyDown || any;
    if (!r.fixedLogic || r.logicFrame) {
        unsigned skipped = 0;
        GetIntroSkip().Update(r.skipAnyDown, &skipped);   // taken by the logo-skip / movie-skip hooks (IntroSkip::Poll)
        r.skipAnyDown = false;
    }
    // HUD anchors count drawn frames (settling, fly-ins): with the fixed logic step a loop's frame may draw nothing.
    if (!r.fixedLogic || r.presented)
        GetHudAnchors().NextFrame();
    r.presented = false;
    ApplyPending();
    return true;
}

// The shortest frame without the game's lock (FrameTiming.h kMinUnlockedFrameNs); developer builds can
// change it with PMR_ENH_MIN_FRAME_US (0 = none: the frame-rate tests use it to show what 0 ms frames do).
static uint64_t MinUnlockedFrameNs()
{
#if PMR_ENH_DEVELOPER
    static const uint64_t v = [] {
        const char* e = std::getenv("PMR_ENH_MIN_FRAME_US");
        return e && *e ? (uint64_t)std::strtoull(e, nullptr, 10) * 1000ull : kMinUnlockedFrameNs;
    }();
    return v;
#else
    return kMinUnlockedFrameNs;
#endif
}

// The clock of the frame wait and the game's frame delta.
static uint64_t FrameClockNs()
{
    return R().platform.TicksNs();
}

// Sleeps, then spins, until `dueNs`; returns the time it ended.
static uint64_t WaitUntilNs(uint64_t dueNs)
{
    Runtime& r = R();
    uint64_t now = FrameClockNs();
    if (now < dueNs) {
        uint64_t sleep = SleepPortion(dueNs - now);
        if (sleep)
            r.platform.SleepNs(sleep);
        while ((now = FrameClockNs()) < dueNs) {
        }
    }
    return now;
}

void WaitFrame(int ms)
{
    Runtime& r = R();
    const int cap = Settings().frameCap;
    const bool locked = GameFrameLockFor(cap);
    // Caps 1..60: the original loop, at most every `ms` (Game +0x19C, 17 ms) and the cap. Off and caps above 60: the
    // loop runs at the cap (never shorter than 1 ms; V-Sync, when on, waits in Present) and the logic steps every
    // `ms` of the logic clock (LogicClock), so it sees the 60 setting's frames.
    uint64_t period = locked && ms > 0 ? (uint64_t)ms * 1000000ull : 0;
    if (cap > 0) {
        uint64_t capNs = 1000000000ull / (uint64_t)cap;
        if (capNs > period)
            period = capNs;
    }
    if (!locked && period < MinUnlockedFrameNs())
        period = MinUnlockedFrameNs();
    uint64_t now = r.frameStart && period ? WaitUntilNs(r.frameStart + period) : FrameClockNs();
    r.frameStart = now;
    if (locked) {
        r.fixedLogic = false;
        r.logicFrame = true;
        return;
    }
    r.logicTickNs = (uint64_t)(ms > 0 ? ms : 17) * 1000000ull;
    if (!r.fixedLogic) {   // from the original loop (start-up, or Frame Rate Limit changed): a logic frame at once
        r.fixedLogic = true;
        r.logic.Reset(now);
    }
    r.logicFrame = r.logic.Frame(now, r.logicTickNs);
    if (r.logicFrame)
        r.logicStep++;
}

bool LogicFrame()
{
    return R().logicFrame;
}

bool DrawOnlyFrame()
{
    return R().fixedLogic && !R().logicFrame;
}

void InterpFrameBegin()
{
    Runtime& r = R();
    GetDrawInterpolation().BeginFrame(r.fixedLogic, r.logicStep, r.logic.Alpha(r.frameStart, r.logicTickNs));
}

void InterpFrameEnd()
{
    GetDrawInterpolation().EndFrame();
}

void InterpThingBegin(const void* thing, const float* matrix)
{
    GetDrawInterpolation().ThingBegin((uintptr_t)thing, matrix);
}

void InterpThingEnd()
{
    GetDrawInterpolation().ThingEnd();
}

void InterpTagState(const void* state)
{
    GetDrawInterpolation().TagState((uintptr_t)state);
}

const void* InterpWorldMatrix(const void* state, const void* matrix)
{
    const float* w = GetDrawInterpolation().WorldMatrix((uintptr_t)state, (const float*)matrix);
    return w ? (const void*)w : matrix;
}

bool InterpCamera(int view, const float* camera, float* out)
{
    return GetDrawInterpolation().Camera(view, camera, out);
}

unsigned FrameDeltaMs()
{
    Runtime& r = R();
    // The original loop: the time since the previous frame's delta. The fixed step: the logic clock's, i.e. 17 ms
    // (Game +0x19C) per logic frame, as the 60 setting has it.
    return r.frameMs.Advance(r.fixedLogic ? r.logic.LogicNs() : FrameClockNs());
}

unsigned long long TicksNs()
{
    return R().platform.TicksNs();
}

void PollKeyboard(unsigned char state[256])
{
    Runtime& r = R();
    const options::CaptureTarget& t = options::CurrentCapture();
    if ((t.active && t.device == DeviceKind::Keyboard) || options::CurrentDeviceCapture().Active() || r.captureRelease.Holding() ||
        GetDisplayConfirm().BlocksInput() || controls::Screen().BlocksInput()) {
        std::memset(state, 0, 256);   // the key being bound does not also act in the menu
        return;
    }
    int n = 0;
    const bool* keys = r.platform.KeyboardState(&n);
    FillDIKeyboardState(keys, n, state);
}

// Engine pad device `slot` (0-3) belongs to input set `slot` = player slot + 1 and reads that
// player's controller (Settings().devices, input/EngineInput.h PadRouting).
bool PollJoystick(int slot, void* diJoyState)
{
    Runtime& r = R();
    if (slot < 0 || slot >= kMaxLocalPlayers || !diJoyState)
        return false;
    DIJoyState* out = static_cast<DIJoyState*>(diJoyState);
    PadState pads[kMaxLocalPlayers];
    PadStates(pads);
    const options::CaptureTarget& t = options::CurrentCapture();
    bool capturing = (t.active && t.device == DeviceKind::Gamepad && t.set == slot) || options::CurrentDeviceCapture().Active() ||
                     r.captureRelease.Holding() || GetDisplayConfirm().BlocksInput() ||   // the keys answer the display prompt, not the menu
                     controls::Screen().BlocksInput();   // the Controls screen takes every key and button
    int padSlot = r.routing.slot[slot];
    if (capturing && padSlot >= 0)
        pads[padSlot] = PadState(), pads[padSlot].connected = true;   // the button being captured does not act in the menu
    else if (padSlot >= 0)   // a join offer's buttons answer the offer, not the menu (game/PadJoin.h)
        for (PadButton x : { PadButton::South, PadButton::North })
            if (join::Join().Masks(padSlot, x))
                pads[padSlot].buttons[(int)ApplyFaceMapping(x, pads[padSlot].info.family, r.pads.GetFaceMapping())] = false;
    bool filled = FillEnginePad(r.routing, slot, pads, Settings().nintendoLayout, out);
#if PMR_ENH_DEVELOPER
    // PMR_ENH_INPUT_LOG=1 (developer): every 2 s per engine pad slot, routing and what the engine gets.
    static const bool inputLog = std::getenv("PMR_ENH_INPUT_LOG") != nullptr;
    static uint64_t lastLog[kMaxLocalPlayers];
    if (inputLog && NowMs() - lastLog[slot] > 2000) {
        lastLog[slot] = NowMs();
        const unsigned char* b = (const unsigned char*)out + 0x30;   // DIJOYSTATE rgbButtons
        int nj = 0;
        SDL_JoystickID* js = SDL_GetJoysticks(&nj);
        int ng = 0;
        SDL_JoystickID* gs = SDL_GetGamepads(&ng);
        SDL_free(js);
        SDL_free(gs);
        SDL_Log("pmr: input slot %d (sdl joysticks %d gamepads %d, pads %d%d%d%d) pad %d connected %d filled %d mask 0x%X x %d buttons %02X %02X %02X %02X",
                slot, nj, ng, (int)pads[0].connected, (int)pads[1].connected, (int)pads[2].connected, (int)pads[3].connected, padSlot, padSlot >= 0 ? (int)pads[padSlot].connected : -1, (int)filled, r.routing.EngineMask(),
                (int)((const int32_t*)out)[0], b[0], b[1], b[2], b[3]);
    }
#endif
    return filled;
}

unsigned ConnectedPadMask()
{
    return R().routing.EngineMask();
}

void RumbleConstant(int slot, int force, unsigned durationMs)
{
    Runtime& r = R();
    int padSlot = slot >= 0 && slot < kMaxLocalPlayers ? r.routing.slot[slot] : -1;
    if (padSlot >= 0)
        r.pads.Rumble(padSlot, RumbleFromConstant(force, durationMs, Settings().rumble));
}

void RumbleStop(int slot)
{
    Runtime& r = R();
    int padSlot = slot >= 0 && slot < kMaxLocalPlayers ? r.routing.slot[slot] : -1;
    if (padSlot >= 0)
        r.pads.Rumble(padSlot, RumbleCommand());
}

} } }
