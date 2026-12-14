// platform-branch (content/README.md): which of the interface's platform branches the enhanced
// build shows, element by element.
//
// The PC Intrface.xpc carries the PSP menus too. A page that branches has a page variable
// `Platform_(0-PC_1-PS2_2-GCN_3-XBOX_4-PSP)` bound to code variable 0x258 (PSP
// GameSettings_Process::GetCodeVariable; 0 on PC). Element conditions
// (InterfaceManager_Process::CheckConditions 0x00455CE0) and rule tests
// (InterfaceManager_Process::ValueCheck 0x00456230) compare it with 4 (PSP) or 0 (PC). The hooks
// (hooks/18-platform-branch.patch) let that variable read 4 only while an element of an installed
// PSP feature is evaluated (both the PSP element and its PC twin, so exactly one of them shows), and
// for the rules of the two pages whose navigation follows the PSP layout. Everything else (network
// play, PSP controller / cursor / legal art, Quit, console-only rules) keeps reading 0. The game code
// that reads 0x258 outside the interface (the Nightmare rule in State_Game::Heartbeat) is not
// touched: it keeps the PC rule.
#pragma once

#include "game/Content.h"

#include <cstddef>

namespace pmr { namespace enh { namespace platform_branch {

const unsigned kPlatformCode = 0x258;   // code variable of the page variable
const int kPlatformPc = 0;
const int kPlatformPsp = 4;

// What an element or a page's rules belong to.
enum class Branch : int
{
    Pc = 0,          // keep the PC branch
    Challenges,      // single-player menu: Challenges (Time Trial, Letter Hunt, Clockbuster) in place of Time Trial
    CupLayout,       // cup pages: four-race Classic Cup, 16-race Rally Cup (Subterranean Speedway + the PSP progression)
    Level15,         // records pages: the 16th row (Subterranean Speedway)
    BattleArenas,    // battle worlds 3 and 4
    LetterHunt,      // records menu: Letter Hunt
    Clockbuster,     // records menu: Clockbuster
    MrDriller,       // character select: kart 14
    Mappy,           // character select: kart 16
};

const char* BranchName(Branch b);

// The branch an element (by its Script_Elements name) follows; Pc for every element not listed.
Branch ElementBranch(const char* elementName);

// The branch the rules of a page follow, from the names of its elements (`name(i, user)` for
// i < count; null names are skipped).
typedef const char* (*ElementNameFn)(size_t i, const void* user);
Branch PageRuleBranch(ElementNameFn name, size_t count, const void* user);

// Whether the PSP branch of `b` is shown with this content in this mode (Original mode: never).
bool BranchActive(Branch b, const ContentSet& set, bool definitiveMode);

// The value the platform variable reads for branch `b` (`pcValue` when the PSP branch is not shown).
int PlatformValue(Branch b, int pcValue, const ContentSet& set, bool definitiveMode);

// Entries that exist in the PC data without a platform condition but need content that may be
// missing: the Clockbuster entry of the Challenges page (the *_L2 packs come from the PSP image).
// True = keep the element hidden (inactive).
bool ElementHidden(const char* elementName, const ContentSet& set, bool definitiveMode);

} } }
