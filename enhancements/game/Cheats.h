// Cheats (Options > Enhancements > Cheats; enhancements.ini [Cheats]; hook set 22, hooks/22-cheats.patch).
//
// Unlocks: a runtime answer, never a save change. While an unlock cheat is on, the game's "is it locked" questions
// (GameSettings_Process::GetCodeVariable, PC 0x00446240, for the profile's lock codes below) answer "open" for what
// the cheat covers and what the installed content has; the profile keeps its own values, so nothing is awarded,
// nothing is written by the cheat, and switching it off gives back exactly the save's state. The game's own unlock
// rules (State_Game::Heartbeat 0x00419A40 after a race, the definitive rules game/Unlocks.h) read the real values
// (LockTruthScope), so a race won with a cheat on still unlocks what the game would unlock.
//
// The profile's lock state (PC SetMemcardDefaults 0x00410210 locks these on a new profile; 0 open, 1 locked,
// 2 just unlocked, shown once as new):
//   0x80D circuit (cup) x difficulty   cups 3-5 (Watermelon, Classic, Rally) on every difficulty      Tracks
//   0x802 open difficulties of a cup   (derived from 0x80D)                                            Tracks
//   0x830 race level                   levels 8-15 (15 = Subterranean Speedway, PSP content)          Tracks
//   0x813 time trial level             levels 8-15                                                     Tracks
//   0x85A / 0x85C next level open      (derived; race / time trial modes)                              Tracks
//   0x82D battle arena                 none locked by the game (6 entries; arenas 3-4 are PSP menus)   Tracks
//   0x82E character (kart id)          3, 13 (Fygar), 14 (Mr. Driller), 15, 16 (Mappy)                Characters
//   0x82F 1P wheel slot locked         (derived from 0x82E; slots 16 / 17 in Definitive mode)          Characters
//   0x820 letter hunt level            levels 8-15 (PSP Challenges)                                    Everything
//   0x826 clockbuster level            levels 8-15 (PSP Challenges, needs the converted *_L2 packs)    Everything
//   0x85A / 0x85D / 0x85E next level   (derived; letter hunt / clockbuster modes)                      Everything
//   0x831 difficulty                   3 (Nightmare)                                                   Everything
//   0x838 highest difficulty           (derived from 0x831)                                            Everything
//   0x837 weapon (item)                items 7, 10, 11, 12 (given by the item boxes only when open)   Everything
//   0x835 credits                      locked                                                          Everything
// Not a lock: 0x814 (time trial "tester ghost": 1 = its target time is to beat, 2 = just beaten) is an award, and a
// new profile starts it at 0; the cheats leave it, the records, cup awards and gold counts alone.
// Mappy (16) and Mr. Driller (14) only in Definitive mode (the PC forces them locked, game/Unlocks.h); levels, letter
// hunt and clockbuster levels only when their content is installed (game/Content.h).
#pragma once

#include <cstdint>

namespace pmr { namespace enh {

class ContentSet;

namespace cheats {

struct CheatSettings
{
    bool unlockEverything = false;   // [Cheats] UnlockEverything
    bool unlockTracks = false;       // [Cheats] UnlockTracks
    bool unlockCharacters = false;   // [Cheats] UnlockCharacters

    bool Tracks() const { return unlockEverything || unlockTracks; }
    bool Characters() const { return unlockEverything || unlockCharacters; }
    bool AnyUnlock() const { return unlockEverything || unlockTracks || unlockCharacters; }
    bool Any() const { return AnyUnlock(); }
    bool operator==(const CheatSettings& o) const
    {
        return unlockEverything == o.unlockEverything && unlockTracks == o.unlockTracks &&
               unlockCharacters == o.unlockCharacters;
    }
};

// The Cheats page's "Unlock" selector (one row for the three unlock cheats): 0 Off, 1 All Tracks, 2 All Characters,
// 3 Tracks + Characters, 4 Everything.
const uint32_t kUnlockChoices = 5;
uint32_t UnlockChoice(const CheatSettings& c);
void SetUnlockChoice(CheatSettings* c, uint32_t choice);
extern const char* const kUnlockChoiceNames[kUnlockChoices];

// Which cheat opens a lock code; None = not a lock the cheats touch.
enum class LockGroup { None, Tracks, Characters, Everything };
LockGroup GroupOf(uint32_t code, uint32_t gameMode);

// The answer GetCodeVariable gives for lock code `code` (index, difficulty as the game asks) whose real answer is
// `real`. `get` reads another code's real value (0x80D for 0x802, the game mode for 0x85A). Returns `real` unless a
// cheat covers it: a locked entry (1) reads open (0), a "just unlocked" one (2) stays 2 (the game's "new" marker),
// derived answers follow the overridden entries. `definitive` = [Content] Mode.
typedef uint32_t (*RealGet)(void* ctx, uint32_t code, uint32_t index, uint32_t difficulty);
uint32_t LockValue(const CheatSettings& c, bool definitive, const ContentSet& content, uint32_t code, uint32_t index,
                   uint32_t difficulty, uint32_t real, RealGet get, void* ctx);

} } }
