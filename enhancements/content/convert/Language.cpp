#include "content/convert/Language.h"

#include "common/FontCells.h"
#include "content/Pack.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>

namespace pmr { namespace enh { namespace content {

namespace fs = std::filesystem;

// ---- text ---------------------------------------------------------------------------------------

bool ParseLocTable(const Bytes& file, std::vector<std::pair<std::string, std::string>>* out)
{
    out->clear();
    size_t pos = 0, n = file.size();
    while (pos < n) {
        size_t end = pos;
        while (end < n && file[end] != '\n')
            end++;
        std::string line(file.begin() + (std::ptrdiff_t)pos, file.begin() + (std::ptrdiff_t)end);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        size_t eq = line.find(" = \"");
        size_t last = line.rfind('"');
        if (eq == std::string::npos || eq == 0 || last == std::string::npos || last < eq + 4)
            continue;
        out->emplace_back(line.substr(0, eq), line.substr(eq + 4, last - (eq + 4)));
    }
    return !out->empty();
}

namespace {

bool InPspSet(uint8_t c)
{
    if (c < 0x80)
        return true;
    for (const char* p = fontcells::PspAccents(0); *p; p++)
        if ((uint8_t)*p == c)
            return true;
    return false;
}

}

std::string NormalizeLocText(const std::string& s, unsigned* replaced)
{
    std::string o;
    for (char ch : s) {
        uint8_t c = (uint8_t)ch;
        if (InPspSet(c)) {
            o += ch;
            continue;
        }
        if (replaced)
            (*replaced)++;
        switch (c) {
        case 0x85: o += "..."; continue;    // ellipsis
        case 0x9C: o += "oe"; continue;     // oe ligature
        case 0x8C: o += "OE"; continue;
        case 0xB0: o += '\xBA'; continue;   // degree sign -> masculine ordinal (the PSP's "no.")
        default: break;
        }
        char p = fontcells::PlainLetter(c);
        o += p ? p : ch;
    }
    return o;
}

bool BuildLanguageTable(const std::vector<std::pair<std::string, std::string>>& english,
                        const std::vector<std::pair<std::string, std::string>>& lang,
                        language::Table* out, LanguageTableReport* report)
{
    LanguageTableReport r;
    std::map<std::string, const std::string*> byKey;
    for (const auto& e : lang)
        byKey.emplace(e.first, &e.second);   // first definition of a key wins
    // English text -> (translation -> count), in PMR.eng order of first use.
    struct Choice { std::vector<std::pair<std::string, unsigned>> options; };
    std::map<std::string, Choice> choices;
    std::vector<std::string> order;
    for (const auto& e : english) {
        r.keys++;
        auto it = byKey.find(e.first);
        if (it == byKey.end()) {
            r.missing++;
            continue;
        }
        if (e.second.empty())
            continue;
        std::string t = NormalizeLocText(*it->second, &r.replacedChars);
        auto c = choices.find(e.second);
        if (c == choices.end()) {
            c = choices.emplace(e.second, Choice()).first;
            order.push_back(e.second);
        }
        bool found = false;
        for (auto& o : c->second.options)
            if (o.first == t) {
                o.second++;
                found = true;
            }
        if (!found)
            c->second.options.emplace_back(t, 1u);
    }
    for (const std::string& en : order) {
        const Choice& c = choices[en];
        if (c.options.size() > 1)
            r.conflicts++;
        const std::pair<std::string, unsigned>* best = &c.options[0];
        for (const auto& o : c.options)
            if (o.second > best->second)
                best = &o;   // strictly more: ties keep the first
        if (best->first == en)
            continue;
        out->Add(en, best->first);
        r.translated++;
    }
    if (report)
        *report = r;
    return r.translated > 0;
}

std::vector<language::Language> ConvertLanguageFiles(const std::vector<std::string>& locFiles, const std::string& outDir,
                                                     std::string* error)
{
    std::vector<language::Language> written;
    std::vector<std::pair<std::string, std::string>> english;
    std::map<language::Language, std::string> others;
    for (const std::string& f : locFiles) {
        std::string ext = fs::path(f).extension().string();
        if (ext.size() != 4)
            continue;
        language::Language l;
        if (!language::ParseLanguage(ext.substr(1), &l))
            continue;
        if (l == language::Language::English) {
            Bytes b;
            if (!ReadFileBytes(f, b) || !ParseLocTable(b, &english))
                return written;   // no usable English table: nothing to build
        } else {
            others[l] = f;
        }
    }
    if (english.empty())
        return written;
    std::error_code ec;
    fs::create_directories(outDir, ec);
    for (const auto& o : others) {
        Bytes b;
        std::vector<std::pair<std::string, std::string>> lang;
        if (!ReadFileBytes(o.second, b) || !ParseLocTable(b, &lang))
            continue;
        language::Table t;
        if (!BuildLanguageTable(english, lang, &t))
            continue;
        std::string text = t.Serialize();
        std::string path = (fs::path(outDir) / language::TableFileName(o.first)).string();
        if (!WriteFileBytes(path, Bytes(text.begin(), text.end()))) {
            if (error)
                *error = "cannot write " + path;
            return written;
        }
        written.push_back(o.first);
    }
    return written;
}

// ---- fonts --------------------------------------------------------------------------------------

std::string FontKey(const std::string& textureName)
{
    std::string n;
    for (char c : fs::path(textureName).filename().string())
        n += (char)std::tolower((unsigned char)c);
    if (n.compare(0, 5, "font_") != 0)
        return std::string();
    if (n.size() > 4 && n.compare(n.size() - 4, 4, ".btf") == 0)
        n.resize(n.size() - 4);
    for (const char* suffix : { "-nc", "-nm", "-nc", "_psp", "_pc" }) {
        size_t l = std::strlen(suffix);
        if (n.size() > l && n.compare(n.size() - l, l, suffix) == 0)
            n.resize(n.size() - l);
    }
    return n;
}

bool FontCellSize(const std::string& textureName, int* cellW, int* cellH)
{
    std::string key = FontKey(textureName);
    int w = 0, h = 0;
    char rest = 0;
    if (key.empty() || std::sscanf(key.c_str() + 5, "%dx%d%c", &w, &h, &rest) != 3 || rest != '_' || w <= 0 || h <= 0)
        return false;
    *cellW = w;
    *cellH = h;
    return true;
}

int FontPcCellLimit(int cellW, int cellH)
{
    if (cellW == 32 && cellH == 32)
        return (int)std::strlen(fontcells::EnglishCharset(1));   // 58
    if (cellW == 25 && cellH == 25)
        return (int)std::strlen(fontcells::EnglishCharset(0));   // 90
    return 0;
}

namespace {

bool CellEmpty(const Image& img, int x0, int y0, int w, int h)
{
    for (int y = y0; y < y0 + h && y < (int)img.h; y++)
        for (int x = x0; x < x0 + w && x < (int)img.w; x++)
            if (img.rgba[((size_t)y * img.w + (size_t)x) * 4 + 3] != 0)
                return false;
    return true;
}

Image Crop(const Image& img, int x0, int y0, int w, int h)
{
    Image o;
    o.w = (uint32_t)w;
    o.h = (uint32_t)h;
    o.rgba.assign((size_t)w * (size_t)h * 4, 0);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int sx = x0 + x, sy = y0 + y;
            if (sx < 0 || sy < 0 || sx >= (int)img.w || sy >= (int)img.h)
                continue;
            std::memcpy(&o.rgba[((size_t)y * (size_t)w + (size_t)x) * 4], &img.rgba[((size_t)sy * img.w + (size_t)sx) * 4], 4);
        }
    return o;
}

void Paste(Image& dst, const Image& src, int x0, int y0)
{
    for (int y = 0; y < (int)src.h; y++)
        for (int x = 0; x < (int)src.w; x++) {
            int dx = x0 + x, dy = y0 + y;
            if (dx < 0 || dy < 0 || dx >= (int)dst.w || dy >= (int)dst.h)
                continue;
            std::memcpy(&dst.rgba[((size_t)dy * dst.w + (size_t)dx) * 4], &src.rgba[((size_t)y * src.w + (size_t)x) * 4], 4);
        }
}

}

bool BuildFontSheet(const Image& psp, const Image& pc, int cellW, int cellH, Image* out, FontSheetReport* report,
                    std::string* error)
{
    int limit = FontPcCellLimit(cellW, cellH);
    if (!limit || psp.w <= pc.w || psp.h != pc.h || psp.rgba.size() != (size_t)psp.w * psp.h * 4 ||
        pc.rgba.size() != (size_t)pc.w * pc.h * 4) {
        if (error)
            *error = "font sheets do not fit (" + std::to_string(psp.w) + "x" + std::to_string(psp.h) + " PSP, " +
                     std::to_string(pc.w) + "x" + std::to_string(pc.h) + " PC)";
        return false;
    }
    FontSheetReport r;
    *out = psp;
    double diff = 0.0;
    for (int n = 1; n <= limit; n++) {
        if (!fontcells::GlyphsFit(n, (int)pc.w, (int)pc.h, (float)cellW, (float)cellH, (float)cellW))
            break;
        int px, py, qx, qy;
        fontcells::CellOrigin(n, (int)pc.w, (int)pc.h, (float)cellW, (float)cellH, &px, &py);
        fontcells::CellOrigin(n, (int)psp.w, (int)psp.h, (float)cellW, (float)cellH, &qx, &qy);
        if (CellEmpty(pc, px, py, cellW, cellH)) {
            r.emptyCells++;
            continue;
        }
        Image cell = Crop(pc, px, py, cellW, cellH);
        diff += MeanAbsDiff(cell, Crop(psp, qx, qy, cellW, cellH));
        Paste(*out, cell, qx, qy);
        r.pcCells++;
    }
    r.meanDiff = r.pcCells ? diff / r.pcCells : 0.0;
    if (report)
        *report = r;
    return true;
}

bool ConvertFontSheets(const std::vector<std::string>& pspPacks, const std::string& pcGameDir, const std::string& outDir,
                       FontConvertReport* report, std::string* error)
{
    FontConvertReport rep;
    std::string err;
    // The PSP sheets by font key.
    std::map<std::string, Image> psp;
    for (const std::string& path : pspPacks) {
        Bytes raw;
        PackFile pack;
        if (!ReadFileBytes(path, raw) || !pack.Parse(raw, DetectPackPlatform(path, raw), &err))
            continue;
        for (const PackFile::Entry& e : pack.entries)
            for (const TexDesc& t : pack.Textures(e)) {
                std::string key = FontKey(t.name);
                int cw, ch;
                if (key.empty() || psp.count(key) || !FontCellSize(t.name, &cw, &ch) || !FontPcCellLimit(cw, ch))
                    continue;
                Image img;
                if (DecodeTexture(pack, e, t, img, &err))
                    psp[key] = img;
            }
    }
    // The PC packs of the same names hold every PC sheet of those fonts.
    std::map<std::string, bool> done;
    std::error_code ec;
    for (const std::string& path : pspPacks) {
        std::string stem = fs::path(path).stem().string();
        std::string pcPath;
        for (const auto& d : fs::directory_iterator(pcGameDir, ec)) {
            std::string f = d.path().filename().string(), want = stem + ".xpc";
            if (f.size() == want.size() &&
                std::equal(f.begin(), f.end(), want.begin(), [](char a, char b) { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); }))
                pcPath = d.path().string();
        }
        Bytes raw;
        PackFile pack;
        if (pcPath.empty() || !ReadFileBytes(pcPath, raw) || !pack.Parse(raw, PackPlatform::PC, &err))
            continue;
        for (const PackFile::Entry& e : pack.entries)
            for (const TexDesc& t : pack.Textures(e)) {
                std::string key = FontKey(t.name);
                auto s = psp.find(key);
                int cw, ch;
                if (key.empty() || s == psp.end() || done.count(t.name) || !FontCellSize(t.name, &cw, &ch))
                    continue;
                Image pc, sheet;
                FontSheetReport fr;
                if (!DecodeTexture(pack, e, t, pc, &err) || !BuildFontSheet(s->second, pc, cw, ch, &sheet, &fr, &err))
                    continue;
                fs::create_directories(outDir, ec);
                std::string out = (fs::path(outDir) / language::FontSheetFileName(t.name)).string();
                if (!language::WriteFontSheet(out, sheet.w, sheet.h, sheet.rgba.data())) {
                    if (error)
                        *error = "cannot write " + out;
                    return false;
                }
                done[t.name] = true;
                rep.written++;
                rep.names.push_back(t.name);
                rep.worstDiff = std::max(rep.worstDiff, fr.meanDiff);
            }
    }
    if (report)
        *report = rep;
    if (!rep.written && error)
        *error = psp.empty() ? "no PSP font sheets" : "no PC font sheets to convert against";
    return rep.written > 0;
}

} } }
