// Checks of the SDL3 backend that need no window or GL (run with SDL_VIDEO_DRIVER=dummy).
#include "audio/Fsound.h"
#include "game/HookApi.h"
#include "game/SplitScreen.h"
#include "input/EngineInput.h"
#include "input/InputLog.h"
#include "input/PromptText.h"
#include "input/sdl3/GamepadsSDL3.h"
#include "platform/sdl3/PlatformSDL3.h"
#if PMR_ENH_DEVELOPER
#include "input/sdl3/ScriptedInputSDL3.h"
#endif

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace pmr;
using namespace pmr::enh;

static int g_failed = 0;
static int g_checks = 0;
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failed++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

#if PMR_ENH_DEVELOPER
// Scripted input enters as real devices: key events through the SDL queue into the platform's key state,
// virtual gamepads opened by GamepadsSDL3 with the family of the chosen ids.
static void TestScriptedInput(platform::PlatformSDL3& p)
{
    CHECK(ScriptedInputSDL3::ScancodeFromName("RETURN") == SDL_SCANCODE_RETURN);
    CHECK(ScriptedInputSDL3::ScancodeFromName("Left_Alt") == SDL_SCANCODE_LALT);
    CHECK(ScriptedInputSDL3::ScancodeFromName("nosuchkey") == 0);
    CHECK(ScriptedInputSDL3::GamepadButtonFromName("south") == SDL_GAMEPAD_BUTTON_SOUTH);
    CHECK(ScriptedInputSDL3::GamepadButtonFromName("dpup") == SDL_GAMEPAD_BUTTON_DPAD_UP);
    CHECK(ScriptedInputSDL3::GamepadAxisFromName("righttrigger") == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);

    GamepadsSDL3 pads;
    CHECK(pads.Init());
    int before = pads.ConnectedCount();
    ScriptedInputSDL3 s;
    CHECK(s.LoadText("key RETURN down\npad0 connect ps5\npad0 button south down\npad0 axis leftx -1\n"
                     "pad0 axis righttrigger 1\nwait_frame 1\nkey RETURN up\npad0 button south up\nsnapshot x\n"
                     "wait_frame 1\npad1 button a tap\nwait_frame 1\npad0 disconnect\nquit\n",
                     SDL_GetBasePath() ? SDL_GetBasePath() : "."));
    auto frame = [&](uint64_t ms, bool* keyEvent) {
        s.Tick(ms, 0);
        platform::Event e;
        while (p.PollEvent(&e))
            if (e.type == platform::EventType::KeyDown && e.a == SDL_SCANCODE_RETURN)
                *keyEvent = true;
        SDL_PumpEvents();
        pads.Update();
    };
    bool keyEvent = false;
    frame(10, &keyEvent);
    int n = 0;
    const bool* keys = p.KeyboardState(&n);
    CHECK(keyEvent);
    CHECK(keys && n > SDL_SCANCODE_RETURN && keys[SDL_SCANCODE_RETURN]);
    CHECK(pads.ConnectedCount() == before + 1);
    int slot = -1;
    for (int i = 0; i < kMaxPadSlots; i++)
        if (pads.State(i).connected && pads.State(i).vendor == 0x054C)
            slot = i;
    CHECK(slot >= 0);
    if (slot >= 0) {
        const PadState& st = pads.State(slot);
        CHECK(st.info.family == ControllerFamily::PlayStation);
        CHECK(st.buttons[(int)PadButton::South]);
        CHECK(st.axes[(int)PadAxis::LeftX] < -0.99f);
        CHECK(st.axes[(int)PadAxis::RightTrigger] > 0.99f && st.buttons[(int)PadButton::RightTrigger]);
        CHECK(st.axes[(int)PadAxis::LeftTrigger] < 0.01f && !st.buttons[(int)PadButton::LeftTrigger]);
        CHECK(pads.NewlyPressed(slot, PadButton::South));
    }
    frame(26, &keyEvent);
    keys = p.KeyboardState(&n);
    CHECK(!keys[SDL_SCANCODE_RETURN]);
    if (slot >= 0)
        CHECK(!pads.State(slot).buttons[(int)PadButton::South]);
    std::string shot;
    CHECK(s.TakeSnapshot(&shot) && shot == "x");
    frame(42, &keyEvent);   // pad1 (not connected yet) is connected as an Xbox pad by its first button
    CHECK(pads.ConnectedCount() == before + 2);
    bool xbox = false;
    for (int i = 0; i < kMaxPadSlots; i++)
        xbox |= pads.State(i).connected && pads.State(i).vendor == 0x045E && pads.State(i).info.family == ControllerFamily::Xbox;
    CHECK(xbox);
    frame(58, &keyEvent);
    CHECK(pads.ConnectedCount() == before + 1);
    CHECK(s.TakeQuit());
    s.Shutdown();
    SDL_PumpEvents();
    CHECK(pads.ConnectedCount() == before);
    pads.Shutdown();
}
#endif

