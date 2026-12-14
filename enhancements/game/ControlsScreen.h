// The Controls screen: a full-screen page of our own over the menu, opened from
// Options > Enhancements > Controls in the front end and in the pause menu (options::kControlsScreen).
//
// What it shows, top to bottom (drawn by gfx/OverlayCanvas.h, scaled by the HUD size, a centred column of at most
// 620 design units on any aspect):
//   - four player tabs: each player's devices (keyboard icon, controller name and its family's confirm button) and a
//     dot: green = a device is ready (a connected controller, or the keyboard with at least one key), amber = the
//     player's own controller is unplugged (kept for when it comes back), grey = nothing;
//   - the selected player's devices: Keyboard On / Off, Controller (Any = the first free one, None, or a connected
//     controller by name; one used by another player is marked "(PLAYER n)"), and "Assign by button press";
//   - every action at once (driving, then menus; scrolled by whole rows when they do not fit), with the keyboard and
//     the controller binding side by side as key caps / button images (input/GlyphAtlas.h; text key caps without
//     the generated images); "UNBOUND" dimmed;
//   - a status line (what is being waited for, "ALSO USED BY ...", a hint) and a prompt bar whose glyphs follow the
//     device that moved the cursor last.
//
// Rules (also in the round's notes):
//   - Navigation uses fixed keys / buttons, never the bindings (a player cannot lock themselves out): arrows, Enter /
//     keypad Enter / Space confirm, Escape / Backspace back, Delete clear, R reset, Q / E (also Page Up / Down, Tab)
//     switch player; on any connected controller the D-pad or left stick, the confirm button (South, or the button
//     labelled A on a Nintendo pad), Start confirm, the back button (East) and Back / View go back, North clears, West
//     resets, LB / RB switch player.
//   - Confirm on a binding cell waits for one key (keyboard column) or one button / stick direction / trigger on ANY
//     connected controller (controller column) and REPLACES that action's bindings for that device. Escape cancels;
//     so does Start or Back on a controller while a key is awaited; while a controller button is awaited every button
//     can be bound (also Start: the Pause action needs it), and Escape or the 5 s timeout cancel. Clear unbinds the
//     cell. Duplicates are allowed: when the cell's binding is also bound to another action of the same group
//     (driving or menus) of that player and device, the status line says "ALSO USED BY <action>"; nothing is swapped.
//   - Reset (R / West) asks first; yes restores the player's keyboard AND controller bindings to their start state
//     (Settings ResetBindings: the game's defaults; players 2-4 keyboards unbound, or their own layout while their
//     keyboard is on); devices are not changed. Turning a player's keyboard on with nothing bound gives the player's
//     own layout (input/Bindings.h DefaultKeyboardBindings).
//   - Controller row: choosing a controller another player has gives it to this player; a player who had chosen it
//     explicitly goes back to Any (input/Bindings.h AssignPad), one who had it through Any takes the next free one.
//   - Assign by button press: the next key turns this player's keyboard on; the next button on a controller gives
//     this player that controller. Nothing else is switched off.
//   - Every change applies at once and is saved where the menus save it (enhancements.ini [Bindings ...] / [Player<n>],
//     Settings.ini [ButtonMap ...]); the engine's maps reload within a quarter second (hook set 14).
//   - While the screen is open the game gets no input, and after it closes none until every key and button is up.
// The model below is pure logic (tests drive it); BuildControlsScreen lays it out into an OverlayCanvas.
#pragma once

#include "game/Settings.h"
#include "gfx/OverlayCanvas.h"
#include "input/Bindings.h"
#include "input/Glyphs.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace controls {

// What the screen knows about the controllers (filled by the platform each frame from GamepadsSDL3 and PadRouting).
struct PadView
{
    bool connected = false;
    std::string name;
    ControllerInfo info;
    FaceLabel faceLabels[4] = {};
};
struct DeviceView
{
    PadView pads[kMaxLocalPlayers];                  // controller slots 0..3
    int routed[kMaxLocalPlayers] = { -1, -1, -1, -1 };   // player -> slot this frame (PadRouting), -1 = none
    FaceMapping faceMapping = FaceMapping::ByLabel;
    int PlayerOfSlot(int slot) const;                // 1-based, 0 = nobody
};

