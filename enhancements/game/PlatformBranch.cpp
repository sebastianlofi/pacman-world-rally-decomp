#include "game/PlatformBranch.h"
#include "game/DevLog.h"

#include <cstdio>
#include <cstring>
#include <set>
#include <string>

namespace pmr { namespace enh { namespace platform_branch {

namespace {

struct ElementRule
{
    const char* pattern;   // '?' = one character, '*' = any run
    Branch branch;
};

// Element names of the PC Intrface.xpc whose conditions read the platform variable (both twins of a
// PSP / PC pair, so that one of them shows). Names not listed keep the PC branch.
const ElementRule kElements[] = {
    // single-player menu
    { "challenges_(PSP)_unselected", Branch::Challenges },
    { "i_4_challenges_(PSP)", Branch::Challenges },
    { "timeTrials_unSelected", Branch::Challenges },
    { "i_3_timeTrials_(non-PSP)", Branch::Challenges },
    { "Time_Trials_selected", Branch::Challenges },
    // cup pages (circuit; time trial / letter hunt / clockbuster)
    { "world_?_PSP", Branch::CupLayout },
    { "world_?_nonPSP", Branch::CupLayout },
    { "PMWR_world_?_PSP", Branch::CupLayout },
    { "PMWR_world_?_nonPSP", Branch::CupLayout },
    { "Classic_Images_PSP", Branch::CupLayout },
    { "Classic_Images_nonPSP", Branch::CupLayout },
    { "PMWR_Images_PSP", Branch::CupLayout },
    { "PMWR_Images_nonPSP", Branch::CupLayout },
    { "Level_Image_PSP", Branch::CupLayout },
    { "Level_Image_nonPSP", Branch::CupLayout },
    { "i_4?_classic_world_?_nonPSP", Branch::CupLayout },
    { "i_5?_classic_world_?_PSP", Branch::CupLayout },
    // records pages
    { "i16_world_15_(PSP)", Branch::Level15 },
    { "i_3_Letter_Hunt_(PSP)", Branch::LetterHunt },
    { "i_4_Clockbuster_(PSP)", Branch::Clockbuster },
    // battle world select
    { "i_4_invisible_Battle_World_3_(PSP)", Branch::BattleArenas },
    { "i_5_invisible_Battle_World_4_(PSP)", Branch::BattleArenas },
    // character select (face and wheel link of karts 14 and 16)
    { "unselectedFace_14", Branch::MrDriller },
    { "link_14", Branch::MrDriller },
    { "unselectedFace_16", Branch::Mappy },
    { "link_16", Branch::Mappy },
};

// Pages whose rules follow the PSP layout: identified by two of their element names.
struct PageRule
{
    const char* a;
    const char* b;
    Branch branch;
};
const PageRule kPages[] = {
    // cup select of time trial / letter hunt / clockbuster: "back" returns to the Challenges page
    { "Cup_Manager_unSelected", "i_50_classic_world_1_PSP", Branch::Challenges },
    // circuit cup select: the Classic / Rally cup actions for 4 / 16 races
    { "i_5_PMWR_cup", "PMWR_world_1_PSP", Branch::CupLayout },
};

const char* const kHiddenWithoutClockbuster[] = { "i_3_Clockbuster", "__unselected_Clockbuster" };

bool Glob(const char* p, const char* s)
{
    for (;; p++, s++) {
        if (*p == '*') {
            for (const char* t = s;; t++) {
                if (Glob(p + 1, t))
                    return true;
                if (!*t)
                    return false;
            }
        }
        if (!*p)
            return !*s;
        if (!*s || (*p != '?' && *p != *s))
            return false;
    }
}

}

const char* BranchName(Branch b)
{
    switch (b) {
    case Branch::Pc: return "PC";
    case Branch::Challenges: return "Challenges";
    case Branch::CupLayout: return "CupLayout";
    case Branch::Level15: return "Level15";
    case Branch::BattleArenas: return "BattleArenas";
    case Branch::LetterHunt: return "LetterHunt";
    case Branch::Clockbuster: return "Clockbuster";
    case Branch::MrDriller: return "MrDriller";
    case Branch::Mappy: return "Mappy";
    }
    return "?";
}

namespace {

// Developer log (game/DevLog.h): the element (or "page rules of <first element>") the next PlatformValue is for,
// and each distinct "branch <name> <Branch> pc <v> -> <v>" / "hidden <name>" decision once.
std::string g_logSubject;

bool FirstTime(const std::string& key)
{
    static std::set<std::string> s_seen;
    return s_seen.insert(key).second;
}

}

Branch ElementBranch(const char* name)
{
    if (!name)
        return Branch::Pc;
    for (const ElementRule& r : kElements)
        if (Glob(r.pattern, name)) {
            if (devlog::Enabled())
                g_logSubject = name;
            return r.branch;
        }
    return Branch::Pc;
}

Branch PageRuleBranch(ElementNameFn name, size_t count, const void* user)
{
    if (!name)
        return Branch::Pc;
    for (const PageRule& p : kPages) {
        bool a = false, b = false;
        for (size_t i = 0; i < count && !(a && b); i++) {
            const char* n = name(i, user);
            if (!n)
                continue;
            a = a || std::strcmp(n, p.a) == 0;
            b = b || std::strcmp(n, p.b) == 0;
        }
        if (a && b) {
            if (devlog::Enabled())
                g_logSubject = std::string("page-rules ") + p.a;
            return p.branch;
        }
    }
    return Branch::Pc;
}

bool BranchActive(Branch b, const ContentSet& set, bool definitiveMode)
{
    if (!definitiveMode)
        return false;
    switch (b) {
    case Branch::Pc: return false;
    case Branch::Challenges: return set.Has(ContentItem::ChallengesMenu);
    case Branch::CupLayout: return set.ClassicCupRaces() == 4;   // SS + the converted PSP progression
    case Branch::Level15: return set.HasRaceLevel(kSubterraneanLevel);
    case Branch::BattleArenas: return set.Has(ContentItem::BattleArenas);
    case Branch::LetterHunt: return set.Has(ContentItem::LetterHunt);
    case Branch::Clockbuster: return set.Has(ContentItem::Clockbuster);
    case Branch::MrDriller: return set.Has(ContentItem::MrDriller);
    case Branch::Mappy: return set.Has(ContentItem::Mappy);
    }
    return false;
}

int PlatformValue(Branch b, int pcValue, const ContentSet& set, bool definitiveMode)
{
    int v = BranchActive(b, set, definitiveMode) ? kPlatformPsp : pcValue;
    if (b != Branch::Pc && devlog::Enabled()) {
        char tail[64];
        std::snprintf(tail, sizeof tail, " %s pc %d -> %d", BranchName(b), pcValue, v);
        std::string line = g_logSubject + tail;
        if (FirstTime(line))
            devlog::Printf("branch %s", line.c_str());
    }
    return v;
}

bool ElementHidden(const char* name, const ContentSet& set, bool definitiveMode)
{
    if (!name || !definitiveMode || set.Has(ContentItem::Clockbuster))
        return false;
    for (const char* n : kHiddenWithoutClockbuster)
        if (std::strcmp(n, name) == 0) {
            if (devlog::Enabled() && FirstTime(std::string("hidden ") + name))
                devlog::Printf("branch hidden %s (no Clockbuster content)", name);
            return true;
        }
    return false;
}

} } }