// Valve controllers and unknown devices as SDL virtual joysticks with their USB ids (a Steam Controller
// "not recognized properly" on the macOS release): the slot Player 1 gets with Controller = Auto, the family, the
// labels and button images, and the log lines (SDL_Log, captured here) that say what SDL made of each device.
static std::vector<std::string> g_logLines;
static void SDLCALL CaptureLog(void*, int, SDL_LogPriority, const char* message)
{
    g_logLines.push_back(message ? message : "");
}
static bool Logged(const char* a, const char* b = nullptr, const char* c = nullptr)
{
    for (const std::string& l : g_logLines)
        if (l.find(a) != std::string::npos && (!b || l.find(b) != std::string::npos) && (!c || l.find(c) != std::string::npos))
            return true;
    return false;
}
static SDL_JoystickID AttachPad(uint16_t vendor, uint16_t product, const char* name, SDL_JoystickType type = SDL_JOYSTICK_TYPE_GAMEPAD,
                                int buttons = SDL_GAMEPAD_BUTTON_MISC1, int axes = SDL_GAMEPAD_AXIS_COUNT)
{
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = (Uint16)type;
    d.vendor_id = vendor;
    d.product_id = product;
    d.naxes = (Uint16)axes;
    d.nbuttons = (Uint16)buttons;
    d.name = name;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
    SDL_UpdateJoysticks();
    SDL_PumpEvents();
    return id;
}
static int SlotWith(const GamepadsSDL3& pads, uint16_t vendor, uint16_t product)
{
    for (int i = 0; i < kMaxPadSlots; i++)
        if (pads.State(i).connected && pads.State(i).vendor == vendor && pads.State(i).product == product)
            return i;
    return -1;
}

static void TestValveAndUnknownPads()
{
    // Hints (ConfigureGamepadHints, called by PlatformSDL3::Init before SDL_Init): the Steam HIDAPI drivers are on
    // unless SDL_JOYSTICK_HIDAPI is off, and then they stay unset so no HID device is opened (headless runs).
    const char* steamHint = SDL_GetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM);
#if defined(__APPLE__)
    CHECK(steamHint && std::strcmp(steamHint, "0") == 0);   // off on macOS (SteamHidapiHintValue)
#else
    if (WantSteamHidapiHints(std::getenv("SDL_JOYSTICK_HIDAPI")))
        CHECK(steamHint && std::strcmp(steamHint, "1") == 0);
    else
#endif
#if !defined(__APPLE__)
        CHECK(steamHint == nullptr || std::strcmp(steamHint, "1") != 0);
