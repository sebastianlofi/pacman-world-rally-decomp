// PSP languages in the PC game (content/README.md): the text tables the importer builds from the
// player's PSP image and the bitmap fonts' accented letters.
//
// Text: the PC interface holds English only, the PSP's LOC/PMR.<lang> tables hold `key = "text"`
// lines in five languages (the PSP resolves keys at pack load, DataPack_Base::Localize). The PSP's
// English text equals the PC's (265 of the 276 interface text records; the others are names and
// numbers), so the importer turns each table into English text -> translation
// (content/convert/Language.h, `content/loc/<code>.lang`), and the hook in
// InterfaceObject::SetText (0x0046E3A0, hooks/19-languages.patch) shows the translation of every
// interface string that has one. Text the PSP never had (the PC's own options) stays English.
//
// Fonts: FontManager::Add (0x004BE030) lays out the PC character set; the hook gives fonts whose
// sheet has room the PSP's set with the accented letters (the importer's converted font sheets:
// PC cells plus the PSP's accented cells), and maps the accented letters of every other font to
// their plain letters, so nothing is ever drawn as a wrong glyph.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace language {

enum class Language : int { English = 0, French, German, Italian, Spanish, Count };

const char* LanguageCode(Language l);        // "eng", "fre", "ger", "ita", "spa" (the PSP's LOC suffixes)
const char* LanguageName(Language l);        // "English", "Francais", ... (8-bit, the game's text encoding)
const char* LanguageSettingName(Language l); // "English", "French", ... ([Content] Language)
bool ParseLanguage(const std::string& s, Language* out);   // code, setting name or own name, any case

// Table file: content/loc/<code>.lang, written by the importer.
std::string TableFileName(Language l);       // "fre.lang"
const char* const kTableMagic = "PMR-LANG 1";

// English text -> translation (exact match).
class Table
{
public:
    bool Parse(const std::string& fileText);
    bool Load(const std::string& path);
    const std::string* Find(const std::string& english) const;
    size_t Size() const;
    void Add(const std::string& english, const std::string& text);
    std::string Serialize() const;           // the file format (sorted by English text)
private:
    std::vector<std::pair<std::string, std::string>> m_entries;   // sorted by English text
    bool m_sorted = true;
    void Sort();
};

std::string EscapeField(const std::string& s);
std::string UnescapeField(const std::string& s);

// The languages whose table is installed in `contentRoot`/loc (English always first).
std::vector<Language> InstalledLanguages(const std::string& contentRoot);

// Runtime state: the content root and the chosen language (0 = English: text unchanged). Tables are
// loaded once and kept for the whole run, so strings handed to the game stay valid after a change.
void SetContentRoot(const std::string& contentRoot);
void SetLanguage(Language l);
Language Current();
// The text to show for the game's English `text` (itself when the language is English, the table
// has no entry or `text` is null).
const char* Localize(const char* text);
// The languages installed under the content root set above.
std::vector<Language> Installed();
// The language start-up applies for the saved `saved`: itself when Definitive content is on and its
// table is installed under the content root (the list the Language Options page offers), else English.
// Does not need the PspLanguages item: a table alone is enough, as it is for the page.
Language StartupLanguage(Language saved, bool definitiveContent);
// For tests: forget the loaded tables, the font sheets and the settings above.
void ResetForTests();

// FontManager::Add hook (game/HookApi.h FontLayout): the map and glyphs for a font of `style` on a
// texW x texH sheet. `originalMap` = the 0x80-entry map the game built. On true, `*map` (256
// entries) is ours; `*glyphs` is ours too (`*glyphCount` records) or null = keep the game's glyphs.
struct GlyphRecord   // Gfx::FontGlyph, 0x18 bytes
{
    float u0, v0, u1, v1;
    int16_t ofsX, ofsY, width, advance;
};
bool FontLayout(unsigned slot, int style, int texW, int texH, float charW, float charH, float glyphW,
                const uint16_t* originalMap, const uint16_t** map, const GlyphRecord** glyphs, unsigned* glyphCount);

// Converted font sheets (content/convert/Language.h ConvertFontSheets): content/fonts/<PC texture
// name without .btf>.font = "PMRFONT1", u32 width, u32 height (little-endian), RGBA8 rows top-down.
std::string FontSheetFileName(const std::string& textureName);   // "font_32x32_Paccb_PC-nm-nc.font"
bool WriteFontSheet(const std::string& path, uint32_t w, uint32_t h, const uint8_t* rgba);
bool ReadFontSheet(const std::string& path, uint32_t* w, uint32_t* h, std::vector<uint8_t>* rgba);

// TextureManager::Load hook (game/HookApi.h TextureOverride): with font sheets on (Definitive mode
// with PspLanguages installed), a texture whose name has a converted sheet is replaced by a copy of
// its header (`headerSize` bytes) that points at the sheet (format 0xA0 RGBA, its size); everything
// else is returned unchanged. `dataOffset` = offset of the header's pixel pointer. Sheets and
// headers are loaded once and kept for the whole run.
void EnableFontSheets(bool on);
bool FontSheetsEnabled();
const void* TextureOverride(const void* header, size_t headerSize, const char* name, size_t dataOffset);

} } }
