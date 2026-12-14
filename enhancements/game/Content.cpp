#include "game/Content.h"
#include "common/Ini.h"
#include "game/DevLog.h"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace pmr { namespace enh {

namespace {

struct ItemInfo
{
    const char* key;
    const char* title;
};

const ItemInfo kItems[kContentItemCount] = {
    { "PcBase", "Pac-Man World Rally (PC game data)" },
    { "Mappy", "Mappy as a playable racer" },
    { "MrDriller", "Mr. Driller as a playable racer" },
    { "BattleArenas", "Two more battle arenas" },
    { "LetterHunt", "Letter Hunt mode" },
    { "ChallengesMenu", "Challenges menu" },
    { "SubterraneanSpeedway", "Subterranean Speedway (16th course)" },
    { "PspProgression", "Classic Cup with 4 races, Rally Cup with 16" },
    { "Clockbuster", "Clockbuster mode" },
    { "PspLanguages", "French, German, Italian and Spanish text" },
    { "IntroMovie", "Intro movie" },
    { "PspButtonArt", "PSP button art for the button prompts" },
};

const char* const kStatus[] = { "missing", "pending-converter", "ready", "failed" };

ContentSet g_current;

}

const char* ContentItemKey(ContentItem i)
{
    int n = (int)i;
    return n >= 0 && n < kContentItemCount ? kItems[n].key : "";
}

const char* ContentItemTitle(ContentItem i)
{
    int n = (int)i;
    return n >= 0 && n < kContentItemCount ? kItems[n].title : "";
}

const char* ItemStatusKey(ItemStatus s)
{
    int n = (int)s;
    return n >= 0 && n < 4 ? kStatus[n] : "missing";
}

bool ParseContentItem(const std::string& key, ContentItem* out)
{
    for (int i = 0; i < kContentItemCount; i++)
        if (EqualsNoCase(key, kItems[i].key)) {
            *out = (ContentItem)i;
            return true;
        }
    return false;
}

bool ParseItemStatus(const std::string& key, ItemStatus* out)
{
    for (int i = 0; i < 4; i++)
        if (EqualsNoCase(Trim(key), kStatus[i])) {
            *out = (ItemStatus)i;
            return true;
        }
    return false;
}

ContentSet::ContentSet()
{
    for (ItemStatus& s : m_items)
        s = ItemStatus::Missing;
    for (ItemStatus& s : m_clockbuster)
        s = ItemStatus::Missing;
}

ItemStatus ContentSet::Status(ContentItem i) const
{
    int n = (int)i;
    return n >= 0 && n < kContentItemCount ? m_items[n] : ItemStatus::Missing;
}

void ContentSet::SetStatus(ContentItem i, ItemStatus s)
{
    int n = (int)i;
    if (n >= 0 && n < kContentItemCount)
        m_items[n] = s;
}

bool ContentSet::HasRaceLevel(int level) const
{
    if (level < 0 || level >= kLevelCount)
        return false;
    if (level == kSubterraneanLevel)
        return Has(ContentItem::PcBase) && Has(ContentItem::SubterraneanSpeedway);
    return Has(ContentItem::PcBase);
}

ItemStatus ContentSet::ClockbusterLevelStatus(int level) const
{
    return level >= 0 && level < kLevelCount ? m_clockbuster[level] : ItemStatus::Missing;
}

bool ContentSet::HasClockbusterLevel(int level) const
{
    // A clockbuster course is the level's L1 geometry plus the L2 placements: it needs the race
    // level too (for SS: SS_L1).
    return ClockbusterLevelStatus(level) == ItemStatus::Ready && HasRaceLevel(level);
}

void ContentSet::SetClockbusterLevel(int level, ItemStatus s)
{
    if (level < 0 || level >= kLevelCount)
        return;
    m_clockbuster[level] = s;
    // The menu item follows the levels: Ready if any level is, else the "best" other state.
    ItemStatus best = ItemStatus::Missing;
    for (ItemStatus l : m_clockbuster) {
        if (l == ItemStatus::Ready) {
            best = ItemStatus::Ready;
            break;
        }
        if (l == ItemStatus::PendingConverter || (l == ItemStatus::Failed && best == ItemStatus::Missing))
            best = l;
    }
    m_items[(int)ContentItem::Clockbuster] = best;
}

int ContentSet::ClockbusterLevelCount() const
{
    int n = 0;
    for (int i = 0; i < kLevelCount; i++)
        n += HasClockbusterLevel(i) ? 1 : 0;
    return n;
}

void ContentSet::SetPcBase(ItemStatus s)
{
    static const ContentItem partA[] = { ContentItem::PcBase, ContentItem::Mappy, ContentItem::MrDriller, ContentItem::BattleArenas,
                                         ContentItem::LetterHunt, ContentItem::ChallengesMenu };
    for (ContentItem i : partA)
        SetStatus(i, s);
}

