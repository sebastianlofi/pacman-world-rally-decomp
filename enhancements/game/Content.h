// What game content is installed: the query API the game's hooks use to show or hide menu
// entries and to pick which unlock rules apply (content/README.md).
//
// The importer (enhancements/import/) writes a manifest into the user-data folder after the
// "Add your game" setup screen has run; the enhanced build loads it at start-up
// (Content::SetCurrent) and every hook asks
//
//     if (pmr::enh::Content::Has(pmr::enh::ContentItem::SubterraneanSpeedway)) ...
//
// An item is "installed" only when its data is ready to load. A source that was read but whose
// converter does not exist yet (PSP models, the movie decoder) is recorded as PendingConverter:
// Has() is false for it, so menus keep the entry hidden, and the next importer version converts it
// from the originals kept in the user-data folder without asking for the disc again.
//
// Has() is about the files only. Whether a PC-data feature is switched on at all is the
// [Content] Mode setting (Original / Definitive); Content::Available() combines both.
#pragma once

#include <cstdint>
#include <string>

namespace pmr { namespace enh {

class Ini;

enum class ContentItem : int
{
    PcBase = 0,            // the PC game data (packs + music), required for everything
    // Part A: already in the PC data (content/README.md); installed with PcBase.
    Mappy,                 // kart 16
    MrDriller,             // kart 14
    BattleArenas,          // battle worlds 3 and 4 (PSP menu entries)
    LetterHunt,            // game mode 9 (PSP menu entry)
    ChallengesMenu,        // the PSP "Challenges" menu (Letter Hunt, Clockbuster, Time Trial)
    // From the player's PSP image.
    SubterraneanSpeedway,  // level 15: SS_L1 converted (race, time trial, letter hunt)
    PspProgression,        // mcp.xpp converted: Classic Cup with 4 races, Rally Cup with 16
    Clockbuster,           // at least one clockbuster level (*_L2) converted: the menu entry
    PspLanguages,          // LOC/PMR.eng|fre|ger|ita|spa (as-is copies)
    IntroMovie,            // movies/PSP/Intro.pmf (Intro2.pmf is byte-identical)
    PspButtonArt,          // Kart.xpp: the PSP's Cross / Circle / Triangle for the generated glyphs
                           // (input/GlyphGen.h; the glyphs themselves are made from the PC data too)
    Count
};

enum class ItemStatus : int
{
    Missing = 0,           // no source for it was imported
    PendingConverter,      // the source files are imported, the converter is not written yet
    Ready,                 // installed: the game can load it
    Failed,                // the import / conversion of this item failed (see the manifest note)
};

const int kContentItemCount = (int)ContentItem::Count;
const int kLevelCount = 16;           // level index as in the 16-entry save arrays; 15 = SS
const int kSubterraneanLevel = 15;

const char* ContentItemKey(ContentItem i);     // manifest key ("SubterraneanSpeedway")
const char* ContentItemTitle(ContentItem i);   // our own text for the setup screen
const char* ItemStatusKey(ItemStatus s);       // "ready", "pending-converter", ...
bool ParseContentItem(const std::string& key, ContentItem* out);
bool ParseItemStatus(const std::string& key, ItemStatus* out);

// The installed content set (the manifest's [Items] and [Levels] sections).
class ContentSet
{
public:
    ContentSet();

    ItemStatus Status(ContentItem i) const;
    void SetStatus(ContentItem i, ItemStatus s);
    bool Has(ContentItem i) const { return Status(i) == ItemStatus::Ready; }

    // Per level (0..15). Races, time trial and letter hunt run on the *_L1 packs: levels 0-14 come
    // with the PC data, 15 with Subterranean Speedway. Clockbuster needs a converted *_L2 pack
    // per level.
    bool HasRaceLevel(int level) const;
    bool HasLetterHuntLevel(int level) const { return HasRaceLevel(level); }
    bool HasClockbusterLevel(int level) const;
    ItemStatus ClockbusterLevelStatus(int level) const;
    void SetClockbusterLevel(int level, ItemStatus s);   // also keeps the Clockbuster item in step
    int ClockbusterLevelCount() const;                    // how many are Ready
    // Classic Cup / Rally Cup race counts with this content (PC 3 / 15; PSP progression 4 / 16).
    int ClassicCupRaces() const { return Has(ContentItem::PspProgression) && Has(ContentItem::SubterraneanSpeedway) ? 4 : 3; }
    int RallyCupRaces() const { return Has(ContentItem::PspProgression) && Has(ContentItem::SubterraneanSpeedway) ? 16 : 15; }

    // Sets every Part A item from PcBase (they need no other data).
    void SetPcBase(ItemStatus s);

    // Manifest sections [Items] and [Levels]. Unknown keys are ignored (a newer importer may add
    // items); a missing key reads as Missing.
    void Load(const Ini& manifest);
    void Save(Ini& manifest) const;

    bool operator==(const ContentSet& o) const;
    bool operator!=(const ContentSet& o) const { return !(*this == o); }

private:
    ItemStatus m_items[kContentItemCount];
    ItemStatus m_clockbuster[kLevelCount];
};

namespace Content {

// The set the running game uses (empty = nothing installed until SetCurrent).
const ContentSet& Current();
void SetCurrent(const ContentSet& set);

inline bool Has(ContentItem i) { return Current().Has(i); }
inline bool HasRaceLevel(int level) { return Current().HasRaceLevel(level); }
inline bool HasClockbusterLevel(int level) { return Current().HasClockbusterLevel(level); }

// Has(i) and, for the items that change the original game, [Content] Mode = Definitive.
// PcBase is always available when installed.
bool Available(ContentItem i, bool definitiveMode);

// content-path (hooks/01-platform-main.patch, OpenFile_475000 through hooks::ResolveFilePath): whether
// the game's file `fileName` (a base name in any case, "SS_L1.xpc") is read from the converted packs
// in <user data>/content/packs. Only in Definitive mode and only for installed items: SS_L1 (race
// level 15), a course's *_L2 (its clockbuster level), mcp.xpc (the PSP progression, only together
// with Subterranean Speedway: it lists SS in the cups). Everything else comes from the game data.
bool UsesConvertedPack(const ContentSet& set, bool definitiveMode, const std::string& fileName);
// Level index (0..15, the save arrays' order) of a course code ("CG" 0 .. "RM" 14, "SS" 15); -1 = none.
int CourseLevel(const std::string& code);

} // namespace Content

} }
