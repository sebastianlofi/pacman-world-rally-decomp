// Enhancement settings inside the game's own Options menu.
//
// The original Options screens are interface DATA (Intrface.xpc), run by
// InterfaceManager_Process (PSP name); their values are numbered code variables read and
// written through GameSettings_Process::GetCodeVariable / SetCodeVariable (PSP names, PC
// 0x00446240 / 0x00445AC0; e.g. 0xCF / 0xD0 volumes, 0xD1 force feedback, 0x6E detail, 0x6F
// widescreen).
//
// This file defines
//  - the new code variables (reserved range 0xE000-0xE0FF) and their value lists;
//  - our own menu text for the new entries (written for this project in the style of the
//    original menus; no text from the game);
//  - the code-variable handlers the hook calls first in Set/GetCodeVariable.
//
// Hooks:
//   code-variables (enhancements/hooks/07-options-code-variables.patch): at the top of
//     GameSettings_Process::SetCodeVariable / GetCodeVariable, codes in 0xE000-0xE0FF go to
//     HandleSet / HandleGet and the original switch is skipped.
//   interface-overlay (not patchable yet): after PreprocessInterface of the Options interface,
//     clone an existing option page's records for each OptionPage below, retarget the elements to
//     these variables and string ids, and add an "Enhancements" entry to the Options page. Needs
//     the Script_Interface / Script_Elements / Script_Local_String record format (open). Until
//     then every value is set through enhancements.ini, and ValueCount / ValueText already give
//     the selector everything it needs to show.
// Changes that cannot apply inside the code-variable call (window mode, resolution, v-sync,
// bindings) are queued and picked up by the frame loop through TakePending().
#pragma once

#include "display/Resolution.h"
#include "input/Bindings.h"

#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace options {

const uint32_t kFirstCode = 0xE000;
const uint32_t kLastCode = 0xE0FF;

enum Code : uint32_t
{
    kWindowMode = 0xE000,     // 0 window, 1 fullscreen, 2 borderless window
    kResolution = 0xE001,     // index into the resolution list: the candidate left / right steps to (shown, not
                              // applied); index = list size: the window's own size (windowed: the row reads it and
                              // ignores writes, the window size is the resolution)
    kVSync = 0xE002,          // 0 off, 1 on, 2 adaptive
    kFrameCap = 0xE003,       // index into kFrameCapValues
                              // 0xE004 is unused (the aspect follows the window)
    kHudSafeArea = 0xE005,    // 0..10 percent
    kHudWidth = 0xE006,       // 0 full width, 1 21:9 region (kHudMaxAspectDefault)
    kHudLayout = 0xE007,      // 0 anchored, 1 stretched (original)
    kHudScale = 0xE008,       // GUI / HUD scale: 0 auto, 1..11 = 50 %..150 % in steps of 10
    kResolutionApply = 0xE009,// set (any value): apply the kResolution candidate (Confirm on the Resolution row; the
                              // "Keep these settings?" prompt follows); reads 0
    kTwoPlayerSplit = 0xE010, // 0 side by side, 1 top and bottom
    kThreePlayerView = 0xE011,// 0 black, 1 race overview (the free quarter of a 3-player split)
    kSplitScreenContent = 0xE012,// 0 full (2-4 players keep the 1-player world), 1 reduced (original); [Content] Mode =
                              // Original: one value, reduced (game/SplitScreenContent.h)
    kNintendoLayout = 0xE020, // 0 by label (A confirms), 1 by position
    kRumble = 0xE021,         // 0..10
    // Per-player controls (index = engine binding group 0-7 for bindings, player 1-4 for devices):
    kResetBindings = 0xE022,  // set (any value): that group's start state (input/Bindings.h InitialBindings: the game's
                              // original map, except the keyboards of players 2-4, which start unbound)
    kPlayerDevices = 0xE023,  // index player: 0 none, 1 keyboard, 2 controller, 3 keyboard + controller
    kPlayerController = 0xE024,// index player: 0 auto, 1 none, 2..5 controller 1..4
    kAssignDevice = 0xE025,   // index player: set starts a press-a-key capture (Bindings.h DeviceCapture);
                              // reads 1 while it waits
    // 0xE026-0xE02B are unused.
    kControlsScreen = 0xE02C, // set (any value): open the Controls screen (game/ControlsScreen.h; Options > Enhancements >
                              // Controls in the front end and the pause menu); reads 1 while it is open
    kLanguage = 0xE030,       // index into the selectable languages (English first, then the installed
                              // PSP languages; English only in Original mode): game/Language.h
    kManageContent = 0xE031,  // set (any value): open the game-files screen (setup/FirstLaunch.h ManageGameContent: add a
                              // PSP copy later, see what is installed); the front end's Enhancements page, "Game Files"
    kCheatUnlock = 0xE032,    // the Cheats page's Unlock: 0 off, 1 all tracks, 2 all characters, 3 tracks + characters,
                              // 4 everything (game/Cheats.h UnlockChoice; enhancements.ini [Cheats])
    kRebindFirst = 0xE040,    // 0xE040 + action: starts a capture for that action (see input/Bindings.h)
};