void ContentSet::Load(const Ini& ini)
{
    *this = ContentSet();
    for (int i = 0; i < kContentItemCount; i++) {
        ItemStatus s;
        if (ParseItemStatus(ini.Get("Items", kItems[i].key, "missing"), &s))
            m_items[i] = s;
    }
    for (int l = 0; l < kLevelCount; l++) {
        ItemStatus s;
        char key[32];
        std::snprintf(key, sizeof(key), "Clockbuster%02d", l);
        if (ParseItemStatus(ini.Get("Levels", key, "missing"), &s))
            m_clockbuster[l] = s;
    }
}

void ContentSet::Save(Ini& ini) const
{
    for (int i = 0; i < kContentItemCount; i++)
        ini.Set("Items", kItems[i].key, ItemStatusKey(m_items[i]));
    for (int l = 0; l < kLevelCount; l++) {
        char key[32];
        std::snprintf(key, sizeof(key), "Clockbuster%02d", l);
        ini.Set("Levels", key, ItemStatusKey(m_clockbuster[l]));
    }
}

bool ContentSet::operator==(const ContentSet& o) const
{
    return std::memcmp(m_items, o.m_items, sizeof(m_items)) == 0 && std::memcmp(m_clockbuster, o.m_clockbuster, sizeof(m_clockbuster)) == 0;
}

namespace Content {

const ContentSet& Current() { return g_current; }
void SetCurrent(const ContentSet& set)
{
    g_current = set;
    // Developer log (game/DevLog.h): the content set the game runs with (the manifest after the first-launch flow).
    if (devlog::Enabled()) {
        std::string items, cb;
        for (int i = 0; i < kContentItemCount; i++) {
            items += ' ';
            items += ContentItemKey((ContentItem)i);
            items += '=';
            items += ItemStatusKey(set.Status((ContentItem)i));
        }
        for (int l = 0; l < kLevelCount; l++)
            cb += set.HasClockbusterLevel(l) ? '1' : '0';
        devlog::Printf("content items%s clockbuster-levels %s classic-cup %d rally-cup %d", items.c_str(), cb.c_str(),
                       set.ClassicCupRaces(), set.RallyCupRaces());
    }
}

bool Available(ContentItem i, bool definitiveMode)
{
    if (!Has(i))
        return false;
    return i == ContentItem::PcBase || definitiveMode;
}

int CourseLevel(const std::string& code)
{
    static const char* const kCodes[kLevelCount] = { "CG", "MM", "RH", "GM", "CC", "FT", "JS", "PC",
                                                     "WW", "TF", "FH", "SC", "LL", "KK", "RM", "SS" };
    if (code.size() != 2)
        return -1;
    for (int i = 0; i < kLevelCount; i++)
        if (std::toupper((unsigned char)code[0]) == kCodes[i][0] && std::toupper((unsigned char)code[1]) == kCodes[i][1])
            return i;
    return -1;
}

namespace {

bool UsesConvertedPackImpl(const ContentSet& set, bool definitiveMode, const std::string& fileName);

}

bool UsesConvertedPack(const ContentSet& set, bool definitiveMode, const std::string& fileName)
{
    bool r = UsesConvertedPackImpl(set, definitiveMode, fileName);
    // Developer log (game/DevLog.h): every file the game opens for reading (content-path asks for each one),
    // "open <name> <converted|game>", repeats of the same file in a row once.
    if (devlog::Enabled()) {
        static int s_mode = -1;
        if (s_mode != (int)definitiveMode) {
            s_mode = (int)definitiveMode;
            devlog::Printf("content-path mode %s", definitiveMode ? "Definitive" : "Original");
        }
        static std::string s_last;
        std::string key = fileName + (r ? " converted" : " game");
        if (key != s_last) {
            s_last = key;
            devlog::Printf("open %s", key.c_str());
        }
    }
    return r;
}

namespace {

bool UsesConvertedPackImpl(const ContentSet& set, bool definitiveMode, const std::string& fileName)
{
    if (!definitiveMode)
        return false;
    std::string n;
    for (char ch : fileName)
        n += (char)std::toupper((unsigned char)ch);
    if (n == "MCP.XPC")
        return set.Has(ContentItem::PspProgression) && set.Has(ContentItem::SubterraneanSpeedway);
    // "XX_L1.XPC" / "XX_L2.XPC"
    if (n.size() != 9 || (n.compare(2, 3, "_L1") != 0 && n.compare(2, 3, "_L2") != 0) || n.compare(5, 4, ".XPC") != 0)
        return false;
    int level = CourseLevel(n.substr(0, 2));
    if (level < 0)
        return false;
    if (n[4] == '1')
        return level == kSubterraneanLevel && set.HasRaceLevel(level);   // the PC has every other L1
    return set.HasClockbusterLevel(level);
}

}

} // namespace Content

} }
