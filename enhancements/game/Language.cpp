#include "game/Language.h"

#include "common/FontCells.h"
#include "game/DevLog.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace pmr { namespace enh { namespace language {

namespace fs = std::filesystem;

namespace {

const char* const kCodes[] = { "eng", "fre", "ger", "ita", "spa" };
const char* const kNames[] = { "English", "Fran\347ais", "Deutsch", "Italiano", "Espa\361ol" };
const char* const kPlainNames[] = { "English", "Francais", "Deutsch", "Italiano", "Espanol" };
const char* const kSettingNames[] = { "English", "French", "German", "Italian", "Spanish" };

bool EqualsNoCase(const std::string& a, const char* b)
{
    size_t n = std::strlen(b);
    if (a.size() != n)
        return false;
    for (size_t i = 0; i < n; i++)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i]))
            return false;
    return true;
}

bool ReadText(const std::string& path, std::string* out)
{
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f)
        return false;
    std::string s;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
        s.append(buf, n);
    std::fclose(f);
    *out = s;
    return true;
}

struct State
{
    std::string contentRoot;
    Language current = Language::English;
    std::map<int, std::unique_ptr<Table>> tables;   // loaded once per language, never freed
    bool fontSheets = false;
    struct Sheet
    {
        std::vector<uint8_t> pixels;
        std::vector<unsigned char> header;   // the replacement header (empty = no sheet for that name)
    };
    std::map<std::string, std::unique_ptr<Sheet>> sheets;   // by texture name, never freed
};

State& St()
{
    static State s;
    return s;
}

const Table* TableFor(Language l)
{
    State& s = St();
    auto it = s.tables.find((int)l);
    if (it != s.tables.end())
        return it->second.get();
    std::unique_ptr<Table> t(new Table);
    bool ok = !s.contentRoot.empty() && t->Load((fs::path(s.contentRoot) / "loc" / TableFileName(l)).string());
    Table* raw = ok ? t.get() : nullptr;
    s.tables[(int)l] = ok ? std::move(t) : nullptr;
    return raw;
}

}

const char* LanguageCode(Language l)
{
    int i = (int)l;
    return i >= 0 && i < (int)Language::Count ? kCodes[i] : kCodes[0];
}

const char* LanguageName(Language l)
{
    int i = (int)l;
    return i >= 0 && i < (int)Language::Count ? kNames[i] : kNames[0];
}

const char* LanguageSettingName(Language l)
{
    int i = (int)l;
    return i >= 0 && i < (int)Language::Count ? kSettingNames[i] : kSettingNames[0];
}

bool ParseLanguage(const std::string& s, Language* out)
{
    for (int i = 0; i < (int)Language::Count; i++)
        if (EqualsNoCase(s, kCodes[i]) || EqualsNoCase(s, kPlainNames[i]) || EqualsNoCase(s, kNames[i]) ||
            EqualsNoCase(s, kSettingNames[i])) {
            if (out)
                *out = (Language)i;
            return true;
        }
    return false;
}

std::string TableFileName(Language l)
{
    return std::string(LanguageCode(l)) + ".lang";
}

// ---- table --------------------------------------------------------------------------------------

std::string EscapeField(const std::string& s)
{
    std::string o;
    for (char c : s) {
        if (c == '\\')
            o += "\\\\";
        else if (c == '\t')
            o += "\\t";
        else if (c == '\n')
            o += "\\n";
        else if (c == '\r')
            o += "\\r";
        else
            o += c;
    }
    return o;
}

std::string UnescapeField(const std::string& s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '\\' || i + 1 >= s.size()) {
            o += s[i];
            continue;
        }
        char n = s[++i];
        o += n == 't' ? '\t' : n == 'n' ? '\n' : n == 'r' ? '\r' : n;
    }
    return o;
}

void Table::Add(const std::string& english, const std::string& text)
{
    m_entries.emplace_back(english, text);
    m_sorted = false;
}

void Table::Sort()
{
    if (m_sorted)
        return;
    std::stable_sort(m_entries.begin(), m_entries.end(),
                     [](const std::pair<std::string, std::string>& a, const std::pair<std::string, std::string>& b) { return a.first < b.first; });
    // One entry per English text: the first added wins.
    auto last = std::unique(m_entries.begin(), m_entries.end(),
                            [](const std::pair<std::string, std::string>& a, const std::pair<std::string, std::string>& b) { return a.first == b.first; });
    m_entries.erase(last, m_entries.end());
    m_sorted = true;
}

size_t Table::Size() const
{
    const_cast<Table*>(this)->Sort();
    return m_entries.size();
}

const std::string* Table::Find(const std::string& english) const
{
    const_cast<Table*>(this)->Sort();
    auto it = std::lower_bound(m_entries.begin(), m_entries.end(), english,
                               [](const std::pair<std::string, std::string>& e, const std::string& k) { return e.first < k; });
    if (it == m_entries.end() || it->first != english)
        return nullptr;
    return &it->second;
}

