// Actions and bindings (keyboard and gamepad) per local player, loaded from / saved to
// enhancements.ini, and turned into the engine's own button maps.
//
// The engine side: Settings.ini sections [ButtonMap Keyboard1..2] and [ButtonMap Joystick1..4]
// are read by ButtonMapPair (0x004459C0) and GameSettings_Process::ButtonMapSection_ (PSP name,
// PC 0x0046AB90: keyboard sets -> groups 0-1, joystick sections -> groups 2-5), registered in
// Game::Init (0x00407010). Keys are the action names below; values are key names (keyboard) or
// button numbers (joystick); an action may appear several times. In the original only Play.exe
// writes these sections, and PMR.exe adds its built-in defaults (g_keyBindings 0x0050A318,
// GameSettings_Process::CreateButtonMaps 0x00444CF0) for what the file leaves out.
//
// Enhanced build, up to four local players: [Bindings Keyboard<n>] / [Bindings
// Gamepad<n>] in enhancements.ini hold player n's comma-separated bindings per action, [Player<n>]
// which devices drive the player (PlayerDevices). At start-up (and after a change in the Options
// menu) WritePlayerButtonMaps() regenerates [ButtonMap Keyboard1..4] / [ButtonMap Joystick1..4]
// with PadButton numbers for gamepads; the enhanced ButtonMapSection_ / DeviceAttached hooks put
// them in groups 0-3 / 4-7, one per player and device (input/EngineInput.h). Analog steering comes
// from the device's axes (IO::InputDevice axis tables), not from button maps; axis bindings here
// select which axis. Duplicate bindings are allowed everywhere (no conflict blocking).
//
// Hook (enhancements/hooks/06-input.patch, ENH-HOOK: button-maps): the enhanced
// start-up writes the maps into Settings.ini before Game::Init registers the "ButtonMap" reader
// (ButtonMapPair 0x004459C0 / GameSettings_Process::ButtonMapSection_ 0x0046AB90), so the engine
// reads them unchanged. The per-player groups need the four-players hooks (hook set 14).
#pragma once

#include "input/ControllerFamily.h"
#include "input/PadButton.h"

#include <string>
#include <vector>

namespace pmr { namespace enh {

class Ini;

// The game's action names, as they appear in Settings.ini.
enum class Action : int
{
    Accelerate = 0,
    Reverse,
    TurnLeft,
    TurnRight,
    HopPowerslide,
    FireWeapon,
    ThrowWeapon,
    DropWeapon,
    Guardian,
    PowerPellet,
    Pause,
    InterfaceUp,
    InterfaceDown,
    InterfaceLeft,
    InterfaceRight,
    InterfaceAccept,
    InterfaceBack,
    InterfacePauseAccept,
    InterfacePauseExit,
    Count
};
const int kActionCount = (int)Action::Count;

const char* ActionIniName(Action a);            // "Hop/Powerslide", "Interface Accept", ...
bool ActionFromIniName(const char* name, Action* out);

struct Binding
{
    enum Kind { Key, Button, AxisPositive, AxisNegative };
    Kind kind = Key;
    std::string keyName;              // Key: the game's key names (W, ESCAPE, RETURN, NUMPADENTER, ...)
    PadButton button = PadButton::South;
    PadAxis axis = PadAxis::LeftX;

    std::string ToString() const;     // "W", "South", "LeftStickX+", "LeftStickX-"
    static bool Parse(const std::string& text, bool gamepad, Binding* out);
    bool operator==(const Binding& o) const;
};

enum class DeviceKind { Keyboard, Gamepad };

// Local players. The engine has four input sets (IO::InputManager, m_sets[4], constructor
// 0x00476840) and GameSettings_Process_Game::GetPlayerInputSet (0x00410630) gives player n the
// set n - 1, so four local players is the engine's limit.
const int kMaxLocalPlayers = 4;

struct BindingSet
{
    DeviceKind device = DeviceKind::Keyboard;
    int index = 1;                                // the player, 1..kMaxLocalPlayers
    std::vector<Binding> actions[kActionCount];

