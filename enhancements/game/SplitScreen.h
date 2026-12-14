// Split screen: left/right split for two players (enhanced default), top/bottom selectable;
// quarters for three and four players (the free quarter of a three-player race black, as in the
// original, or a race overview).
//
// Limits of the PC engine (decomp): four input sets (player n = set
// n - 1), five views (0 full screen, 1-4 split), five camera stacks (ViewManager_Process::
// SetPlayerMode 0x0045C230, m_count < 5), GameSettings_Process_Game::m_players[8] (+0x2F74) for
// every kart, AI karts capped at 8 total with one human and 6 total with more
// (State_ProgressionManager::LoadWorldProcess 0x0041C9F0), quarter HUD offsets (0|320, 0|220).
//
// Original:
//  - State_Game::InitGame (PSP name, PC 0x00417CC0) maps human players to a layout:
//    1 -> 1, 2 -> 2, 3 -> 4, 4 -> 5.
//  - C45C380::SetLayout (0x0045C380) builds the views: 1 = view 0 full screen; 2 = views 1-2
//    stacked (scale mode 2); 3 = views 1-2 side by side (scale mode 1; never chosen in the
//    original); 4, 5 = quarters (mode 0). Unused views are disabled.
//  - Thing_PMR_Kart::GetInterfaceOffsets (0x004221A0) picks the HUD style and its offset in
//    640x480 units from the stored layout: 1 -> style 1; 2 and 3 -> style 2 with (0,0) / (0,220);
//    4 -> style 3, 5 -> style 4 with quarter offsets (0|320, 0|220).
//  - Thing_PMR_Kart::Move_Internal (0x00427AF0) creates the HUD interface for the style
//    (definition +0x68 full, +0x6C half, +0x70 quarter) and positions it with
//    InterfaceManager_Process::SetOffset (0x00453A30).
//
// Hooks (enhancements/hooks/04-split-screen.patch):
//   split-screen-layout  State_Game::InitGame: layout = SplitLayoutForPlayers(...)
//   split-screen-hud     Thing_PMR_Kart::GetInterfaceOffsets: HudForSlot(...) for layout 3
//   split-screen-views   C45C380::SetLayout re-run on window resize (enhancements/hooks/02)
//   split-screen-menus   per-player interfaces: target cell = the player's view (needs hud-draw)
#pragma once

#include "display/DisplayMath.h"
#include "display/HudLayout.h"
#include "game/Settings.h"

#include <cstdint>
#include <string>

