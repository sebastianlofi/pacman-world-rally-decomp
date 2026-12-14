// Conversion between SDL-side input (USB HID scancodes, positional gamepad state) and what the
// engine's DirectInput code expects, so the engine's input classes and button maps stay unchanged.
//
// Keyboard (C4773B0::Poll, 0x00477570): the engine reads a 256-byte DirectInput key state
// (GetDeviceState(0x100)) indexed by DIK scan code. Settings.ini key names are the DIK names
// without the prefix, looked up by KeyCodeFromName_477460 (0x00477460) in the table at 0x0050AE38
// plus 15 aliases at 0x0050B238 (BACKSPACE, LALT, UPARROW, PGDN, ...).
//
// Joysticks (C478400::Update, 0x00477870): the engine reads a DIJOYSTATE (0x50 bytes: 8 axes,
// 4 POV hats, 32 buttons) with the axis range set to -65535..65535 (0x00478420). Its button
// numbers, named by the table at 0x0050B2B0 (used by C478400::GetPressedName, 0x00477B30), are:
//   0x00-0x1F  buttons "0".."31"
//   0x20-0x27  axis +   "X Axis +", "Y Axis +", "Z Axis +", "Rot X/Y/Z Axis +", "Slider0/1 +"
//   0x28-0x2F  axis -   (same order)
//   0x30-0x3F  hats     "POV0 Up".."POV3 Up", then Right, Down, Left (4 each)
// (GetPressedName skips 0x20-0x2F, the axes, when it reports the pressed button.)
//
// The enhanced gamepad slot fills that DIJOYSTATE from SDL3 (FillDIJoyState), so the engine's
// joystick code and its [ButtonMap Joystick<n>] maps work as they are:
//   buttons  PadButton numbering (0 South ... 22 RightTrigger); D-pad also as POV0
//   axes     X/Y = left stick, Rot X/Rot Y = right stick, Slider0/1 = left/right trigger (0..65535)
// Nintendo / GameCube pads with FaceMapping::ByLabel report the button carrying the label an Xbox
// pad has at that position, so "South" in a map means "the button labelled A" there.
#pragma once

#include "input/Bindings.h"
#include "input/PadState.h"

#include <cstdint>