    std::string SectionName() const;              // "Bindings Keyboard1", "Bindings Gamepad2"
    void Bind(Action a, const Binding& b);        // adds if not present in this action (the same key
                                                  // may be bound to other actions and other players)
    void Clear(Action a);
    void ClearAll();
    bool Empty() const;
    int Count() const;                            // bindings over all actions
};

// The defaults for a device type and player (`index` 1-4; "Reset to defaults").
//  - Keyboard, player 1 (also any index outside 2-4): what the original start-up gives keyboard 1: the launcher's preset (Play.exe writes
//    [ButtonMap Keyboard1] from its table at 0x004311E0: W S D A E Z C Q R Escape, Fire Weapon =
//    the Throw and Drop keys, the interface keys) merged with the defaults built into PMR.exe
//    (g_keyBindings 0x0050A318, group 0) the way GameSettings_Process::ButtonMapPair (0x004459C0)
//    merges them: a built-in entry is dropped when the ini binds its action or its key. Only the
//    network-menu keys are left over from the built-in group, and those actions are not ours.
//  - Keyboard, players 2-4: one layout each, no key shared with another player's layout, so four players
//    can share one keyboard:
//      action          player 1 (original)  player 2       player 3 (numpad)       player 4
//      Accelerate      W                    I              NUMPAD8                 T
//      Reverse         S                    K              NUMPAD5                 G
//      Turn L / R      A / D                J / L          NUMPAD4 / NUMPAD6       F / H
//      Hop/Powerslide  E                    O              NUMPAD7, NUMPAD9        Y
//      Throw / Drop    Z / C                M / PERIOD     NUMPAD1 / NUMPAD3       V / N
//      Fire Weapon     Z, C                 M, PERIOD      NUMPAD1, NUMPAD3        V, N
//      Guardian        Q                    U              NUMPAD2                 B
//      Power Pellet    R                    P              NUMPAD0                 6
//      Pause           ESCAPE               0              PAUSE, SUBTRACT         5
//      menu move       arrows               I K J L        NUMPAD8 5(2) 4 6        T G F H
//      menu accept     RETURN SPACE NPENTER U              ADD, NUMPAD0            B
//      menu back       ESCAPE               O              DECIMAL                 Y
//      pause accept    RETURN, NUMPADENTER  U              ADD, NUMPAD0            B
//      pause exit      ESCAPE               0              PAUSE, SUBTRACT         5
//    Player 3's driving keys are PMR.exe's own second keyboard map (g_keyBindings group 1, the numpad); the
//    original has no menu keys for it. These layouts are not the start state (InitialBindings): a player 2-4
//    keyboard gets its layout when the player turns the keyboard on with nothing bound (GiveKeyboardLayoutIfEmpty).
//  - Gamepad: PMR.exe's own map for a Logitech RumblePad 2 (g_keyBindings group 3, the only pad
//    with a map of its own; buttons 1-4 = West, South, East, North, 5-8 = LB RB LT RT, 9 / 10 =
//    Back / Start) with the launcher's joystick preset on top (Accelerate 2, Reverse 1, Hop 6,
//    Throw 5, Guardian 3, Power Pellet 4, Pause 10 as printed button numbers), in positions:
//    Accelerate South, Reverse West, Hop RB, Throw / Fire LB, Guardian East, Power Pellet North,
//    Pause Start, steering on the stick and the D-pad, Drop on stick / D-pad down, Back North.
BindingSet DefaultKeyboardBindings(int index);
// Fills an empty keyboard set with player `player`'s layout (DefaultKeyboardBindings); true if it did. Called when a
// player turns the keyboard on (Controls screen, Options codes, press-a-key assignment) and by Reset to Defaults for
// a player whose keyboard is on, so a player 2-4 who picks the keyboard can play at once. A set with any binding is
// left alone (the player's own keys stay).
bool GiveKeyboardLayoutIfEmpty(BindingSet* keyboard, int player);
BindingSet DefaultGamepadBindings(int index);
BindingSet DefaultBindings(DeviceKind device, int index);
// The bindings a player starts with: keyboard only player 1 has the
// preset (the original keys), players 2-4 start unbound (their layouts come when they turn the keyboard on); every player's controller starts with
// the original controller defaults, as every pad did in the original (one shared joystick map).
BindingSet InitialBindings(DeviceKind device, int player);

// Which devices drive a player. Any mix: a player may use the keyboard (several players can share
// it, each with their own key set), a controller, or both.
const int kPadNone = -1;   // no controller
const int kPadAuto = 0;    // the first connected controller no other player uses
                           // 1..kMaxLocalPlayers: that controller slot (connection order)
struct PlayerDevices
{
    bool keyboard = false;
    int pad = kPadAuto;
    bool operator==(const PlayerDevices& o) const { return keyboard == o.keyboard && pad == o.pad; }
};
// Player 1: keyboard and a controller (the original attaches the keyboard and pad 1 to input set 0);
// players 2-4: a controller.
PlayerDevices DefaultPlayerDevices(int player);
// Whose glyphs a player's button prompts show when no controller is routed to them: their own keys when their
// keyboard is on with an Interface Accept key; otherwise, if a controller may drive them, that controller's buttons
// (a generic Xbox-style pad), so a page tells players 2-4 (unbound keyboards by default) what to press once a pad is
// plugged in instead of "UNBOUND" (input/PromptText.h kPromptUnbound, what a player with no device at all, or no
// bound button, sees). With a controller routed (`padConnected`) always the controller.
bool PromptsShowController(const PlayerDevices& d, const BindingSet& keyboard, bool padConnected);
std::string PadAssignName(int pad);                     // "Auto", "None", "1".."4"
bool PadAssignFromName(const std::string& text, int* out);
// Controller slot (0-based) for each player, -1 = none: explicit assignments first (if that pad is
// connected), then Auto players in player order take the lowest connected slot nobody uses.
// `held` (optional, in / out, -1 = none): the slot each Auto player was given before. An Auto player keeps it,
// connected or not, as long as nobody chose it explicitly: when one controller disconnects, the other players'
// controllers do not move to other players, and when it comes back (GamepadsSDL3 gives it its old slot) it
// drives the same player again. An Auto player whose controller is unplugged still takes a free connected one.
void ResolvePadSlots(const PlayerDevices devices[kMaxLocalPlayers], const bool connected[kMaxLocalPlayers],
                     int slotOut[kMaxLocalPlayers], int held[kMaxLocalPlayers] = nullptr);
// Gives controller `slot` (1-based) to `player` (1-based); a player who had that slot explicitly
// goes back to Auto (a controller drives one player). Returns true if anything changed.
bool AssignPad(PlayerDevices devices[kMaxLocalPlayers], int player, int slot);

// Device reassignment from the Options menu (press-a-key capture): after Begin(player), the next
// key gives that player the keyboard (and no controller), the next controller button gives the
// player that controller (and no keyboard).
class DeviceCapture
{
public:
    void Begin(int player) { m_player = player; m_active = player >= 1 && player <= kMaxLocalPlayers; }
    bool Active() const { return m_active; }
    int Player() const { return m_player; }
    void Cancel() { m_active = false; }
    bool OnKey(PlayerDevices devices[kMaxLocalPlayers]);
    bool OnPadButton(int slot, PlayerDevices devices[kMaxLocalPlayers]);   // slot 1-based
private:
    bool m_active = false;
    int m_player = 0;
};

// Missing sections / actions keep the defaults.
void LoadBindings(const Ini& ini, BindingSet* set);
void SaveBindings(const BindingSet& set, Ini* ini);

// Writes [ButtonMap Keyboard<n>] / [ButtonMap Joystick<n>] for the engine (replacing the section).
// Keyboard values are the engine's key names; gamepad values are the engine's joystick button
// names ("0".."31" for buttons, "X Axis -" / "Slider1 +" for axis directions, see
// input/EngineInput.h). Unknown key names are dropped (the engine would reject them).
void WriteEngineButtonMap(const BindingSet& set, Ini* settingsIni);
void WriteAllEngineButtonMaps(const BindingSet* sets, int count, Ini* settingsIni);
// All players: [ButtonMap Keyboard<n>] for players that use the keyboard and [ButtonMap
// Joystick<n>] for players with a controller (n = the player); the other sections are removed, so
// that player's keyboard / controller does nothing. Read by the enhanced ButtonMapSection_ /
// DeviceAttached (input/EngineInput.h, EngineKeyboardGroup / EnginePadGroup).
void WritePlayerButtonMaps(const BindingSet keyboard[kMaxLocalPlayers], const BindingSet gamepad[kMaxLocalPlayers],
                           const PlayerDevices devices[kMaxLocalPlayers], Ini* settingsIni);

// Face-button mapping for pads whose face buttons are labelled A / B / X / Y in other positions
// than Xbox pads (Nintendo: A east, B south, X north, Y west; GameCube: A south, B west, X east,
// Y north). Bindings are written in Xbox positions ("South" = the confirm button); ByLabel
// moves each face binding to the button that carries the same LABEL on this pad, so on a Switch
// Pro the button labelled A confirms and B goes back, and the prompts show A / B as printed.
// ByPosition keeps the physical positions (Xbox-style). Default: ByLabel for Nintendo and
// GameCube pads (Options toggle "Nintendo Button Layout"); PlayStation and Xbox-labelled pads are
// unaffected (their labels already sit in the Xbox positions or are shapes).
enum class FaceMapping { ByLabel = 0, ByPosition = 1 };
PadButton ApplyFaceMapping(PadButton xboxPosition, ControllerFamily family, FaceMapping mapping);

// Rebinding capture: the first key / button / axis past the threshold since Begin(). The cancel key (Escape) ends
// it without a binding, also while a controller is captured; so Escape itself cannot be captured (it is in the
// keyboard defaults: Reset to Defaults brings it back).
class BindingCapture
{
public:
    void Begin(DeviceKind device);
    bool Active() const { return m_active; }
    void Cancel() { m_active = false; }
    static bool IsCancelKey(const char* keyName);   // the engine's key name (input/EngineInput.h): "ESCAPE"
    // Feed input; returns true when a binding was captured (then Active() is false). The cancel key ends the
    // capture and returns false.
    bool OnKey(const char* keyName, Binding* out);
    bool OnButton(PadButton b, Binding* out);
    bool OnAxis(PadAxis a, float value, Binding* out);   // value -1..1, threshold 0.6
private:
    bool m_active = false;
    DeviceKind m_device = DeviceKind::Keyboard;
};

// After a capture ends (bound or cancelled), the menu gets no input until every key and button is up: the key that
// ended it (Escape, or a menu key just bound, e.g. RETURN) must not also act in the menu (go back a page, press the
// row again).
class CaptureRelease
{
public:
    // Once per frame, after the frame's input: whether a capture runs and whether any key / button is down.
    // Returns true while the menu's input is held back after a capture.
    bool Update(bool capturing, bool anyDown);
    bool Holding() const { return m_hold; }
private:
    bool m_was = false;
    bool m_hold = false;
};

} }