namespace pmr { namespace enh {

// Layout numbers as the engine uses them (+0x504 of the view manager).
enum SplitLayout
{
    kLayoutSingle = 1,
    kLayoutTwoStacked = 2,      // top / bottom (original two-player)
    kLayoutTwoSideBySide = 3,   // left / right (enhanced default)
    kLayoutThree = 4,           // quarters, 3 used
    kLayoutFour = 5,
};

int OriginalLayoutForPlayers(int humans);
int SplitLayoutForPlayers(int humans, SplitOrientation twoPlayer);

struct SplitView
{
    bool enabled = false;
    int x = 0, y = 0, w = 0, h = 0;   // pixels, top-left origin
    int scaleMode = 0;                // Gfx::Display::SetViewportSize mode argument
};
const int kSplitViewCount = 5;

// Same rectangles as C45C380::SetLayout for a screen of w x h. With `overview` the three-player
// layout also enables view 4 (the free bottom-right quarter) for the race overview camera.
void ComputeSplitViews(int layout, int w, int h, SplitView out[kSplitViewCount], bool overview = false);
// True when the free quarter of a three-player race shows the overview (enhanced setting).
bool OverviewQuarter(int layout, ThreePlayerView view);
// Number of player views a layout shows (1, 2, 3 or 4; 0 for unknown layouts).
int PlayerViewsForLayout(int layout);
// The view (1-4) of a player's camera (1-based player in human order), 0 = full screen view / none.
int ViewForPlayer(int layout, int player);

// The race overview in the free quarter of a three-player race: follows the best-placed kart that
// no player is watching (an AI kart; the leader when only humans are left), and keeps its target
// for at least `holdMs` so the picture does not flicker between karts fighting for a place.
struct OverviewKart
{
    int id = 0;             // the kart's player number (GameSettings_Process_Game m_players index + 1)
    int position = 0;       // race position, 1 = leading; 0 = unknown / finished
    bool human = false;     // driven by a local player (already on screen)
};
class OverviewDirector
{
public:
    explicit OverviewDirector(uint32_t holdMs = 4000) : m_holdMs(holdMs) {}
    // Returns the kart id to follow (0 = none). `karts` are all karts in the race.
    int Update(const OverviewKart* karts, int count, uint64_t nowMs);
    int Target() const { return m_target; }
    void Reset() { m_target = 0; m_since = 0; }
private:
    uint32_t m_holdMs;
    int m_target = 0;
    uint64_t m_since = 0;
};

// HUD style and offset for a player's view slot (1-based like the engine's m_slot).
struct HudSlot
{
    int style = 1;          // 1 full (+0x68), 2 half (+0x6C), 3/4 quarter (+0x70)
    int offsetX = 0;        // 640x480 units, passed to InterfaceManager_Process::SetOffset
    int offsetY = 0;
    RectF designCell;       // the area the chosen HUD style was authored for (640x480 units)
    RectF targetCell;       // where it is shown (640x480 units) before anchoring to pixels
};
HudSlot OriginalHudForSlot(int layout, int slot);   // exact copy of the original's choice
HudSlot HudForSlot(int layout, int slot);           // enhanced: fixes layout 3

// One player's HUD in window pixels: the design cell of the chosen HUD style and the target cell
// (the player's view), ready for display/HudLayout's AnchorTransform / PlaceElement.
struct HudCellPx
{
    int style = 1;
    RectF design;       // 640x480 units, origin 0,0 (what the HUD was authored for)
    RectF target;       // pixels
};
HudCellPx HudCellForSlot(int layout, int slot, int screenW, int screenH);

// The race map image (Script_Elements type 0x25) in split screen. The original draws one map for all
// players (player 1's HUD draws it and every kart's blip) and moves it by the course's split-screen offsets
// (World data +0xA4 x, +0xA8 y; course CG: -214, -162) to its place on the whole screen: DrawStandardImage
// (0x0046EE80) and DrawMapBlip (0x004706C0) add (0, a8) in layouts 2 and 3 and (a4, a8) in 4 and 5 (`drawn`).
// `authored` is the offset the original gives the HUD style the layout uses: the half HUD (style 2) (0, a8), the
// quarter HUD (3, 4) (a4, a8). They differ only side by side (layout 3, never chosen by the original), where the
// enhanced build uses the quarter HUD: (0, a8) put the map at design x 320..576 / y 78..334 (in player 2's half,
// and anchored as player 1's part mostly below the window); with the quarter's (a4, a8) it sits across the middle
// of the window as in three / four players. False (both zero) for layout 1 and unknown layouts.
bool RaceMapOffsets(int layout, float a4, float a8, float drawn[2], float authored[2]);

// Projection for one split view under the enhanced rule (Hor+ wide, Vert+ tall).
Projection ProjectionForView(const SplitView& v, float designHalfFovX43);

// ---- local multiplayer: the menu path and the player count (four-players hooks) ----
// The PC Intrface.xpc keeps the consoles' multiplayer flow: main menu Race -> number-of-players page (1P-4P, at most
// code variable 0xD3 "number_of_controllers") -> multiplayer race page (Circuit / Quick Race / Versus / Battle). The
// main menu takes that path when its build-type variable (code variable 0x25A, PC answer 2 = Gold) is not 2 or the
// platform (0x258) is a console; the enhanced build lets the build type read 1 there while two or more players
// have a device, so with one device the PC menus stay exactly as they were.
const unsigned kBuildTypeCode = 0x25A;
const int kBuildTypeRelease = 1;
const char* const kMainMenuRaceElement = "i_1_active_RACE";
// Local players with an input device, counted from player 1 while consecutive: player 1 always (the keyboard is
// attached to every input set), player n when its keyboard is on with at least one binding or a controller is
// routed to it (`padMask` bit n - 1, PadRouting::EngineMask).
int LeadingPlayersWithDevices(const EnhancedSettings& s, unsigned padMask);
bool MultiplayerMenuOffered(int playersWithDevices);
// Where hooks::LocalPlayersWithDevices gets the routed controllers (the platform side registers
// hooks::ConnectedPadMask at start-up; none = no controllers, keyboard players only).
void SetPadMaskSource(unsigned (*source)());

// Developer view probe (PMR_ENH_VIEW_LOG): per view the ints the ViewManager_Process::Heartbeat hook hands over.
enum ViewProbeValue
{
    kViewOn,            // Gfx::GFX_Base::IsViewportEnabled
    kViewX, kViewY, kViewW, kViewH,     // GetViewportSize (pixels)
    kViewPlayer,        // the view's camera stack's player (CameraStack::GetPlayer): its player number (Player_Base +0x4C), -1 none
    kViewInputSet,      // that player's input set (Player_Base +0x5C), -1 none
    kViewThing,         // 1: the player has a kart Thing (Player_Base +0x44), its velocity follows
    kViewVelX, kViewVelY, kViewVelZ,    // the kart's velocity (Thing_Base +0xB0) * 100
    kViewAccel,         // IO::InputManager::GetButtonState(input set, game button 0 "Accelerate"), -1 none
    kViewProbeValues
};
// One log line for a frame: "views mode M cams C | v1 0,0 640x240 p P set S speed V acc A | ..." (enabled views
// only;
// speed = the kart Thing's |velocity|, "-" without a kart; acc = the input set's Accelerate state). `changesOnly`
// leaves out speed and acc, so a caller can log only when the layout or the camera owners change.
std::string FormatViewProbe(int playerMode, int cameras, const int* views, int viewCount, bool changesOnly);

} }