namespace pmr { namespace enh {

// ---- keyboard ----
// DIK scan code for a USB HID usage (= SDL_Scancode value), 0 if the key has no DIK code.
int DikFromScancode(int usbUsage);
// USB HID usage for a DIK code, 0 if none.
int ScancodeFromDik(int dik);
// The game's key name for a DIK code ("ESCAPE", "NUMPADENTER"...), null if none.
const char* DikName(int dik);
// Key name (case-insensitive, including the game's aliases such as "UPARROW") -> DIK code, -1 if unknown.
int DikFromName(const char* name);
// Builds the engine's 256-byte key state (0x80 = down) from SDL's keyboard state array.
void FillDIKeyboardState(const bool* scancodeDown, int scancodeCount, uint8_t out[256]);

// ---- joysticks ----
struct DIJoyState
{
    int32_t axes[8];      // X, Y, Z, Rot X, Rot Y, Rot Z, Slider0, Slider1 (-65535..65535)
    uint32_t pov[4];      // hundredths of a degree clockwise from up; 0xFFFF = centred
    uint8_t buttons[32];  // 0x80 = down
};
static_assert(sizeof(DIJoyState) == 0x50, "DIJOYSTATE is 0x50 bytes (PadState478400)");

const int kEngineAxisRange = 65535;
enum EngineJoyAxis { kJoyX = 0, kJoyY, kJoyZ, kJoyRotX, kJoyRotY, kJoyRotZ, kJoySlider0, kJoySlider1 };

void FillDIJoyState(const PadState& pad, FaceMapping mapping, DIJoyState* out);

// ---- local players: button-map groups and per-player pads ----
// GameSettings_Process::m_buttonMaps[8] (+0x20) holds the maps the input sets use.
// Original: ButtonMapSection_ (0x0046AB90) puts [ButtonMap Keyboard1..2] in groups 0-1 and
// [ButtonMap Joystick1..4] in groups 2-5; GameSettings_Process_Game::DeviceAttached (0x00413AF0)
// gives the keyboard in input set 0 / 1 group 0 / 1 (sets 2-3 never get the keyboard:
// IO::InputManager's Create_ 0x00476660 attaches it to sets 0 and 1 only), and every joystick a
// map by MODEL (group 3 "Logitech (Cordless) RumblePad 2 USB", 4 "Logitech MOMO Force USB",
// 5 "Logitech Driving Force (Pro) USB", else group 2): all ordinary pads share Joystick1's map.
// Pad i (C4785E0 slot i) goes to input set i = player i + 1.
// Enhanced: one map per player and device: groups 0-3 = [ButtonMap Keyboard1..4] (player n's
// keys, the keyboard attached to all four sets), groups 4-7 = [ButtonMap Joystick1..4] (player
// n's controller). The built-in defaults (CreateButtonMaps) are not added, so "unbound" stays
// unbound. Hook set 14 (four-players).
const int kEngineButtonMapGroups = 8;
const int kEngineDeviceKeyboard = 0;    // IO::InputManager::GetDeviceType
const int kEngineDeviceJoystick = 2;
int EngineKeyboardGroup(int player);    // 1..4 -> 0..3
int EnginePadGroup(int player);         // 1..4 -> 4..7
// The group ButtonMapSection_ selects for a section name ("ButtonMap Keyboard3"; any case, the
// engine reads the file upper-cased), -1 = not a supported button-map section.
int ButtonMapGroupForSection(const char* section, bool enhanced);
// The group DeviceAttached gives a device of `deviceType` in input set `set` (0-3); `deviceName`
// is the joystick's product name (original model maps). -1 = no map.
int ButtonMapForDevice(int set, int deviceType, const char* deviceName, bool enhanced);
// Input sets the keyboard is attached to (original: 0 and 1; enhanced: all four).
int KeyboardInputSets(bool enhanced);

// Which SDL3 pad slot feeds which engine pad device. Engine pad device i (= input set i = player
// i + 1) reads the controller assigned to player i + 1 (PlayerDevices, ResolvePadSlots).
struct PadRouting
{
    int slot[kMaxLocalPlayers] = { -1, -1, -1, -1 };   // pad slot (0-based) per player, -1 = none
    uint32_t padId[kMaxLocalPlayers] = {};             // PadState::id of that pad (0 = none)
    int held[kMaxLocalPlayers] = { -1, -1, -1, -1 };   // Auto players: the slot they keep, also unplugged (ResolvePadSlots)
    unsigned EngineMask() const;                      // C4785E0::EnumDevices: bit i = engine pad i present
    int PlayerOfSlot(int padSlot) const;               // 1-based player using that pad, 0 = none
    // Same controllers for every player: same slots AND the same connections. A pad unplugged and another
    // plugged into the same slot on one frame (Steam Input taking a pad over does that) keeps the slots but
    // not the device, and its player's prompts must follow.
    bool SamePads(const PadRouting& o) const;
};
// `previous`: the routing of the frame before (its Auto players keep their controllers: ResolvePadSlots `held`);
// nullptr = a fresh resolution.
PadRouting RoutePads(const PlayerDevices devices[kMaxLocalPlayers], const PadState pads[kMaxLocalPlayers],
                     const PadRouting* previous = nullptr);
// The DIJOYSTATE engine pad device `enginePad` (0-3) reads this frame: its player's controller.
// False (and a centred, released state) when the player has none.
bool FillEnginePad(const PadRouting& routing, int enginePad, const PadState pads[kMaxLocalPlayers], FaceMapping mapping,
                   DIJoyState* out);

// Engine button number for a gamepad binding (Button, AxisPositive/Negative), -1 if none.
int EngineJoyIndex(const Binding& b);
// The engine's name for a joystick button number ("0".."31", "X Axis +", "POV0 Up"), null if out of range.
const char* EngineJoyName(int index);
bool EngineJoyIndexFromName(const char* name, int* out);

} }
