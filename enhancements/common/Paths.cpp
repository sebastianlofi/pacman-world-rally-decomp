#include "common/Paths.h"
#include "common/Ini.h"

#include <cctype>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh {

std::string ToNativeSeparators(const std::string& path)
{
#ifdef _WIN32
    return path;
#else
    std::string out = path;
    for (char& c : out)
        if (c == '\\')
            c = '/';
    return out;
#endif
}

std::string JoinPath(const std::string& a, const std::string& b)
{
    if (a.empty())
        return b;
    return (fs::path(a) / fs::path(b)).string();
}

std::string ResolveGamePath(const std::string& root, const std::string& relative)
{
    std::error_code ec;
    fs::path cur(root);
    fs::path rel(ToNativeSeparators(relative));
    fs::path direct = cur / rel;
    if (fs::exists(direct, ec))
        return direct.string();
    for (const fs::path& part : rel) {
        if (part.empty() || part == ".")
            continue;
        fs::path next = cur / part;
        if (!fs::exists(next, ec)) {
            bool found = false;
            for (const fs::directory_entry& e : fs::directory_iterator(cur, ec)) {
                if (EqualsNoCase(e.path().filename().string(), part.string())) {
                    next = e.path();
                    found = true;
                    break;
                }
            }
            if (!found)
                return std::string();
        }
        cur = next;
    }
    return cur.string();
}


bool IsGameDataDir(const std::string& dir, std::string* matched)
{
    if (dir.empty())
        return false;
    std::error_code ec;
    const fs::path base(dir);
    const fs::path tries[2] = { base, base / "Data" };
    for (const fs::path& d : tries) {
        if (!fs::is_directory(d, ec))
            continue;
        for (const fs::directory_entry& e : fs::directory_iterator(d, ec)) {
            std::string name = e.path().filename().string();
            std::string ext = e.path().extension().string();
            if (EqualsNoCase(ext, ".xpc") || EqualsNoCase(name, "PMR.exe")) {
                if (matched)
                    *matched = d.string();
                return true;
            }
        }
    }
    return false;
}

std::string FindGameDataDir(const std::vector<std::string>& candidates)
{
    for (const std::string& c : candidates) {
        std::string m;
        if (IsGameDataDir(c, &m))
            return m;
    }
    return std::string();
}

SaveLayout SaveLayoutFor(const std::string& userData)
{
    const char* const kFolder = "Pac-Man World Rally";
    fs::path u = fs::path(userData);
    while (!u.empty() && !u.has_filename() && u.has_parent_path() && u != u.parent_path())
        u = u.parent_path();   // trailing separator(s)
    SaveLayout l;
    if (u.filename() == kFolder && u.has_parent_path())
        l.saveRoot = u.parent_path().string();
    else
        l.saveRoot = u.string();
    l.gameDir = JoinPath(l.saveRoot, kFolder);
    return l;
}

bool HasSaves(const std::string& dir)
{
    std::error_code ec;
    if (dir.empty() || !fs::is_directory(dir, ec))
        return false;
    if (fs::exists(fs::path(dir) / "Settings.ini", ec))
        return true;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::string ext = it->path().extension().string();
        for (char& c : ext)
            c = (char)std::tolower((unsigned char)c);
        if (ext == ".sav" && it->is_regular_file(ec))
            return true;
    }
    return false;
}

int MigrateSaves(const std::string& oldDir, const std::string& newDir)
{
    std::error_code ec;
    if (oldDir.empty() || newDir.empty() || HasSaves(newDir) || !HasSaves(oldDir))
        return 0;
    if (fs::equivalent(oldDir, newDir, ec))
        return 0;
    int copied = 0;
    for (fs::recursive_directory_iterator it(oldDir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        fs::path rel = fs::relative(it->path(), oldDir, e2);
        if (e2)
            continue;
        fs::path to = fs::path(newDir) / rel;
        if (it->is_directory(e2))
            fs::create_directories(to, e2);
        else if (it->is_regular_file(e2)) {
            fs::create_directories(to.parent_path(), e2);
            if (fs::copy_file(it->path(), to, fs::copy_options::skip_existing, e2) && !e2)
                copied++;
        }
    }
    return copied;
}

} }
