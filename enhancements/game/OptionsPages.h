// The enhancement pages of the in-game Options menu, built from the game's own Options page.
//
// When InterfaceManager_Process::CreateInterface (PSP name, PC 0x004577E0) is asked for the Options page, the
// interface-overlay hook (hooks/10-options-overlay.patch, game/OptionsOverlay.h) calls OnCreateInterface first.
// The first time a page is seen that is an Options page (it queries code variable 0x847, has the element manager
// `elementManager_options`, a `..._Controller` row and at least three value selectors: the front-end Options and
// the pause menu's Options in a race), five copies of it are built in memory and the first is registered with
// RegisterInterfaceOverlay in place of the original:
//
//   Options (copy)   the original page; its hidden controller row (a console page the PC never shows) is shown as
//                    "Enhancements" and opens the hub
//   Enhancements     five rows of the original (front end: Save / Load / Sound / Pac-Mobile Camera / Tips; pause menu:
//                    Sound Mode / Music / SFX / Pac-Mobile Camera / Autosave) as "Display", "Frame Rate", "HUD Size",
//                    "Language", "Controls"; each opens its page (Controls: the Controls screen). Front end only: the
//                    hidden controller row is "Game Files" (sets options::kManageContent: the frame loop opens the
//                    game-files screen, where a PSP copy can be added later; setup/FirstLaunch.h ManageGameContent)
//   Display          Window Mode, Resolution (left / right choose a size, Confirm applies it and "Keep these settings?"
//                    follows; windowed the row shows the window's size, dimmed and not selectable: the window size is
//                    the resolution). The aspect always follows the size.
//   Frame Rate       Frame Rate Limit (60 default; Off / 30 / 60 / 120 / 144 / 240), V-Sync
//   HUD Size         HUD Size (Auto / 50 %-150 %)
//   Language         Language (English first, then the installed PSP languages)
//   Controls         not a page: the hub's Controls row sets options::kControlsScreen and the frame loop opens our own
//                    full-screen Controls screen over the menu (game/ControlsScreen.h)
//
// A selector page keeps the original's first selector rows (label, value text chosen by a page variable) and gives
// each our label, a value list of our own text, a left / right variable operation (the front end's own; the pause
// menu steps its rows with scripts, so the front end's "subtract / add 1" is used) and a page variable re-targeted
// to an enhancement code variable (0xE000-0xE0FF, game/OptionsMenu.h: PageClone::Retarget). Reading and writing go
// through the existing code-variables hook, so a change applies at once (display changes ask "Keep these
// settings?", game/DisplayConfirm.h) and is saved to enhancements.ini in the per-app folder. Rows a page does not
// use, their values and slider bars are hidden (always-false condition, not selectable); the visible rows are linked
// up / down in screen order; a plain title text (pause menu "OPTIONS") shows the page name. Back: the front end goes
// to a page (our pages to the hub, the hub to Options), the pause menu pops (go-to pushes there), so our pages copy
// its pop rule. Fonts, sounds, textures, child pages (hint bar) and animation tracks stay shared with the original
// page; element, text, button, rule and grid records that change are copies. Nothing is written to the pack.
// The records are read and written through game/InterfaceRecords.h's views: the PC file's layout in the 32-bit build,
// the 64-bit pack loader's natively.
//
// Developer builds: PMR_ENH_MENU_LOG=<file> logs the pages built, every enhancement setting change and its effect
// (game/OptionsPages.cpp MenuLog), and dumps every page CreateInterface is asked for when PMR_ENH_MENU_DUMP=1.
#pragma once

#include <cstdint>
#include <vector>

namespace pmr { namespace enh { namespace options_pages {

// The interface-overlay hook: every page CreateInterface is asked for, before the overlay lookup.
void OnCreateInterface(const void* script);

// True for a write of the value a page's selector already has: the menu writes its variable again on every up /
// down move (InterfaceManager_Process applies the row's per-key variable operations, 0 for up / down), which would
// re-apply the window each time. The hook skips those writes (only the settings of these pages; triggers such as
// the rebinding codes always go through).
bool Unchanged(uint32_t code, uint32_t index, uint32_t value);

// The row elements a page built from an Options page hides: the rows not in `keep` and the controller row unless it
// is kept (the front end's hub uses it as "Game Files"; hiding it also clears its selectable flag, so the menu could
// not move onto it).
std::vector<int> RowsToHide(const std::vector<int>& rows, int controller, const std::vector<int>& keep);

// The Resolution rows: selectable unless windowed (called whenever the row's variable is read), and whether
// an interface element record is one of them while windowed (drawn dimmed: hud-draw hook, hooks::MenuElementDimmed).
void SyncResolutionRows();
bool MenuElementDimmed(const void* element);

// Developer log line (PMR_ENH_MENU_LOG; nothing in release builds or without the variable).
bool MenuLogEnabled();
void MenuLog(const char* fmt, ...);

// Developer log of what a setting change did (called by the hook API; nothing without PMR_ENH_MENU_LOG):
// a code variable written through the code-variables hook, the screen size handed to the game
// (TakeDisplayResize), the HUD scale factor the anchoring uses (HudPlace).
void NoteSetCodeVariable(uint32_t code, uint32_t index, uint32_t value, bool handled);
void NoteDisplayResize(int width, int height);
void NoteHudScale(float factor, int screenHeight);

} } }
