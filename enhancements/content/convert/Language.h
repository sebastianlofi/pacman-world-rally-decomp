// PSP languages for the PC game (content/README.md): the importer's converters for the PSP text
// tables and the PSP font sheets. The runtime side is game/Language.h.
//
// Text: the PSP's LOC/PMR.<lang> files are `key = "text"` lines (8-bit, Windows-1252; no escapes,
// '|' is the game's line break). The PC interface holds the English text itself, which equals the
// PSP English (PMR.eng) for every translatable string, so each language becomes a table English
// text -> translation (`content/loc/<code>.lang`, game/Language.h Table). One English text with
// several translations (On / Off, the same word in two menus): the most frequent one, ties the
// first in PMR.eng order. Characters no PSP font has are replaced (… -> "...", ’ -> ', œ -> oe,
// no-break space -> space, ° -> º, other letters -> their plain letter).
//
// Fonts: the PC sheets (256 x 256) have no room for accented letters; the PSP has the same fonts on
// 512 x 256 sheets with its character sets' accented letters appended (common/FontCells.h). A
// converted sheet is the decoded PSP sheet with the PC's own glyph cells copied over the cells of
// the English characters, laid out for the 512-wide sheet exactly as FontManager::Add lays out
// glyphs, so English text looks like the PC's and the accents come from the PSP. Written as
// `content/fonts/<PC texture name>.font` (game/Language.h FontSheet), used at run time in place of
// the PC texture of that name (hooks/19-languages.patch, TextureManager::Load).
#pragma once

#include "content/Bytes.h"
#include "content/Texture.h"
#include "game/Language.h"

#include <string>
#include <utility>
#include <vector>

namespace pmr { namespace enh { namespace content {

// ---- text ---------------------------------------------------------------------------------------

// `key = "text"` lines in file order (the key is everything before the first ` = "`, the text runs
// to the line's last '"'). Lines that do not have that shape are skipped. False if none has.
bool ParseLocTable(const Bytes& file, std::vector<std::pair<std::string, std::string>>* out);

// Replaces the characters the PSP fonts cannot draw (see above). `replaced` counts them.
std::string NormalizeLocText(const std::string& s, unsigned* replaced = nullptr);

struct LanguageTableReport
{
    unsigned keys = 0;          // keys of the English table
    unsigned translated = 0;    // English texts with a translation (table entries)
    unsigned missing = 0;       // English keys the language lacks
    unsigned conflicts = 0;     // English texts with more than one translation
    unsigned replacedChars = 0; // characters replaced by NormalizeLocText
};

// English table + one language's table -> English text -> translation. English texts that are
// empty or translate to themselves are left out.
bool BuildLanguageTable(const std::vector<std::pair<std::string, std::string>>& english,
                        const std::vector<std::pair<std::string, std::string>>& language,
                        language::Table* out, LanguageTableReport* report = nullptr);

// PMR.eng + PMR.<code> files -> <outDir>/<code>.lang for every language found (by the files'
// suffix: fre, ger, ita, spa). Returns the languages written; `error` only for write failures.
std::vector<language::Language> ConvertLanguageFiles(const std::vector<std::string>& locFiles, const std::string& outDir,
                                                     std::string* error = nullptr);

// ---- fonts --------------------------------------------------------------------------------------

// The font a texture name belongs to, the same for the PC and the PSP sheet
// ("font_32x32_Paccb_PC-nm-nc.btf" and "font_32x32_Paccb_PSP-nm-nc.btf" -> "font_32x32_paccb");
// empty when the name is not a font sheet. Cell size from the name ("font_<w>x<h>_...").
std::string FontKey(const std::string& textureName);
bool FontCellSize(const std::string& textureName, int* cellW, int* cellH);

// How many leading glyph cells of a PC sheet of this cell size are the English characters that are
// copied (the longest set a font of that size is used with: 32-pixel cells 58 = style 1, 25-pixel
// cells 90 = style 0); 0 = the font is not converted.
int FontPcCellLimit(int cellW, int cellH);

struct FontSheetReport
{
    unsigned pcCells = 0;       // PC cells copied
    unsigned emptyCells = 0;    // PC cells left out (empty)
    double meanDiff = 0.0;      // mean MeanAbsDiff of the copied cells against the PSP's (layout check)
};

// psp (512 wide) + pc (256 wide) sheets of one font -> the converted sheet (the PSP sheet's size).
bool BuildFontSheet(const Image& psp, const Image& pc, int cellW, int cellH, Image* out, FontSheetReport* report = nullptr,
                    std::string* error = nullptr);

// The font sheets of the PSP packs (gShared.xpp, Intrface.xpp) converted against the PC packs of the
// same name in `pcGameDir` (gShared.xpc, Intrface.xpc), written to `outDir` as <PC name>.font. The
// number written; 0 with an `error` when nothing could be converted.
struct FontConvertReport
{
    unsigned written = 0;
    std::vector<std::string> names;   // PC texture names written
    double worstDiff = 0.0;           // largest FontSheetReport::meanDiff
};
bool ConvertFontSheets(const std::vector<std::string>& pspPacks, const std::string& pcGameDir, const std::string& outDir,
                       FontConvertReport* report = nullptr, std::string* error = nullptr);

} } }