bool Table::Parse(const std::string& text)
{
    m_entries.clear();
    m_sorted = true;
    size_t pos = 0;
    bool header = false;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!header) {
            if (line != kTableMagic)
                return false;
            header = true;
            continue;
        }
        if (line.empty() || line[0] == '#')
            continue;
        size_t tab = line.find('\t');
        if (tab == std::string::npos)
            continue;
        Add(UnescapeField(line.substr(0, tab)), UnescapeField(line.substr(tab + 1)));
    }
    Sort();
    return header;
}

bool Table::Load(const std::string& path)
{
    std::string text;
    return ReadText(path, &text) && Parse(text);
}

std::string Table::Serialize() const
{
    const_cast<Table*>(this)->Sort();
    std::string o = std::string(kTableMagic) + "\n";
    o += "# English text <TAB> translation (\\t \\n \\\\ escaped); built by the importer from the player's PSP copy\n";
    for (const auto& e : m_entries)
        o += EscapeField(e.first) + "\t" + EscapeField(e.second) + "\n";
    return o;
}

// ---- runtime --------------------------------------------------------------------------------------

std::vector<Language> InstalledLanguages(const std::string& contentRoot)
{
    std::vector<Language> out{ Language::English };
    std::error_code ec;
    for (int i = 1; i < (int)Language::Count; i++)
        if (!contentRoot.empty() && fs::is_regular_file(fs::path(contentRoot) / "loc" / TableFileName((Language)i), ec))
            out.push_back((Language)i);
    return out;
}

void SetContentRoot(const std::string& contentRoot)
{
    if (St().contentRoot != contentRoot) {
        St().contentRoot = contentRoot;
        St().tables.clear();
    }
}

void SetLanguage(Language l)
{
    Language before = St().current;
    St().current = (int)l >= 0 && l < Language::Count ? l : Language::English;
    if (devlog::Enabled() && St().current != before)
        devlog::Printf("language %s (table %s)", LanguageSettingName(St().current),
                       St().current == Language::English ? "none needed"
                       : TableFor(St().current) ? "loaded" : "MISSING");
}

Language Current()
{
    return St().current;
}

namespace {

// Developer log (game/DevLog.h): the interface's texts as SetText shows them, "text <english> => <shown>"
// ("=" when unchanged), each text at most once per 3 s, so the log reads as the pages the game shows.
void LogText(const char* text, const char* shown)
{
    if (!devlog::Enabled() || !text || !*text)
        return;
    static std::map<std::string, unsigned long long> s_last;
    unsigned long long now = (unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    unsigned long long& t = s_last[text];
    if (t && now - t < 3000)
        return;
    t = now;
    if (shown == text)
        devlog::Printf("text %s =", text);
    else
        devlog::Printf("text %s => %s", text, shown);
}

const char* LocalizeImpl(const char* text);

}

const char* Localize(const char* text)
{
    const char* shown = LocalizeImpl(text);
    LogText(text, shown);
    return shown;
}

namespace {

const char* LocalizeImpl(const char* text)
{
    if (!text || St().current == Language::English || !*text)
        return text;
    const Table* t = TableFor(St().current);
    if (!t)
        return text;
    const std::string* s = t->Find(text);
    return s ? s->c_str() : text;
}

}

std::vector<Language> Installed()
{
    return InstalledLanguages(St().contentRoot);
}

Language StartupLanguage(Language saved, bool definitiveContent)
{
    if (!definitiveContent || saved == Language::English)
        return Language::English;
    for (Language l : Installed())
        if (l == saved)
            return saved;
    return Language::English;
}

void ResetForTests()
{
    St().tables.clear();
    St().contentRoot.clear();
    St().current = Language::English;
    St().fontSheets = false;
    St().sheets.clear();
}

// ---- fonts ------------------------------------------------------------------------------------------

bool FontLayout(unsigned slot, int style, int texW, int texH, float charW, float charH, float glyphW,
                const uint16_t* originalMap, const uint16_t** map, const GlyphRecord** glyphs, unsigned* glyphCount)
{
    static uint16_t s_maps[16][256];
    static GlyphRecord s_glyphs[16][192];
    if (slot >= 16 || !originalMap || !map || !glyphs || !glyphCount || style < 0 || style >= fontcells::kStyleCount)
        return false;
    uint16_t* m = s_maps[slot];
    const bool caps = style == 1 || style == 3;
    std::string chars = std::string(fontcells::EnglishCharset(style)) + fontcells::PspAccents(style);
    const bool extended = chars.size() != std::strlen(fontcells::EnglishCharset(style)) &&
                          chars.size() + 1 <= 192 && fontcells::GlyphsFit((int)chars.size(), texW, texH, charW, charH, glyphW);
    if (extended) {
        std::fill(m, m + 256, (uint16_t)0);
        GlyphRecord* g = s_glyphs[slot];
        GlyphRecord zero = { 0, 0, 0, 0, 0, 0, (int16_t)(uint16_t)glyphW, (int16_t)(uint16_t)glyphW };
        g[0] = zero;
        for (size_t i = 0; i < chars.size(); i++) {
            if (chars[i] != ' ')
                m[(uint8_t)chars[i]] = (uint16_t)(i + 1);
            fontcells::GlyphCell c = fontcells::GlyphAt((int)i + 1, texW, texH, charW, charH, glyphW);
            GlyphRecord r = { c.u0, c.v0, c.u1, c.v1, 0, 0, zero.width, zero.advance };
            g[i + 1] = r;
        }
        if (m['<'])
            g[0] = g[m['<']];   // as the original: unmapped characters draw the '<' cell
        *glyphs = g;
        *glyphCount = (unsigned)chars.size() + 1;
    } else {
        std::copy(originalMap, originalMap + 0x80, m);
        std::fill(m + 0x80, m + 256, (uint16_t)0);
        *glyphs = nullptr;
        *glyphCount = 0;
    }
    if (caps)
        for (int c = 0; c < 256; c++) {
            uint8_t u = fontcells::UpperLatin1((uint8_t)c);
            if (u != c && !m[c] && m[u])
                m[c] = m[u];
        }
    // Everything else above 0x7F: its plain letter (the case the font has).
    for (int c = 0x80; c < 256; c++) {
        if (m[c])
            continue;
        char p = fontcells::PlainLetter((uint8_t)c);
        if (!p)
            continue;
        uint8_t b = (uint8_t)p;
        if (!m[b] && caps)
            b = fontcells::UpperLatin1(b);
        if (!m[b] && !caps && b >= 'A' && b <= 'Z')
            b = (uint8_t)(b + 0x20);
        m[c] = m[b];
    }
    *map = m;
    return true;
}

// ---- font sheets -----------------------------------------------------------------------------------

std::string FontSheetFileName(const std::string& textureName)
{
    std::string n = fs::path(textureName).filename().string();
    if (n.size() > 4 && (n.compare(n.size() - 4, 4, ".btf") == 0 || n.compare(n.size() - 4, 4, ".BTF") == 0))
        n.resize(n.size() - 4);
    return n + ".font";
}

static const char kSheetMagic[8] = { 'P', 'M', 'R', 'F', 'O', 'N', 'T', '1' };

bool WriteFontSheet(const std::string& path, uint32_t w, uint32_t h, const uint8_t* rgba)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    unsigned char hdr[16];
    std::memcpy(hdr, kSheetMagic, 8);
    for (int i = 0; i < 4; i++) {
        hdr[8 + i] = (unsigned char)(w >> (8 * i));
        hdr[12 + i] = (unsigned char)(h >> (8 * i));
    }
    size_t n = (size_t)w * h * 4;
    bool ok = std::fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr) && std::fwrite(rgba, 1, n, f) == n;
    return std::fclose(f) == 0 && ok;
}