#endif
    std::printf("hints: SDL_JOYSTICK_HIDAPI=%s -> SDL_JOYSTICK_HIDAPI_STEAM=%s\n", std::getenv("SDL_JOYSTICK_HIDAPI") ? std::getenv("SDL_JOYSTICK_HIDAPI") : "(unset)",
                steamHint ? steamHint : "(unset)");

    SDL_LogOutputFunction oldFn = nullptr;
    void* oldUser = nullptr;
    SDL_GetLogOutputFunction(&oldFn, &oldUser);
    g_logLines.clear();
    SDL_SetLogOutputFunction(&CaptureLog, nullptr);

    GamepadsSDL3 pads;
    CHECK(pads.Init());
    int before = pads.ConnectedCount();
    CHECK(Logged("pmr: input: start: SDL ", " joysticks "));

    // The first Steam Controller through its wireless receiver (SDL's HIDAPI driver names it "Steam Controller").
    SDL_JoystickID steam = AttachPad(kVendorValve, 0x1142, "Steam Controller");
    CHECK(steam != 0);
    CHECK(pads.ConnectedCount() == before + 1);
    int slot = SlotWith(pads, kVendorValve, 0x1142);
    CHECK(slot >= 0);
    if (slot >= 0) {
        const PadState& st = pads.State(slot);
        CHECK(st.info.family == ControllerFamily::SteamController && st.info.variant == ControllerVariant::None);
        CHECK(st.faceLabels[0] == FaceLabel::A && st.faceLabels[1] == FaceLabel::B && st.faceLabels[3] == FaceLabel::Y);
        CHECK(std::strcmp(pads.Label(slot, PadButton::South), "A") == 0);
        CHECK(std::strcmp(pads.Label(slot, PadButton::LeftStick), "Stick") == 0);
        CHECK(pads.Resolve(slot, PadButton::South) == PadButton::South);   // A confirms, in the Xbox position
        PromptGlyphs g = PromptGlyphsForPad(DefaultGamepadBindings(1), st, FaceMapping::ByLabel);
        CHECK(g.Accept() && std::strcmp(g.Accept(), "A") == 0);
        CHECK(g.AcceptArt() && std::strcmp(g.AcceptArt(), "steam_A") == 0);
        CHECK(g.BackArt() && std::strcmp(g.BackArt(), "steam_Y") == 0);
        // Player 1 (keyboard + Controller = Auto) gets it when it is the only pad.
        PlayerDevices devices[kMaxLocalPlayers];
        for (int p = 0; p < kMaxLocalPlayers; p++)
            devices[p] = DefaultPlayerDevices(p + 1);
        PadState states[kMaxLocalPlayers];
        for (int i = 0; i < kMaxLocalPlayers; i++)
            states[i] = pads.State(i);
        PadRouting r = RoutePads(devices, states);
        if (before == 0)
            CHECK(r.slot[0] == slot && r.slot[1] == -1);
        char want[64];
        std::snprintf(want, sizeof want, "pad slot %d opened: \"Steam Controller\" 28DE:1142 sdl-type ", slot + 1);
        CHECK(Logged(want, "mapping yes driver virtual family SteamController variant None face A/B/X/Y steam-input no"));
    }

    // The second Steam Controller (2026): the Steam Deck's labels.
    SDL_JoystickID steam2 = AttachPad(kVendorValve, 0x1302, "Steam Controller");
    int slot2 = SlotWith(pads, kVendorValve, 0x1302);
    CHECK(steam2 != 0 && slot2 >= 0);
    if (slot2 >= 0) {
        CHECK(pads.State(slot2).info.family == ControllerFamily::SteamController);
        CHECK(pads.State(slot2).info.variant == ControllerVariant::SteamController2026);
        CHECK(std::strcmp(pads.Label(slot2, PadButton::LeftStick), "L3") == 0);
        CHECK(std::strcmp(pads.Label(slot2, PadButton::LeftPaddle1), "L4") == 0);
        CHECK(Logged("28DE:1302", "family SteamController variant SteamController2026"));
    }

    // A gamepad SDL knows nothing about: generic (Xbox-style) labels and images, logged with SDL's type.
    SDL_JoystickID unknown = AttachPad(0x1234, 0xABCD, "Unknown Pad");
    int slot3 = SlotWith(pads, 0x1234, 0xABCD);
    CHECK(unknown != 0 && slot3 >= 0);
    if (slot3 >= 0) {
        const PadState& st = pads.State(slot3);
        CHECK(st.info.family == ControllerFamily::Generic);
        PromptGlyphs g = PromptGlyphsForPad(DefaultGamepadBindings(1), st, FaceMapping::ByLabel);
        CHECK(g.AcceptArt() && std::strcmp(g.AcceptArt(), "xbox_A") == 0);
        CHECK(Logged("\"Unknown Pad\" 1234:ABCD sdl-type ", "mapping yes", "family Generic"));
    }

    // A joystick that is no gamepad (no mapping): not opened, but named in the log.
    SDL_JoystickID stick = AttachPad(0x1234, 0x9999, "Flight Stick", SDL_JOYSTICK_TYPE_FLIGHT_STICK, 4, 3);
    CHECK(stick != 0);
    CHECK(SlotWith(pads, 0x1234, 0x9999) < 0);
    if (!SDL_IsGamepad(stick))
        CHECK(Logged("pad not a gamepad: \"Flight Stick\" 1234:9999 sdl-type none mapping no", "not used"));
    else
        std::printf("note: SDL maps the virtual flight stick as a gamepad\n");

    // The diagnosis line: the Valve gamepads open; HID is not listed while SDL_JOYSTICK_HIDAPI is off.
    pads.Diagnose();
    CHECK(Logged("pmr: input: valve: gamepads ", "28DE:1142 slot", "28DE:1302 slot"));
    if (!WantSteamHidapiHints(std::getenv("SDL_JOYSTICK_HIDAPI")))
        CHECK(Logged("valve: gamepads ", "hid not checked (SDL_JOYSTICK_HIDAPI off)"));

    // Unplugging: closed lines, the slots free.
    SDL_DetachVirtualJoystick(steam);
    SDL_DetachVirtualJoystick(steam2);
    SDL_DetachVirtualJoystick(unknown);
    SDL_DetachVirtualJoystick(stick);
    SDL_UpdateJoysticks();
    SDL_PumpEvents();
    CHECK(pads.ConnectedCount() == before);
    CHECK(Logged("opened", "28DE:1142") && Logged("closed: \"Steam Controller\" 28DE:1142"));
    pads.Shutdown();
    SDL_SetLogOutputFunction(oldFn, oldUser);
    for (const std::string& l : g_logLines)
        std::printf("log: %s\n", l.c_str());
}

