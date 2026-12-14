// SDL3 gamepads: hot-plug, player slots, family detection, printed labels, state, rumble.
//
// SDL3's HIDAPI drivers handle Xbox (360 / One / Series), DualShock 4 / DualSense, Switch Pro /
// Joy-Con and the Steam Controller directly; everything else goes through the platform's own
// API with SDL's mapping database.
//
// Valve controllers (SDL 3.4.16, the SDL the macOS release bundles): the first Steam Controller (28DE:1102 wired,
// 28DE:1142 wireless receiver), the second one (28DE:1302-1305) and the Steam Deck reach the game only through SDL's
// HIDAPI drivers (or as Steam Input's virtual gamepad when Steam launches the game); the platform APIs see no gamepad
// in them, and without a HIDAPI driver the controller stays in its keyboard-and-mouse ("lizard") mode.
// ConfigureGamepadHints turns those drivers on explicitly; every device event is logged (FormatPadReport) on stderr
// (SDL_Log, release builds too) and in the content log, and a few seconds after start one line says whether a Valve
// controller is attached at USB / Bluetooth level but did not become a gamepad (HID access refused, or Steam owns it).
//
// Hooks (enhancements/hooks/06-input.patch, input-devices): the engine's four DirectInput joystick
// slots (C478400 / C4785E0, src/PMR/range3/unit_00478400.cpp) read their DIJOYSTATE from these
// slots through input/EngineInput.h FillDIJoyState; enumeration reports the connected slots.
#pragma once

#include "input/Bindings.h"
#include "input/ControllerFamily.h"
#include "input/Glyphs.h"
#include "input/PadButton.h"
#include "input/PadState.h"
#include "input/Rumble.h"

#include <cstdint>
#include <string>

union SDL_Event;
struct SDL_Gamepad;

namespace pmr { namespace enh {

const int kMaxPadSlots = 4;

// Before SDL_Init (platform/sdl3/PlatformSDL3.cpp): SDL_JOYSTICK_HIDAPI_STEAM / _STEAMDECK / _STEAM_HORI on at default
// priority (an environment variable still wins), unless SDL_JOYSTICK_HIDAPI is off (WantSteamHidapiHints): headless
// runs set SDL_JOYSTICK_HIDAPI=0 and must not open HID devices.
void ConfigureGamepadHints();
// Before SDL_Init too (platform/sdl3/RuntimeSDL3.cpp hooks::Startup): opens <dir>/input.log (input/InputLog.h; dir = the
// folder Settings.ini lives in) and routes SDL's input-category lines (HIDAPI device found / driver / open failure,
// raised to debug level for the file only) into it next to the "pmr: input:" lines.
void OpenInputLog(const std::string& dir);

class GamepadsSDL3
{
public:
    bool Init();          // opens pads already connected; installs an SDL event watch
    void Shutdown();
    void HandleEvent(const SDL_Event& e);
    void Update();        // refresh states once per logic tick
    // One log line: the Valve controllers SDL opened, the Valve HID interfaces attached (not looked at while
    // SDL_JOYSTICK_HIDAPI is off), whether the Steam client runs, macOS Input Monitoring, and (input/InputLog.h
    // ValveVerdict) the cause when a controller is attached but no Valve gamepad is open, or the Steam note.
    // Update() calls it 5 s after Init (a wireless receiver reports its controller a moment after start) and, if a
    // controller was attached but no gamepad, once more 25 s later.
    void Diagnose();

    const PadState& State(int slot) const { return m_state[slot]; }
    int ConnectedCount() const;

    // Text label / glyph for a positional button on the pad in `slot` (SDL3 printed label for face
    // buttons). With FaceMapping::ByLabel the binding's button is moved first (see Bindings.h).
    const char* Label(int slot, PadButton b) const;

    // Pressed this update but not the previous one (for rebinding capture and intro skip).
    bool NewlyPressed(int slot, PadButton b) const;
    bool AnyNewPress() const;
    const PadState& Previous(int slot) const { return m_prev[slot]; }

    void Rumble(int slot, const RumbleCommand& r);
    void SetFaceMapping(FaceMapping m) { m_faceMapping = m; }
    FaceMapping GetFaceMapping() const { return m_faceMapping; }
    // The physical button a binding written in Xbox positions refers to on this pad.
    PadButton Resolve(int slot, PadButton xboxPosition) const;

private:
    int SlotOf(uint32_t instanceId) const;
    void Open(uint32_t instanceId);
    void Close(uint32_t instanceId);
    void SteamHandleChanged(uint32_t instanceId);
    bool DropSteamDuplicates(int slot);   // true if the pad in `slot` itself was the duplicate (closed)
    static bool EventWatch(void* user, SDL_Event* e);

    SDL_Gamepad* m_pads[kMaxPadSlots] = {};
    uint32_t m_ids[kMaxPadSlots] = {};
    PadState m_state[kMaxPadSlots];
    PadState m_prev[kMaxPadSlots];
    FaceMapping m_faceMapping = FaceMapping::ByLabel;
    float m_triggerThreshold = 0.35f;
    uint64_t m_diagnoseAtMs = 0;          // 0 = done
    int m_diagnoseRuns = 0;
    // The controller each slot had last (vendor, product, name; empty = never used this session): one that comes back
    // gets its old slot, which is what a player's explicit choice (PlayerDevices::pad) and the join toasts refer to.
    std::string m_lastIdentity[kMaxPadSlots];
};

} }
