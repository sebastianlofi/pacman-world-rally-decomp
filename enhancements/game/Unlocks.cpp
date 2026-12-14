#include "game/Unlocks.h"
#include "game/DevLog.h"

#include <cstdio>
#include <string>

namespace pmr { namespace enh { namespace Unlocks {

Profile Profile::NewPc()
{
    // PC SetMemcardDefaults (0x00410210, src/PMR/range1/unit_00410000.cpp), locked = 1:
    // characters 3, 13, 14, 15, 16; levels 8-15 in race, time trial, letter hunt and clockbuster;
    // difficulty 3 (Nightmare).
    Profile p;
    const int chars[] = { 3, 13, 14, 15, 16 };
    for (int c : chars)
        p.characterLock[c] = kLocked;
    for (int l = 8; l < kLevelCount; l++) {
        p.raceLevelLock[l] = kLocked;
        p.timeTrialLock[l] = kLocked;
        p.letterHuntLock[l] = kLocked;
        p.clockbusterLock[l] = kLocked;
    }
    p.difficultyLock[kNightmare] = kLocked;
    return p;
}

int Profile::CupGoldCount(int cup) const
{
    if (cup < 0 || cup >= kCups)
        return 0;
    int n = 0;
    for (int d = 0; d < kDifficulties; d++)
        n += cupAward[cup][d] == kGold ? 1 : 0;
    return n;
}

namespace {

bool AllCupsGold(const Profile& p, int difficulty)
{
    for (int cup = 1; cup <= 5; cup++)
        if (p.cupAward[cup][difficulty] != kGold)
            return false;
    return true;
}

void Unlock(std::vector<Action>& out, uint8_t state, uint32_t cv, int index)
{
    if (state == kLocked)
        out.push_back(Action{ cv, (uint32_t)index });
}

// Rule 3 for one level: time trial and letter hunt need the race level, clockbuster its L2 course.
void UnlockModeLevel(std::vector<Action>& out, const Profile& p, const ContentSet& c, int level)
{
    if (c.HasRaceLevel(level)) {
        Unlock(out, p.timeTrialLock[level], kCvTimeTrialLock, level);
        if (c.HasLetterHuntLevel(level))
            Unlock(out, p.letterHuntLock[level], kCvLetterHuntLock, level);
    }
    if (c.HasClockbusterLevel(level))
        Unlock(out, p.clockbusterLock[level], kCvClockbusterLock, level);
}

}

bool NightmareConditionMet(const Profile& p)
{
    // PC State_Game::Heartbeat (0x00419A40): Rally Cup gold on Hard.
    return p.cupAward[5][2] == kGold;
}

namespace {

std::vector<Action> EvaluateImpl(const Profile& p, const ContentSet& c, bool definitiveMode);

// Developer log (game/DevLog.h): the profile values the rules read and the actions, one line per distinct state:
// "unlocks awards c1 EENH .. locks char <k=v ..> race <16> tt <16> lh <16> cb <16> diff <4> -> 0x82E[16] ..."
// (awards per difficulty Easy / Normal / Hard / Nightmare: digit = award level, 3 = gold; lock 0 open, 1 locked,
// 2 just unlocked).
void LogEvaluate(const Profile& p, bool definitiveMode, const std::vector<Action>& out)
{
    if (!devlog::Enabled())
        return;
    std::string s = definitiveMode ? "definitive awards" : "original awards";
    char b[48];
    for (int cup = 1; cup < kCups; cup++) {
        std::snprintf(b, sizeof b, " c%d %u%u%u%u", cup, p.cupAward[cup][0], p.cupAward[cup][1], p.cupAward[cup][2],
                      p.cupAward[cup][3]);
        s += b;
    }
    auto row = [&](const char* name, const uint8_t* v, int n) {
        s += ' ';
        s += name;
        s += ' ';
        for (int i = 0; i < n; i++)
            s += (char)('0' + (v[i] < 10 ? v[i] : 9));
    };
    row("char", p.characterLock + 1, kCharacters - 1);
    row("race", p.raceLevelLock, kLevelCount);
    row("tt", p.timeTrialLock, kLevelCount);
    row("lh", p.letterHuntLock, kLevelCount);
    row("cb", p.clockbusterLock, kLevelCount);
    row("diff", p.difficultyLock, kDifficulties);
    s += " ->";
    for (const Action& a : out) {
        std::snprintf(b, sizeof b, " 0x%X[%u]", a.codeVar, a.index);
        s += b;
    }
    if (out.empty())
        s += " none";
    static std::string s_last;
    if (s == s_last)
        return;
    s_last = s;
    devlog::Printf("unlocks %s", s.c_str());
}

}

std::vector<Action> Evaluate(const Profile& p, const ContentSet& c, bool definitiveMode)
{
    std::vector<Action> out = EvaluateImpl(p, c, definitiveMode);
    LogEvaluate(p, definitiveMode, out);
    return out;
}

namespace {

std::vector<Action> EvaluateImpl(const Profile& p, const ContentSet& c, bool definitiveMode)
{
    std::vector<Action> out;
    if (!definitiveMode || !c.Has(ContentItem::PcBase))
        return out;

    // 1. Mappy / Mr. Driller.
    if (c.Has(ContentItem::Mappy) && AllCupsGold(p, 1))
        Unlock(out, p.characterLock[16], kCvCharacterLock, 16);
    if (c.Has(ContentItem::MrDriller) && AllCupsGold(p, 2))
        Unlock(out, p.characterLock[14], kCvCharacterLock, 14);

    // 2. Race level 15 with 12 (the Watermelon Cup trigger).
    if (c.HasRaceLevel(kSubterraneanLevel) && p.raceLevelLock[12] != kLocked)
        Unlock(out, p.raceLevelLock[kSubterraneanLevel], kCvRaceLevelLock, kSubterraneanLevel);

    // 3. Mode level chains.
    if (p.CupGoldCount(1) && p.CupGoldCount(2))
        for (int l = 8; l <= 11; l++)
            UnlockModeLevel(out, p, c, l);
    if (p.CupGoldCount(3))
        for (int l = 12; l <= 15; l++)
            UnlockModeLevel(out, p, c, l);

    // 4. Nightmare: the PC rule with any content.
    if (NightmareConditionMet(p))
        Unlock(out, p.difficultyLock[kNightmare], kCvDifficultyLock, kNightmare);
    return out;
}

}

void Apply(Profile& p, const std::vector<Action>& actions)
{
    for (const Action& a : actions) {
        uint8_t* slot = nullptr;
        switch (a.codeVar) {
        case kCvCharacterLock: slot = a.index < (uint32_t)kCharacters ? &p.characterLock[a.index] : nullptr; break;
        case kCvRaceLevelLock: slot = a.index < (uint32_t)kLevelCount ? &p.raceLevelLock[a.index] : nullptr; break;
        case kCvTimeTrialLock: slot = a.index < (uint32_t)kLevelCount ? &p.timeTrialLock[a.index] : nullptr; break;
        case kCvLetterHuntLock: slot = a.index < (uint32_t)kLevelCount ? &p.letterHuntLock[a.index] : nullptr; break;
        case kCvClockbusterLock: slot = a.index < (uint32_t)kLevelCount ? &p.clockbusterLock[a.index] : nullptr; break;
        case kCvDifficultyLock: slot = a.index < (uint32_t)kDifficulties ? &p.difficultyLock[a.index] : nullptr; break;
        default: break;
        }
        if (slot && *slot == kLocked)
            *slot = kJustUnlocked;
    }
}

} } }