// Local multiplayer (four-players hooks): the player count behind the main menu's number-of-players path (the
// controllers come from GamepadsSDL3's routed-pad source) and the developer view probe's line.
static void TestLocalMultiplayer()
{
    // Local multiplayer menu: players with a device, counted from player 1 while consecutive.
    EnhancedSettings ms;
    for (int p = 0; p < kMaxLocalPlayers; p++)
        ms.devices[p] = PlayerDevices();
    ms.devices[0].keyboard = true;
    CHECK(LeadingPlayersWithDevices(ms, 0) == 1);
    CHECK(LeadingPlayersWithDevices(ms, 0x1) == 1);
    CHECK(LeadingPlayersWithDevices(ms, 0x3) == 2);
    CHECK(LeadingPlayersWithDevices(ms, 0xB) == 2);      // player 3 has none: player 4 does not count
    CHECK(LeadingPlayersWithDevices(ms, 0xF) == 4);
    ms.devices[1].keyboard = true;
    ms.keyboard[1] = DefaultKeyboardBindings(2);
    CHECK(LeadingPlayersWithDevices(ms, 0) == (ms.keyboard[1].Empty() ? 1 : 2));
    ms.keyboard[1] = BindingSet();                        // keyboard on, nothing bound
    CHECK(LeadingPlayersWithDevices(ms, 0) == 1);
    CHECK(!MultiplayerMenuOffered(1) && MultiplayerMenuOffered(2) && MultiplayerMenuOffered(4));
    // Prompts of a player without a routed controller: own keys only with an Interface Accept key.
    PlayerDevices d2 = DefaultPlayerDevices(2);
    CHECK(PromptsShowController(d2, InitialBindings(DeviceKind::Keyboard, 2), false));      // unbound: the pad's "A"
    CHECK(!PromptsShowController(DefaultPlayerDevices(1), InitialBindings(DeviceKind::Keyboard, 1), false));
    d2.keyboard = true;
    CHECK(PromptsShowController(d2, BindingSet(), false));                                  // keyboard on, no keys
    CHECK(!PromptsShowController(d2, DefaultKeyboardBindings(2), false));
    CHECK(PromptsShowController(d2, DefaultKeyboardBindings(2), true));
    d2.keyboard = false;
    d2.pad = kPadNone;
    CHECK(!PromptsShowController(d2, BindingSet(), false));                                  // no device at all: "UNBOUND"
    // View probe line.
    int views[2 * kViewProbeValues];
    for (int& v : views)
        v = -1;
    views[kViewOn] = 0;
    int* v1 = views + kViewProbeValues;
    v1[kViewOn] = 1;
    v1[kViewX] = 0; v1[kViewY] = 0; v1[kViewW] = 640; v1[kViewH] = 240;
    v1[kViewPlayer] = 1; v1[kViewInputSet] = 0; v1[kViewThing] = 1;
    v1[kViewVelX] = 300; v1[kViewVelY] = 400; v1[kViewVelZ] = 0; v1[kViewAccel] = 2;
    CHECK(FormatViewProbe(2, 2, views, 2, false) == "views mode 2 cams 2 | v1 0,0 640x240 p 1 set 0 speed 5.0 acc 2");
    CHECK(FormatViewProbe(2, 2, views, 2, true) == "views mode 2 cams 2 | v1 0,0 640x240 p 1 set 0");
    v1[kViewThing] = 0;
    CHECK(FormatViewProbe(2, 2, views, 2, false) == "views mode 2 cams 2 | v1 0,0 640x240 p 1 set 0 speed - acc 2");
}