enum class OptionPage { Display, Controls, Gameplay, Cheats };

struct OptionDef
{
    uint32_t code;
    OptionPage page;
    const char* label;            // our own text
    const char* const* values;    // value names shown by the selector; null = numeric range
    int valueCount;               // or max value for numeric ranges
};

const OptionDef* Definitions(int* count);
const char* PageTitle(OptionPage p);
extern const int kFrameCapValues[];
extern const int kFrameCapCount;

bool IsEnhancedCode(uint32_t code);
// Returns true if the code was ours (the original switch is skipped).
// For kRebindFirst + action and kResetBindings: `index` is the enhanced engine binding group
// (input/EngineInput.h): 0-3 = the keyboard of player 1-4, 4-7 = the controller of player 1-4;
// `value` 0 replaces the action's bindings with the captured one, 1 adds it.
bool HandleSet(uint32_t code, uint32_t index, uint32_t value);
bool HandleGet(uint32_t code, uint32_t index, uint32_t* out);

// Number of values of a selector and the text for one (our own text, numbers, or a resolution
// with its aspect: "2560 x 1080 (21:9)"). Count 0 = unknown code.
int ValueCount(uint32_t code);
bool ValueText(uint32_t code, uint32_t value, char* buf, int size);

// The resolution list the kResolution selector walks (display modes merged with common sizes,
// display/Resolution.h BuildResolutionList); set by the platform side at start-up.
void SetResolutionList(const std::vector<Resolution>& list);
const std::vector<Resolution>& ResolutionList();
// Resolution row: left / right step a candidate without applying it, Confirm applies it (kResolutionApply).
// The candidate starts at the current resolution whenever a page with the row opens and after a change.
void ResetResolutionCandidate();
int ResolutionCandidate();     // index into ResolutionList(); the list size = the extra entry; -1 = not chosen yet
// The extra entry after the list (index = list size): windowed, the window's drawable size ("3440 x 1387 (Window)");
// fullscreen / borderless, the size in use ("3440 x 1440 (21:9)"), shown when that size is not in the list and
// otherwise stepped over. The text lives as long as the program (the page's value list points to it).
void NoteWindowSize(int width, int height);
const char* WindowSizeText();
// True while windowed: the window size is the resolution (the row is not selectable and shown dimmed).
bool ResolutionFollowsWindow();

// Work queued by HandleSet for the frame loop.
struct Pending
{
    bool display = false;      // window mode or resolution changed: DisplayHooks::ApplyWindowMode
    bool vsync = false;        // IPlatform::SetSwapInterval
    bool frameCap = false;     // FrameLimiter::SetCap
    bool bindings = false;     // rewrite the engine button maps (Settings.ini) and reload them
    bool devices = false;      // a player's devices changed: re-route the pads, prompts and maps
    bool dirty = false;        // something changed: save enhancements.ini (debounced)
    bool manageContent = false;// kManageContent: the frame loop opens the game-files screen
    bool controlsScreen = false;// kControlsScreen: the frame loop opens the Controls screen
};
Pending TakePending();
// Something outside the code-variable range changed a setting (the music / SFX volume, game/AudioVolume.h): save
// enhancements.ini (debounced) like a menu change.
void MarkSettingsDirty();

// Rebinding capture started by kRebindFirst + action.
struct CaptureTarget
{
    bool active = false;
    Action action = Action::Accelerate;
    DeviceKind device = DeviceKind::Keyboard;
    int set = 0;               // the player - 1: index into Settings().keyboard / gamepad
    bool add = false;
};
// The binding group of kRebindFirst / kResetBindings -> player (1-based) and device; false if out of range.
bool GroupToPlayer(uint32_t group, int* player, DeviceKind* device);
const CaptureTarget& CurrentCapture();
BindingCapture& Capture();
// Called by the input side when Capture() produced a binding: stores it in the settings.
void FinishCapture(const Binding& b);
void CancelCapture();

// Device reassignment started by kAssignDevice: the input side reports the next key or controller
// button (`slot` 1-based) while it runs.
const DeviceCapture& CurrentDeviceCapture();
void DeviceCaptureKey();
void DeviceCapturePad(int slot);
void CancelDeviceCapture();

// A key pressed while a capture runs (rebinding or device assignment; `dikName` = the engine's key name). Escape
// (BindingCapture::IsCancelKey) cancels the capture and changes nothing; any other key goes to it: a keyboard
// rebinding binds it, a device assignment gives the player the keyboard, a controller rebinding waits on. Returns
// true if a capture was running (the key is then not also a menu key).
bool CaptureKeyDown(const char* dikName);
bool AnyCaptureActive();
} } }
