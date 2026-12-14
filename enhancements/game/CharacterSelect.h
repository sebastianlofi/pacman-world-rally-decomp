// The single-player character select in Definitive mode (content/README.md).
//
// How the PC picks the character select (Intrface.xpc, read at run time): the players page (the one with the
// number_of_human_players variable, code 0xDA) has one rule per player count whose action opens a container page:
//  - 1 player: a container with `player_1` (the 3D character wheel, 15 slots: wheel letters A..O = karts 1-13, 15
//    and "random"; GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED 0x0040E700 has no slot
//    for karts 14 and 16), `h_var`, `in_buttons`;
//  - 2-4 players: a container with `int_background` (the face grid: `unselectedFace_1..16`), `player_1..N` (each a
//    cursor page with `link_1..16`, the details window and the player's cursor), `h_var`, `in_buttons`.
// Mr. Driller (14) and Mappy (16) exist only in the face grid, behind its PSP branch (game/PlatformBranch.h). The PSP's
// interface pack has no wheel at all: its single-player select is the face grid with one cursor page (container
// variables `once`, `bBackupInProgress`, `p1_ready` = player_1's `ready`).
//
// So in Definitive mode (both characters come with the PC data, content items Mappy / MrDriller):
//  - the 1P select stays the PC's 3D wheel, with 17 slots: the wheel page is replaced (hook interface-overlay,
//    game/OptionsOverlay.h) by game/CharacterWheel.h's copy with Mr. Driller (slot 16) and Mappy (slot 17);
//  - the 2-4 player face grid and its cursor pages are shown in the PSP grid layout (PspGridLayout below).
// Original mode, or the characters not installed: the PC wheel and the PC grid, unchanged.
#pragma once

#include "game/CharacterWheel.h"
#include "game/Content.h"
#include "game/InterfaceRecords.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace pmr { namespace enh { namespace character_select {

// The PC 1P container (player_1 shows the character wheel).
bool IsWheelContainer(const iface::ScriptInterface* page);
// The PC 2-player container (int_background = the face grid with Mappy / Mr. Driller, player_1, player_2).
bool IsGridContainer2P(const iface::ScriptInterface* page);
// True when the 2-4 player face grid is shown in the PSP layout: Definitive mode and Mappy or Mr. Driller installed.
bool UseGrid(const ContentSet& content, bool definitiveMode);
// True when the 1P wheel has 17 slots: Definitive mode with both Mr. Driller and Mappy installed.
bool UseWheel17(const ContentSet& content, bool definitiveMode);

// A copy of a character-grid page (the faces page, the cursor page) in the PSP layout the PC data carries. The PC grid
// shows seven characters per row (x 77..563, 81 apart), Mr. Driller (14) on Fygar's (13) place and Mappy (16) on
// Erwin's (12). Each grid element also has an event 4 (the platform number of the PSP) whose position is its place in
// the PSP grid: eight per row, x 77..560, 69 apart. The copy moves every element with such an event there (its
// position keys by the same offset; children such as the cursor highlight `i_N` follow their parent), and gives the
// PC player tags (`<n>P_Cursor_nonPSP`, the "1P".."4P" over the highlighted face; one event per kart) the events of
// their PSP twins (`<n>P_Cursor_PSP`, the same tag placed for the PSP grid). Everything else is shared.
class PspGridLayout
{
public:
    explicit PspGridLayout(const iface::ScriptInterface* page);
    PspGridLayout(const PspGridLayout&) = delete;
    PspGridLayout& operator=(const PspGridLayout&) = delete;
    bool Ok() const { return m_moved > 0; }
    int Moved() const { return m_moved; }   // grid elements moved
    int Tags() const { return m_tags; }     // player tags given the PSP placement
    const iface::ScriptInterface* Script() const { return &m_script; }
    const iface::ScriptInterface* Original() const { return m_original; }
    const void* OriginalElements() const { return m_originalElements; }

private:
    const iface::ScriptInterface* m_original;
    const void* m_originalElements;
    iface::ScriptInterface m_script;
    std::vector<unsigned char> m_elements;
    std::vector<iface::TracksRec> m_tracks;
    std::vector<std::vector<iface::VectorKeyRec>> m_keys;
    int m_moved = 0;
    int m_tags = 0;
};

// Called for every page CreateInterface is asked for (before the overlay lookup): on the players page, registers
// (or drops) the overlays wheel page -> Wheel17 (1 player) and face grid / cursor page -> PspGridLayout (2-4 players);
// on the wheel page shown as the copy, loads Mr. Driller's and Mappy's Kart pack entries for its models.
void OnCreateInterface(const void* script);
// Called when an interface slot is released (hook wheel-models): the last open wheel copy releases those entries.
void OnReleaseInterface(const void* script);
// The file streaming's kart pack access (hooks::SetKartPacks).
typedef int (*KartPackLoad)(unsigned kart);
typedef void* (*KartPackScript)(int record, unsigned kart);
typedef void (*KartPackRelease)(int record);
void SetKartPacks(KartPackLoad load, KartPackScript script, KartPackRelease release);

} } }