enum class Nav { Up, Down, Left, Right, Confirm, Back, Clear, Reset, PrevPlayer, NextPlayer };
// The screen's fixed keys (the engine's key names, input/EngineInput.h DikName) and buttons (Xbox positions; the
// platform undoes the face mapping first, so the button labelled A on any pad is South).
bool NavFromKey(const char* dikName, Nav* out);
bool NavFromPadButton(PadButton xboxPosition, Nav* out);

// Rows, top to bottom: the tabs, the three device rows, one row per action.
const int kRowTabs = 0, kRowKeyboard = 1, kRowController = 2, kRowDetect = 3, kRowFirstAction = 4;
const int kRowCount = kRowFirstAction + kActionCount;
// The table's items: a "DRIVING" header, the driving actions (Accelerate .. Pause), a "MENUS" header, the menu actions.
const int kFirstMenuAction = (int)Action::InterfaceUp;
const int kTableItems = kActionCount + 2;
int TableItemOfAction(int action);   // the item index of an action
int ActionOfTableItem(int item);     // -1 for a header

enum class Column { Keyboard = 0, Controller = 1 };
enum class Listen { None, Binding, Device };
const uint32_t kListenTimeoutMs = 5000;

const char* ActionLabel(Action a);   // our display names: "ACCELERATE", "STEER LEFT", "MENU ACCEPT", ...

// One entry of the Controller row: kPadAuto, kPadNone or a slot 1..4.
struct ControllerChoice
{
    int pad = kPadAuto;
    std::string label;   // "ANY CONTROLLER (XBOX 360 CONTROLLER)", "NONE", "XBOX 360 CONTROLLER (PLAYER 2)"
};
std::vector<ControllerChoice> ControllerChoices(int player, const EnhancedSettings& s, const DeviceView& dv);   // player 0-based

struct Changes
{
    bool bindings = false;
    bool devices = false;
};

class ControlsScreen
{
public:
    void Open(uint64_t nowMs);
    void Close();   // also what Back does on the screen
    bool IsOpen() const { return m_open; }
    // The game's input: none while open, and after closing until every key and button is up.
    bool BlocksInput() const { return m_open || m_hold; }
    void ReleaseInput(bool anyKeyOrButtonDown)
    {
        if (!m_open && !anyKeyOrButtonDown)
            m_hold = false;
    }

    // Once per frame: the listening timeout.
    void Update(uint64_t nowMs);
    void OnNav(Nav n, uint64_t nowMs, EnhancedSettings* s, const DeviceView& dv);
    // While listening (Listening() != None): a key pressed (the engine's key name), a controller button newly pressed
    // (`slot` 0-based, the button in Xbox positions), a stick / trigger crossing the threshold. True = taken (a
    // navigation key or button is then not also a Nav).
    bool OnKey(const char* dikName, uint64_t nowMs, EnhancedSettings* s);
    bool OnPadButton(int slot, PadButton xboxPosition, uint64_t nowMs, EnhancedSettings* s);
    bool OnPadAxis(int slot, PadAxis axis, float value, uint64_t nowMs, EnhancedSettings* s);
    Changes TakeChanges();

    // The device that moved the cursor last (prompt glyphs): -1 keyboard, else a controller slot.
    void NoteSource(int slot) { m_source = slot; }
    int Source() const { return m_source; }

