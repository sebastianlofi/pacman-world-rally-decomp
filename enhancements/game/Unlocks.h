// Unlock rules evaluated against the installed content (content/README.md,
// "Unlocks and installed content").
//
// Requirement: every unlock stays achievable with whatever content is installed, and adding
// content later never takes anything away.
//
//  - Rules are STATE-BASED: each one reads only values the save profile keeps (cup awards, level
//    lock states), never "the race that just finished". So the same check, run again after the
//    player adds the PSP image, unlocks what the new content makes reachable (Subterranean
//    Speedway joins as soon as the Watermelon Cup trigger is already in the profile).
//  - Rules count only content that is installed: a level whose pack is missing is neither
//    unlocked nor required.
//  - Nothing is ever locked again: Evaluate only returns "locked -> just unlocked" changes.
//  - Cups: the game records one award per cup and difficulty (code variable 0x80F). The races a
//    cup holds come from the progression pack in use (PC mcp.xpc: Classic 3 / Rally 15; the
//    converted PSP mcp.xpp: 4 / 16), so a cup is always won over the races that exist, and an
//    award won before Subterranean Speedway was installed stays won.
//  - Save data stays the original 0x1280-byte PC profile: it already has 16 levels, 17
//    characters, 16 letter hunt and 16 clockbuster records.
//
// Rules (C = from code; addresses PC / PSP `State_Game::Heartbeat` 0x00419A40 / 0x0001737C):
//  1. Mappy (16): gold in cups 1-5 on Normal; Mr. Driller (14): on Hard. PSP 0x00018B1C-0x00018DC4 (C).
//     The PC's Prince / Pooka / Fygar rules stay in the PC code (union of both versions).
//  2. Race level 15 (SS): the PSP unlocks levels 12-15 together on the Watermelon Cup gold (PSP
//     0x00018384-0x000183F8, C); the PC unlocks 12-14 there. State-based form: level 15 opens once
//     level 12 is open (the same trigger, I) and SS is installed.
//  3. Time trial / letter hunt / clockbuster levels 8-11 open when cups 1 and 2 have a gold on any
//     difficulty (0x803 = GetCV_PMR_RACE_CIRCUIT_GOLD_WON = number of gold awards of the cup);
//     levels 12-15 when cup 3 has one. PC: time trial only, 8-11 and 12-14; PSP 0x00018450-0x00018B18
//     adds letter hunt (0x820), clockbuster (0x826) and level 15 (C).
//  4. Nightmare difficulty (0x831 index 3): always the PC rule, Rally Cup (5) gold on Hard, whatever
//     content is installed (content/README.md: adding the PSP
//     image never makes an unlock harder). The PSP rule, which also requires gold in every letter
//     hunt (0x821) and clockbuster (0x827) level (PSP 0x0001A0A8, compiled into the PC behind code
//     variable 0x258 == 4, C), is not used: the platform-branch hook must keep 0x258 at 0 for that
//     code (content/README.md).
// In [Content] Mode = Original nothing here applies (the PC code runs unchanged).
#pragma once

#include "game/Content.h"

#include <cstdint>
#include <vector>

namespace pmr { namespace enh {

namespace Unlocks {

// Lock states as the profile stores them (m_*LockedMode): 0 open, 1 locked, 2 just unlocked
// (shown once as "new", then 0).
const uint8_t kOpen = 0, kLocked = 1, kJustUnlocked = 2;
const uint8_t kGold = 3;   // award level of a gold (cups, letter hunt, clockbuster)

const int kCups = 6;          // index 1..5 used (Cherry, Grape, Watermelon, Classic, Rally)
const int kDifficulties = 4;  // 0 Easy, 1 Normal, 2 Hard, 3 Nightmare
const int kCharacters = 17;   // kart ids 1..16 (0 unused)
const int kNightmare = 3;

// The values of the PC profile the rules read, filled by the hook from GetCodeVariable.
struct Profile
{
    uint8_t cupAward[kCups][kDifficulties] = {};     // 0x80F(cup, difficulty)
    uint8_t characterLock[kCharacters] = {};         // 0x82E(kart)
    uint8_t raceLevelLock[kLevelCount] = {};         // 0x830(level)
    uint8_t timeTrialLock[kLevelCount] = {};         // 0x813(level)
    uint8_t letterHuntLock[kLevelCount] = {};        // 0x820(level)
    uint8_t clockbusterLock[kLevelCount] = {};       // 0x826(level)
    uint8_t difficultyLock[kDifficulties] = {};      // 0x831(difficulty)

    // A new PC profile as SetMemcardDefaults (PC 0x00410210) leaves it with UnlockAll = No.
    static Profile NewPc();
    // GetCV_PMR_RACE_CIRCUIT_GOLD_WON (0x803, PC 0x0040F170): gold awards of a cup over the
    // four difficulties.
    int CupGoldCount(int cup) const;
};

// One change: SetCodeVariable(codeVar, index, kJustUnlocked).
struct Action
{
    uint32_t codeVar;
    uint32_t index;
    bool operator==(const Action& o) const { return codeVar == o.codeVar && index == o.index; }
};

const uint32_t kCvCharacterLock = 0x82E;
const uint32_t kCvRaceLevelLock = 0x830;
const uint32_t kCvTimeTrialLock = 0x813;
const uint32_t kCvLetterHuntLock = 0x820;
const uint32_t kCvClockbusterLock = 0x826;
const uint32_t kCvDifficultyLock = 0x831;

// True when the Nightmare condition holds (rule 4, the PC rule; the lock state itself is not
// checked). It does not depend on the installed content.
bool NightmareConditionMet(const Profile& p);

// Every unlock the definitive rules allow now that is still locked. Empty in Original mode.
std::vector<Action> Evaluate(const Profile& p, const ContentSet& content, bool definitiveMode = true);
// Applies actions (locked -> just unlocked; anything else is left alone: never re-locks).
void Apply(Profile& p, const std::vector<Action>& actions);

} // namespace Unlocks

} }
