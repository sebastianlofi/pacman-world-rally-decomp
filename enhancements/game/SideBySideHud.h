// Two players side by side (an enhanced layout; the original only splits two players top / bottom): each half shows
// the quarter HUD (the original's four-player HUD, game/SplitScreen.h HudForSlot), player 1's left-hand variant and
// player 2's right-hand variant. The rules here make player 2's half the exact mirror of player 1's and fix the parts
// of the quarter HUD that do not fit a half:
//  - Mirror: the quarter HUD's right-hand variant (its own positions, chosen by the HUD for an offset x of 320) is
//    not an exact mirror of the left-hand one: the place number sits 17 units, the fruit row 7, the pac-dot meter 35
//    further from their edge than player 1's, and the drift meter's bar stays on the inner side. MirrorShifts moves
//    each group of player 2's parts so its box is the mirror image of player 1's (design x' = 640 - x). A group is
//    the parts that touch each other and keep their left / right order in both variants (the place number and its
//    suffix, the fruit row, the lap counter's texts, a meter's bar and caps); a part whose order the right-hand
//    variant reverses is mirrored on its own (the drift icons). So text still reads the same way ("5/5 7TH").
//  - Lap times: the quarter HUD shows each lap's time in the middle of the cell (160, 75); a half's middle is
//    mid-screen. They go to the top cluster, under the fruit row near the outer edge (kLapTimeX / kLapTimeY), as the
//    1P HUD keeps its timers at the top.
//  - Parts the quarter HUD puts on its cell's edge for the whole screen (the "ACTIVATED" fruit message, design
//    x 320 / 640: the original four-player screen's middle) go to the middle of their own half.
//  - The race map: one map on the divider; player 2's (its own copy, 320 units to the right) is drawn over player
//    1's, as the original's top / bottom split draws both players' maps at one place.
#pragma once

#include "display/HudLayout.h"

#include <map>
#include <string>
#include <vector>

namespace pmr { namespace enh {

const float kSideBySideMirror = 640.0f;   // design x of player 1's part -> player 2's: 640 - x
const float kLapTimeX = 60.0f;            // lap-time texts (centred text), player 1's cell; player 2's mirrored
const float kLapTimeY = 85.0f;

// One part both players' HUDs draw: its rest place (settled at an edge, design units, player 2's with its offset).
struct MirrorPart
{
    std::string container;   // the parts of one holder (sub-interface) or of the HUD page itself
    std::string name;
    RectF p1, p2;
    bool text = false;       // unboxed text: a point
};

// Player 2's shift (design x) for each part (key container + "/" + name). Parts in no consistent pair get none.
std::map<std::string, float> MirrorShifts(const std::vector<MirrorPart>& parts);

std::string MirrorKey(const char* container, const char* name);

// A lap-time text of the quarter HUD ("firstLap_time" .. "fifthLap_time").
bool IsLapTimeText(const char* name);

} }
