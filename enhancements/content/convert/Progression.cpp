#include "content/convert/Progression.h"

#include "content/convert/Course.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <set>

namespace pmr { namespace enh { namespace content {

namespace fs = std::filesystem;

namespace {

const uint32_t kProgressionGroup = 3;   // the single entry of mcp.xpc / mcp.xpp

bool IsPackNameChar(uint8_t c)
{
    return std::isalnum(c) || c == '_';
}

// The NUL-terminated name at `off`, or "" when it is not one.
std::string NameAt(const Bytes& d, uint32_t off)
{
    std::string s;
    for (size_t i = off; i < d.size() && s.size() < 32; i++) {
        uint8_t c = d[i];
        if (!c)
            return s.size() >= 3 && std::isalpha((uint8_t)s[0]) ? s : std::string();
        if (!IsPackNameChar(c))
            return std::string();
        s += (char)c;
    }
    return std::string();
}

bool IsSubterraneanPack(const std::string& n)
{
    return n == "SS_L1" || n == "SS_L2";
}

// <dir>/<name> with any case of the name (the player's install may be on a case-sensitive disk).
std::string FindNoCase(const std::string& dir, const std::string& name)
{
    std::error_code ec;
    for (const fs::directory_entry& e : fs::directory_iterator(dir, ec)) {
        std::string f = e.path().filename().string();
        if (f.size() == name.size() &&
            std::equal(f.begin(), f.end(), name.begin(), [](char a, char b) { return std::tolower((uint8_t)a) == std::tolower((uint8_t)b); }))
            return e.path().string();
    }
    return std::string();
}

const PackFile::Entry* ProgressionEntry(const PackFile& p)
{
    const PackFile::Entry* found = nullptr;
    for (const PackFile::Entry& e : p.entries)
        if (e.group == kProgressionGroup && !e.opaque) {
            if (found)
                return nullptr;   // more than one: not a progression pack
            found = &e;
        }
    return found;
}

}

std::vector<std::string> ProgressionPackNames(const PackFile& pack)
{
    std::vector<std::string> out;
    const PackFile::Entry* e = ProgressionEntry(pack);
    if (!e)
        return out;
    std::vector<uint32_t> slots = e->relocs;
    std::sort(slots.begin(), slots.end());
    for (uint32_t slot : slots) {
        if ((size_t)slot + 4 > e->data.size())
            continue;
        std::string n = NameAt(e->data, pack.Word(*e, slot));
        if (!n.empty())
            out.push_back(n);
    }
    return out;
}

bool CheckPspProgression(const PackFile& converted, const PackFile* pcMcp, std::vector<std::string>* problems)
{
    std::vector<std::string> local;
    std::vector<std::string>& pr = problems ? *problems : local;
    size_t before = pr.size();
    if (!ProgressionEntry(converted)) {
        pr.push_back("not a progression pack (one group-3 entry expected)");
        return false;
    }
    std::vector<std::string> names = ProgressionPackNames(converted);
    if (std::find(names.begin(), names.end(), "SS_L1") == names.end())
        pr.push_back("the progression does not name SS_L1 (Subterranean Speedway)");
    if (pcMcp) {
        std::vector<std::string> pcNames = ProgressionPackNames(*pcMcp);
        if (pcNames.empty())
            pr.push_back("the PC progression names no packs");
        std::set<std::string> known(pcNames.begin(), pcNames.end());
        std::set<std::string> reported;
        for (const std::string& n : names)
            if (!known.count(n) && !IsSubterraneanPack(n) && reported.insert(n).second)
                pr.push_back("pack '" + n + "' is not in the PC progression");
    }
    return pr.size() == before;
}

bool ConvertProgressionFile(const std::string& pspPath, const std::string& outPath, const std::string& pcDir,
                            std::string* error)
{
    std::string err;
    if (!ConvertCourseFile(pspPath, outPath, pcDir, std::string(), nullptr, &err)) {
        if (error)
            *error = err;
        return false;
    }
    Bytes raw;
    PackFile out;
    if (!ReadFileBytes(outPath, raw) || !out.Parse(raw, PackPlatform::PC, &err)) {
        if (error)
            *error = "converted progression unreadable: " + err;
        return false;
    }
    PackFile pc;
    bool havePc = false;
    std::string pcPath = pcDir.empty() ? std::string() : FindNoCase(pcDir, "mcp.xpc");
    Bytes pcRaw;
    if (!pcPath.empty() && ReadFileBytes(pcPath, pcRaw))
        havePc = pc.Parse(pcRaw, PackPlatform::PC, nullptr);
    std::vector<std::string> problems;
    if (!CheckPspProgression(out, havePc ? &pc : nullptr, &problems)) {
        std::error_code ec;
        fs::remove(outPath, ec);
        if (error)
            *error = problems.empty() ? "progression check failed" : problems[0];
        return false;
    }
    return true;
}

} } }