    int Player() const { return m_player; }   // 0-based
    void SetPlayer(int p);
    int Row() const { return m_row; }
    Column Col() const { return m_col; }
    Listen Listening() const { return m_listen; }
    bool ConfirmingReset() const { return m_confirmReset; }
    // Remaining listening time, 1 -> 0.
    float ListenLeft(uint64_t nowMs) const;
    // Scrolling: the layout says how many table items fit (SetCapacity); FirstItem() is the first one shown.
    void SetCapacity(int items);
    int Capacity() const { return m_capacity; }
    int FirstItem() const { return m_first; }
    // "ALSO USED BY THROW WEAPON" for the selected binding cell; empty when it shares nothing (or is not a binding row).
    std::string DuplicateNote(const EnhancedSettings& s) const;
    // The last thing that happened, for the developer log ("bound ACCELERATE keyboard T", "cancelled", ...).
    const std::string& LastEvent() const { return m_event; }

private:
    void StartListen(Listen kind, uint64_t nowMs);
    void StopListen(const char* why);
    void Move(int delta);
    void EnsureVisible();
    void Bind(EnhancedSettings* s, const Binding& b);
    BindingSet& Set(EnhancedSettings* s) const;

    bool m_open = false, m_hold = false;
    int m_player = 0;
    int m_row = kRowFirstAction;
    Column m_col = Column::Keyboard;
    Listen m_listen = Listen::None;
    uint64_t m_listenStart = 0;
    bool m_confirmReset = false;
    int m_capacity = kTableItems;
    int m_first = 0;
    int m_source = -1;
    Changes m_changes;
    std::string m_event;
};

ControlsScreen& Screen();   // the one the runtime uses

// A held direction (D-pad, stick) moves once, then again after 400 ms and every 110 ms while held.
class HoldRepeat
{
public:
    static const uint32_t kFirstMs = 400, kNextMs = 110;
    // True when the direction should move now.
    bool Fire(bool down, uint64_t nowMs)
    {
        if (!down) {
            m_held = false;
            return false;
        }
        if (!m_held) {
            m_held = true;
            m_next = nowMs + kFirstMs;
            return true;
        }
        if (nowMs < m_next)
            return false;
        m_next = nowMs + kNextMs;
        return true;
    }
private:
    bool m_held = false;
    uint64_t m_next = 0;
};

// ---- layout ------------------------------------------------------------------------------------------------------
// Plain text with a capital height below this many design units is drawn in the light face (gfx/LightFont.h): the
// table, the device card, the status line, the prompt bar, the hints, the tabs' device lines, the reset text and the
// controller cards. Titles (18 / 14 units, outlined) and the player names on the tabs (10 units) stay heavy.
const float kLightBelow = 10.0f;
struct ControlsLayout
{
    float unit = 1;                     // pixels per design unit (window height / 480 x HUD size)
    OverlayRect window, panel, title, tabs[kMaxLocalPlayers], deviceCard, deviceRows[3], header, table, status, footer, modal;
    int capacity = 0;                   // table items that fit
    int firstItem = 0, shownItems = 0;
    std::vector<OverlayRect> itemRects; // the shown items, top to bottom
    bool moreAbove = false, moreBelow = false;
    // Every command of the screen lies inside the window and every command but the dimming inside the panel.
    bool insideWindow = true, insidePanel = true;
};
// The binding a cell shows as an image (generated glyph name, "" = none in the atlas) and its text fallback.
struct BindingGlyph
{
    std::string image;    // atlas name without "glyphs/": "kb_W", "xbox_A", "pad_LStick_Left"
    std::string label;    // "W", "ENTER", "A", "LS LEFT"
    float aspect = 1;     // width / height of the image
};
BindingGlyph KeyBindingGlyph(const Binding& b, const GlyphAtlas* atlas);
BindingGlyph PadBindingGlyph(const Binding& b, const PadView& pad, FaceMapping mapping, const GlyphAtlas* atlas);

// Lays the screen out for a window of width x height pixels and the HUD size factor `hud` (HudScaleFactor) into
// `canvas` (cleared first). `atlas` may be null (text key caps only).
ControlsLayout BuildControlsScreen(const ControlsScreen& m, const EnhancedSettings& s, const DeviceView& dv,
                                   const GlyphAtlas* atlas, int width, int height, float hud, uint64_t nowMs,
                                   OverlayCanvas* canvas);

} } }