int main()
{
    // The key table is in USB HID usages; SDL3's scancodes are the same numbers.
    CHECK(DikFromScancode(SDL_SCANCODE_W) == 0x11);
    CHECK(DikFromScancode(SDL_SCANCODE_KP_ENTER) == 0x9C);
    CHECK(DikFromScancode(SDL_SCANCODE_RCTRL) == 0x9D);
    CHECK(DikFromScancode(SDL_SCANCODE_UP) == 0xC8);
    CHECK(DikFromScancode(SDL_SCANCODE_RALT) == 0xB8);
    CHECK(DikFromScancode(SDL_SCANCODE_KP_7) == 0x47);
    // PadButton numbering follows SDL_GamepadButton (static_asserts in GamepadsSDL3.cpp).
    CHECK((int)PadButton::DpadRight == (int)SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    TestLocalMultiplayer();

    // input.log: opened before SDL_Init as hooks::Startup does, in a scratch folder.
    std::error_code ec;
    std::filesystem::path logDir = std::filesystem::temp_directory_path(ec) / "pmr_enh_sdl3_input_log";
    std::filesystem::create_directories(logDir, ec);
    OpenInputLog(logDir.string());
    CHECK(InputLog().IsOpen());

    platform::PlatformSDL3 p;
    bool ok = p.Init("", "pmr-enh-test");
    CHECK(ok);
    if (ok) {
        CHECK(p.TicksNs() > 0);
        uint64_t t0 = p.TicksNs();
        p.SleepNs(2000000);
        CHECK(p.TicksNs() - t0 >= 1000000);
        CHECK(!p.UserDataPath().empty());
        int n = 0;
        CHECK(p.KeyboardState(&n) != nullptr && n > 200);
        GamepadsSDL3 pads;
        CHECK(pads.Init());
        pads.Update();
        CHECK(pads.ConnectedCount() >= 0);
        // A slot without a pad reads as disconnected, centred hats.
        DIJoyState js;
        FillDIJoyState(pads.State(3), FaceMapping::ByLabel, &js);
        CHECK(js.pov[0] == 0xFFFF);
        pads.Shutdown();
        TestValveAndUnknownPads();
        {
            std::ifstream in(InputLogPath(logDir.string()), std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            CHECK(text.find("pmr: input: log of this start") == 0);
            CHECK(text.find("pmr: input: start: SDL ") != std::string::npos);
            CHECK(text.find("pmr: input: pad slot ") != std::string::npos && text.find("28DE:1302") != std::string::npos);
            CHECK(text.find("pmr: input: valve: gamepads ") != std::string::npos && text.find("steam client ") != std::string::npos);
            CHECK(text.size() <= kInputLogMaxBytes);
            std::printf("input.log (%zu bytes):\n%s", text.size(), text.c_str());
        }
#if PMR_ENH_DEVELOPER
        TestScriptedInput(p);
#endif
        // FMOD replacement on the platform's audio stream (dummy driver): the device pulls the mix.
        static platform::PlatformSDL3* s_p = nullptr;
        static int s_mixCalls = 0;
        s_p = &p;
        audio::OutputDevice dev = {
            nullptr,
            [](void*, int rate, void (*mix)(void*, float*, int), void* mixUser) {
                platform::AudioSpec spec;
                spec.sampleRate = rate;
                spec.channels = 2;
                struct Ctx { void (*mix)(void*, float*, int); void* user; };
                static Ctx ctx;
                ctx.mix = mix;
                ctx.user = mixUser;
                return s_p->OpenAudio(spec, [](void* u, float* out, int frames) {
                    Ctx* c = static_cast<Ctx*>(u);
                    c->mix(c->user, out, frames);
                    s_mixCalls++;
                }, &ctx);
            },
            [](void*) { s_p->CloseAudio(); } };
        audio::SetOutputDevice(&dev);
        CHECK(FSOUND_Init(44100, 32, 0));
        std::vector<int16_t> tone(22050);
        for (size_t i = 0; i < tone.size(); i++)
            tone[i] = (int16_t)((i / 50) % 2 ? 8000 : -8000);
        FSOUND_SAMPLE* smp = FSOUND_Sample_Load(FSOUND_FREE, (const char*)tone.data(), 0x98131, 0, (int)(tone.size() * 2));
        CHECK(smp != nullptr);
        int ch = FSOUND_PlaySoundEx(FSOUND_FREE, smp, nullptr, 0);
        CHECK(ch >= 4096);
        for (int i = 0; i < 50 && s_mixCalls == 0; i++)
            p.SleepNs(10000000);
        CHECK(s_mixCalls > 0);
        FSOUND_Close();
        audio::SetOutputDevice(nullptr);
        p.Shutdown();
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
