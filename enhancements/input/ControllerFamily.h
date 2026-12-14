// Controller family detection, for button labels / glyphs and default bindings.
// Order of evidence: SDL3's gamepad type (SDL_GetGamepadType, which knows the HIDAPI-driven pads)
// first, then USB / Bluetooth vendor and product ids, then the device name.
#pragma once

#include <cstdint>
#include <string>

namespace pmr { namespace enh {

enum class ControllerFamily : int
{
    Generic = 0,      // unknown pad: positional names / Xbox-style labels
    Xbox,             // Xbox 360, One, Series (and XInput-compatible third-party pads)
    PlayStation,      // DualShock 3/4, DualSense
    Nintendo,         // Switch Pro, Joy-Con pair, NSO controllers
    GameCube,         // GameCube pads through adapters
    SteamController,  // Valve Steam Controller
    SteamDeck,        // Steam Deck built-in controls
    Keyboard,
    Count
};

// Finer detail where labels differ inside a family.
enum class ControllerVariant : int
{
    None = 0,
    Xbox360,
    XboxOne,          // One / Series
    PS3,
    PS4,
    PS5,
    SwitchPro,
    JoyConPair,
    JoyConLeft,
    JoyConRight,
    SteamController2026,  // the second Steam Controller (28DE:1302-1305): two sticks, L4/L5/R4/R5 (Steam Deck labels)
};

struct ControllerInfo
{
    ControllerFamily family = ControllerFamily::Generic;
    ControllerVariant variant = ControllerVariant::None;
};

// Mirror of SDL_GamepadType values (SDL3 SDL_gamepad.h) so this file needs no SDL header.
enum class SdlGamepadType : int
{
    Unknown = 0,
    Standard,
    Xbox360,
    XboxOne,
    PS3,
    PS4,
    PS5,
    NintendoSwitchPro,
    NintendoSwitchJoyConLeft,
    NintendoSwitchJoyConRight,
    NintendoSwitchJoyConPair,
    GameCube,
    Steam,            // SDL_GAMEPAD_TYPE_STEAM (SDL 3.4.20; older SDL3 headers end at GameCube)
};

// USB vendor ids used for the fallback.
const uint16_t kVendorMicrosoft = 0x045E;
const uint16_t kVendorSony = 0x054C;
const uint16_t kVendorNintendo = 0x057E;
const uint16_t kVendorValve = 0x28DE;
// Steam Input's virtual gamepad (an Xbox 360-style pad Steam presents for whatever controller is in the player's
// hands). SDL3 normally reports the physical controller's ids for it (Steam's virtual gamepad info); when it cannot,
// the game sees these ids, which say nothing about the controller held.
const uint16_t kProductSteamVirtualGamepad = 0x11FF;
// Valve product ids (SDL 3.4.16 src/joystick/controller_list.h): the first Steam Controller (2015: 0x1102 wired,
// 0x1142 wireless receiver, 0x1105 / 0x1106 Bluetooth LE; 0x1101 / 0x1201 / 0x1202 prototypes), the Steam Deck's
// built-in controls (0x1205) and the second Steam Controller (0x1302 wired, 0x1303 BLE, 0x1304 / 0x1305 receivers).
const uint16_t kProductSteamDeck = 0x1205;
inline bool IsSteamController2026Product(uint16_t product) { return product >= 0x1302 && product <= 0x1305; }

ControllerInfo FamilyFromSdlType(SdlGamepadType type);
ControllerInfo FamilyFromIds(uint16_t vendor, uint16_t product);
// Combined rule: SDL type if it is specific, else ids, else Generic. `steamHandle` != 0 means the
// pad is a Steam Input virtual device (SDL_GetGamepadSteamHandle); its real type is then taken
// from the SDL type if known.
ControllerInfo DetectController(SdlGamepadType type, uint16_t vendor, uint16_t product, uint64_t steamHandle);

const char* ControllerFamilyName(ControllerFamily f);   // config names: "Xbox", "PlayStation", ...
bool ControllerFamilyFromName(const char* name, ControllerFamily* out);
const char* ControllerVariantName(ControllerVariant v); // log names: "None", "Xbox360", "SteamController2026", ...

// Steam Input duplicates. When Steam drives a controller for the game (the game launched by Steam with Steam Input on)
// the game should see only Steam's virtual gamepad: SDL ignores the virtual pad unless Steam allows it
// (SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD) and Steam then hides the real pads (SDL_GAMECONTROLLER_IGNORE_DEVICES).
// If both still arrive, the virtual pad carries the real controller's ids plus a Steam Input handle
// (SDL_GetGamepadSteamHandle != 0) and the raw pad has the same ids and no handle: the raw one is the duplicate (it
// would give the same controller a second slot = a phantom Player 2, or double input).
struct PadIdentity
{
    uint16_t vendor = 0, product = 0;
    uint64_t steamHandle = 0;   // != 0: a Steam Input virtual gamepad
    bool hidapi = false;        // read by SDL's HIDAPI driver (joystick GUID driver byte 'h')
    bool steamNamed = false;    // its name says Steam Controller (LooksLikeSteamControllerName)
};
bool IsRawPadBehindSteamInput(const PadIdentity& raw, const PadIdentity& steamVirtual);
// The other duplicate: one Valve controller through SDL's HIDAPI driver and again through a platform backend. SDL keeps
// IOKit / evdev / XInput off controllers its HIDAPI driver handles, and the GameController framework (MFi) off the pads
// on its own list, but no Valve controller is on that list (SDL 3.4.16 src/joystick/apple/SDL_mfijoystick.m
// IOS_AddMFIJoystickDevice). A platform pad (not HIDAPI, no Steam Input handle) with the HIDAPI Valve pad's ids, or
// named like a Steam controller, is the duplicate: the HIDAPI one has the paddles, the right labels and turns lizard
// mode off.
bool IsPlatformTwinOfHidapiPad(const PadIdentity& platformPad, const PadIdentity& hidapiPad);
// "Steam Controller" (SDL's HIDAPI name for both models), "Steam Ctrl (BT) ..." (the 2026 controller's Bluetooth name).
bool LooksLikeSteamControllerName(const char* name);

// SDL_HINT_JOYSTICK_HIDAPI_STEAM (and _STEAMDECK, _STEAM_HORI) are read in place of the HIDAPI master switch
// (SDL 3.4.16 src/joystick/hidapi/SDL_hidapijoystick.c SDL_HIDAPI_UpdateDrivers: driver->IsEnabled()), so turning them on
// while SDL_JOYSTICK_HIDAPI is "0" would open HID devices anyway. `hidapiMaster` = the SDL_JOYSTICK_HIDAPI value
// (environment or hint; nullptr = unset = on): the Steam hints are wanted only when the master is not off.
bool WantSteamHidapiHints(const char* hidapiMaster);
// The value ConfigureGamepadHints gives those three hints: "1" (on), "0" (off) or nullptr (left alone: the master is
// off). On macOS they are off: a Steam Controller is a mouse / keyboard HID device there, opening it needs the
// Input Monitoring permission (and an ad-hoc signed build loses the grant at every new build), so this version does
// not read Valve controllers directly on macOS; Steam Input's virtual pad still works when
// Steam starts the game. An SDL_JOYSTICK_HIDAPI_STEAM=1 environment variable still wins (default priority).
const char* SteamHidapiHintValue(const char* hidapiMaster, bool macOS);

// One line per device event for the logs (input/sdl3/GamepadsSDL3: SDL_Log on stderr in every build, the content log in
// developer builds), so a player's log says what SDL made of a controller:
//   pad slot 1 opened: "Steam Controller" 28DE:1142 sdl-type standard mapping yes driver hidapi family SteamController
//   variant None face A/B/X/Y steam-input no
struct PadReport
{
    const char* event = "";        // "opened", "closed", "skipped", "not a gamepad"
    int slot = -1;                 // 1-based; -1 none
    const char* name = nullptr;
    uint16_t vendor = 0, product = 0;
    const char* sdlType = nullptr; // SDL_GetGamepadStringForType ("standard", "xbox360", ...), nullptr = not a gamepad
    bool mapping = false;          // SDL has a gamepad mapping for it
    const char* driver = nullptr;  // from the joystick GUID: "hidapi", "virtual", "xinput", ... (nullptr = not shown)
    ControllerInfo info;
    const char* face = nullptr;    // the printed face labels, "A/B/X/Y" (South/East/West/North)
    uint64_t steamHandle = 0;
    const char* note = nullptr;    // why (skipped / not a gamepad)
};
std::string FormatPadReport(const PadReport& r);

} }