bool ReadFontSheet(const std::string& path, uint32_t* w, uint32_t* h, std::vector<uint8_t>* rgba)
{
    std::string s;
    if (!ReadText(path, &s) || s.size() < 16 || std::memcmp(s.data(), kSheetMagic, 8) != 0)
        return false;
    uint32_t sw = 0, sh = 0;
    for (int i = 0; i < 4; i++) {
        sw |= (uint32_t)(unsigned char)s[8 + i] << (8 * i);
        sh |= (uint32_t)(unsigned char)s[12 + i] << (8 * i);
    }
    // Power-of-two sizes the GL texture path takes (TexHeader keeps log2 sizes), at most 1024.
    if (!sw || !sh || (sw & (sw - 1)) || (sh & (sh - 1)) || sw > 1024 || sh > 1024 || s.size() != 16 + (size_t)sw * sh * 4)
        return false;
    *w = sw;
    *h = sh;
    rgba->assign(s.begin() + 16, s.end());
    return true;
}

void EnableFontSheets(bool on)
{
    St().fontSheets = on;
}

bool FontSheetsEnabled()
{
    return St().fontSheets;
}

const void* TextureOverride(const void* header, size_t headerSize, const char* name, size_t dataOffset)
{
    State& st = St();
    if (!st.fontSheets || !header || !name || std::strncmp(name, "font_", 5) != 0 || st.contentRoot.empty() ||
        dataOffset + sizeof(void*) > headerSize || headerSize < 4)
        return header;
    auto it = st.sheets.find(name);
    if (it == st.sheets.end()) {
        std::unique_ptr<State::Sheet> sh(new State::Sheet);
        uint32_t w = 0, h = 0;
        if (ReadFontSheet((fs::path(st.contentRoot) / "fonts" / FontSheetFileName(name)).string(), &w, &h, &sh->pixels)) {
            sh->header.assign((const unsigned char*)header, (const unsigned char*)header + headerSize);
            unsigned char lw = 0, lh = 0;
            while ((1u << lw) < w)
                lw++;
            while ((1u << lh) < h)
                lh++;
            sh->header[0] = 0xA0;   // RGBA8, mips built by the upload
            sh->header[1] = 0;
            sh->header[2] = lw;
            sh->header[3] = lh;
            const void* px = sh->pixels.data();
            std::memcpy(&sh->header[dataOffset], &px, sizeof(px));
        }
        it = st.sheets.emplace(name, std::move(sh)).first;
    }
    return it->second->header.empty() ? header : it->second->header.data();
}

} } }
