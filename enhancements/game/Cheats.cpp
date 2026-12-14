#include "game/Cheats.h"

#include "game/Content.h"
#include "game/Unlocks.h"

namespace pmr { namespace enh { namespace cheats {

const char* const kUnlockChoiceNames[kUnlockChoices] = { "Off", "All Tracks", "All Characters", "Tracks + Characters",
                                                         "Everything" };

uint32_t UnlockChoice(const CheatSettings& c)
{
    if (c.unlockEverything)
        return 4;
    return (c.unlockTracks ? 1u : 0u) + (c.unlockCharacters ? 2u : 0u);
}

void SetUnlockChoice(CheatSettings* c, uint32_t choice)
{
    if (choice >= kUnlockChoices)
        choice = 0;
    c->unlockEverything = choice == 4;
    c->unlockTracks = choice == 1 || choice == 3;
    c->unlockCharacters = choice == 2 || choice == 3;
}

namespace {

// Lock codes (GameSettings_Process_Game::GetCodeVariable_Internal 0x00412A20).
const uint32_t kCircuitLock = 0x80D;        // (cup, difficulty)
const uint32_t kCircuitDifficulties = 0x802;
const uint32_t kTimeTrialLock = 0x813;
const uint32_t kLetterHuntLock = 0x820;
const uint32_t kClockbusterLock = 0x826;
const uint32_t kBattleLock = 0x82D;
const uint32_t kCharacterLock = 0x82E;
const uint32_t kWheelLocked = 0x82F;
const uint32_t kLevelLock = 0x830;
const uint32_t kDifficultyLock = 0x831;
const uint32_t kCreditsLock = 0x835;
const uint32_t kWeaponLock = 0x837;
const uint32_t kDifficultyMax = 0x838;
const uint32_t kNextLevelOpen = 0x85A;      // by game mode (GetCV_NEXT_LEVEL_UNLOCKED 0x00410590)
const uint32_t kNextTimeTrialOpen = 0x85C;
const uint32_t kNextLetterHuntOpen = 0x85D;
const uint32_t kNextClockbusterOpen = 0x85E;
const uint32_t kGameMode = 0x7E9;
const uint32_t kNextLevelNumber = 0x85B;

bool Covered(const CheatSettings& c, LockGroup g)
{
    switch (g) {
    case LockGroup::Tracks: return c.Tracks();
    case LockGroup::Characters: return c.Characters();
    case LockGroup::Everything: return c.unlockEverything;
    default: return false;
    }
}

// The installed content has this level (race and time trial: the *_L1 pack; 15 = Subterranean Speedway, a
// converted pack, used only in Definitive mode).
bool HasLevel(const ContentSet& content, bool definitive, uint32_t level)
{
    if (level >= (uint32_t)kLevelCount)
        return false;
    if ((int)level == kSubterraneanLevel)
        return definitive && content.HasRaceLevel((int)level);
    return true;
}

bool HasCharacter(const ContentSet& content, bool definitive, uint32_t kart)
{
    if (kart == 0 || kart >= (uint32_t)Unlocks::kCharacters)
        return false;
    if (kart == 14)   // Mr. Driller, Mappy: the PC forces them locked (game/Unlocks.h); Definitive mode only
        return definitive && content.Has(ContentItem::MrDriller);
    if (kart == 16)
        return definitive && content.Has(ContentItem::Mappy);
    return true;
}

// Whether lock entry (code, index) exists in this content: only those the cheat may open.
bool Exists(bool definitive, const ContentSet& content, uint32_t code, uint32_t index)
{
    switch (code) {
    case kCircuitLock:
        return index >= 1 && index <= 5;
    case kLevelLock:
    case kTimeTrialLock:
        return HasLevel(content, definitive, index);
    case kLetterHuntLock:
        return definitive && content.Has(ContentItem::LetterHunt) && index < (uint32_t)kLevelCount &&
               content.HasLetterHuntLevel((int)index);
    case kClockbusterLock:
        return definitive && index < (uint32_t)kLevelCount && content.HasClockbusterLevel((int)index);
    case kBattleLock:
        return index < 6;
    case kCharacterLock:
        return HasCharacter(content, definitive, index);
    case kDifficultyLock:
        return index < 4;
    case kWeaponLock:
        return index < 32;
    case kCreditsLock:
        return true;
    default:
        return false;
    }
}

uint32_t Opened(uint32_t real)
{
    return real == Unlocks::kLocked ? (uint32_t)Unlocks::kOpen : real;
}

uint32_t Real(RealGet get, void* ctx, uint32_t code, uint32_t index, uint32_t difficulty)
{
    return get ? get(ctx, code, index, difficulty) : 0;
}

} // namespace

LockGroup GroupOf(uint32_t code, uint32_t gameMode)
{
    switch (code) {
    case kCircuitLock:
    case kCircuitDifficulties:
    case kLevelLock:
    case kTimeTrialLock:
    case kNextTimeTrialOpen:
    case kBattleLock:
        return LockGroup::Tracks;
    case kCharacterLock:
    case kWheelLocked:
        return LockGroup::Characters;
    case kLetterHuntLock:
    case kClockbusterLock:
    case kNextLetterHuntOpen:
    case kNextClockbusterOpen:
    case kDifficultyLock:
    case kDifficultyMax:
    case kWeaponLock:
    case kCreditsLock:
        return LockGroup::Everything;
    case kNextLevelOpen:
        switch (gameMode) {
        case 0: case 4: case 11: case 5: return LockGroup::Tracks;   // race modes, time trial
        case 9: case 10: return LockGroup::Everything;               // letter hunt, clockbuster
        default: return LockGroup::None;
        }
    default:
        return LockGroup::None;
    }
}

uint32_t LockValue(const CheatSettings& c, bool definitive, const ContentSet& content, uint32_t code, uint32_t index,
                   uint32_t difficulty, uint32_t real, RealGet get, void* ctx)
{
    (void)difficulty;   // the real answer already is the one for its difficulty (0x80D)
    if (!c.AnyUnlock())
        return real;
    const uint32_t mode = code == kNextLevelOpen ? Real(get, ctx, kGameMode, 0, 0) : 0;
    const LockGroup group = GroupOf(code, mode);
    if (!Covered(c, group))
        return real;
    switch (code) {
    case kCircuitDifficulties: {   // the cup's difficulties that read open (GetCV_..._NUM_DIFFICULTIES_UNLOCKED 0x0040F130)
        if (!Exists(definitive, content, kCircuitLock, index))
            return real;
        uint32_t n = 0;
        for (uint32_t d = 0; d < 4; d++)
            n += Opened(Real(get, ctx, kCircuitLock, index, d)) != Unlocks::kLocked ? 1u : 0u;
        return n;
    }
    case kWheelLocked: {   // 1P wheel slot -> kart (GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED 0x0040E700)
        static const uint8_t kSlotKart[18] = { 0, 1, 2, 5, 8, 6, 4, 10, 12, 0, 13, 11, 15, 3, 9, 7, 14, 16 };
        if (index >= 18 || !kSlotKart[index] || !HasCharacter(content, definitive, kSlotKart[index]))
            return real;
        return 0;
    }
    case kDifficultyMax:   // GetCV_CURRENT_DIFFICULTY_MAX 0x0040E890: 3 once Nightmare is open
        return 3;
    case kNextLevelOpen:
    case kNextTimeTrialOpen:
    case kNextLetterHuntOpen:
    case kNextClockbusterOpen: {   // GetCV_NEXT_..._UNLOCKED: the next level (GetCV_NEXT_LEVEL_NUMBER 0x0040E1C0) is open
        uint32_t lockCode = code == kNextLetterHuntOpen ? kLetterHuntLock
                            : code == kNextClockbusterOpen ? kClockbusterLock
                            : code == kNextTimeTrialOpen ? kTimeTrialLock
                            : mode == 5 ? kTimeTrialLock : mode == 9 ? kLetterHuntLock : mode == 10 ? kClockbusterLock
                            : kLevelLock;
        uint32_t next = Real(get, ctx, kNextLevelNumber, 0, 0);
        if (!Exists(definitive, content, lockCode, next))
            return real;
        return Opened(Real(get, ctx, lockCode, next, 0)) == Unlocks::kOpen ? 1u : real;
    }
    default:
        if (!Exists(definitive, content, code, index))
            return real;
        return Opened(real);
    }
}

} } }
