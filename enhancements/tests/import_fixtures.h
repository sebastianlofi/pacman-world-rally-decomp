// Synthetic game copies for the importer / setup tests: the known file NAMES with a few bytes of
// generated content each (never game data), as folders, zips, ISO 9660 images and raw .bin.
#pragma once

#include "content/Bytes.h"
#include "import/KnownReleases.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace fixtures {

namespace fs = std::filesystem;
using pmr::enh::content::Bytes;

inline std::vector<std::string>& CreatedDirs()
{
    static std::vector<std::string> dirs;
    return dirs;
}

inline std::string TempDir(const std::string& name)
{
    fs::path p = fs::temp_directory_path() / ("pmr_enh_test_" + name);
    std::error_code ec;
    fs::remove_all(p, ec);
    fs::create_directories(p, ec);
    CreatedDirs().push_back(p.string());
    return p.string();
}

// Removes every folder TempDir made (call at the end of a test program).
inline void CleanUp()
{
    std::error_code ec;
    for (const std::string& d : CreatedDirs())
        fs::remove_all(d, ec);
    CreatedDirs().clear();
}

inline Bytes Content(const std::string& name)
{
    std::string s = "synthetic test file " + name + "\n";
    return Bytes(s.begin(), s.end());
}

inline void WriteFile(const fs::path& p, const Bytes& b)
{
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::FILE* f = std::fopen(p.string().c_str(), "wb");
    if (f) {
        if (!b.empty())
            std::fwrite(b.data(), 1, b.size(), f);
        std::fclose(f);
    }
}

// path -> bytes of a release's files (optionally skipping one, optionally with a prefix).
inline std::map<std::string, Bytes> ReleaseFiles(pmr::enh::import::Platform p, const std::string& prefix = "", const char* skip = nullptr)
{
    using namespace pmr::enh::import;
    std::map<std::string, Bytes> out;
    int n = 0;
    const KnownRelease* r = KnownReleases(&n);
    for (int i = 0; i < n; i++) {
        if (r[i].platform != p)
            continue;
        for (int k = 0; k < r[i].fileCount; k++)
            if (!skip || std::strcmp(skip, r[i].files[k].path))
                out[prefix + r[i].files[k].path] = Content(r[i].files[k].path);
        break;
    }
    return out;
}

inline void WriteTree(const std::string& root, const std::map<std::string, Bytes>& files)
{
    for (const auto& kv : files)
        WriteFile(fs::path(root) / fs::path(kv.first), kv.second);
}

inline void Put16(Bytes& b, size_t o, uint16_t v) { b[o] = (uint8_t)v; b[o + 1] = (uint8_t)(v >> 8); }
inline void Put32(Bytes& b, size_t o, uint32_t v) { for (int i = 0; i < 4; i++) b[o + i] = (uint8_t)(v >> (8 * i)); }

// Stored-only .zip.
inline Bytes MakeZip(const std::map<std::string, Bytes>& files)
{
    Bytes out, cd;
    uint16_t count = 0;
    for (const auto& kv : files) {
        uint32_t crc = pmr::enh::content::Crc32(kv.second.data(), kv.second.size());
        size_t lo = out.size();
        Bytes lh(30, 0);
        Put32(lh, 0, 0x04034b50); Put16(lh, 4, 20); Put32(lh, 14, crc);
        Put32(lh, 18, (uint32_t)kv.second.size()); Put32(lh, 22, (uint32_t)kv.second.size()); Put16(lh, 26, (uint16_t)kv.first.size());
        out.insert(out.end(), lh.begin(), lh.end());
        out.insert(out.end(), kv.first.begin(), kv.first.end());
        out.insert(out.end(), kv.second.begin(), kv.second.end());
        Bytes ch(46, 0);
        Put32(ch, 0, 0x02014b50); Put16(ch, 4, 20); Put16(ch, 6, 20); Put32(ch, 16, crc);
        Put32(ch, 20, (uint32_t)kv.second.size()); Put32(ch, 24, (uint32_t)kv.second.size()); Put16(ch, 28, (uint16_t)kv.first.size());
        Put32(ch, 42, (uint32_t)lo);
        cd.insert(cd.end(), ch.begin(), ch.end());
        cd.insert(cd.end(), kv.first.begin(), kv.first.end());
        count++;
    }
    size_t cdOff = out.size();
    out.insert(out.end(), cd.begin(), cd.end());
    Bytes e(22, 0);
    Put32(e, 0, 0x06054b50); Put16(e, 8, count); Put16(e, 10, count); Put32(e, 12, (uint32_t)cd.size()); Put32(e, 16, (uint32_t)cdOff);
    out.insert(out.end(), e.begin(), e.end());
    return out;
}

// ISO 9660 with nested directories (one sector per directory, enough for these small sets).
inline Bytes MakeIso(const std::map<std::string, Bytes>& files, const char* systemId = "WIN32")
{
    struct Dir { std::vector<std::string> subdirs; std::vector<std::string> files; uint32_t lba = 0; std::string parent; };
    std::map<std::string, Dir> dirs;
    dirs[""] = Dir();
    for (const auto& kv : files) {
        std::string path = kv.first, cur;
        size_t pos;
        while ((pos = path.find('/', cur.empty() ? 0 : cur.size() + 1)) != std::string::npos) {
            std::string next = path.substr(0, pos);
            if (!dirs.count(next)) {
                dirs[next] = Dir();
                dirs[next].parent = cur;
                dirs[cur].subdirs.push_back(next);
            }
            cur = next;
        }
        dirs[cur].files.push_back(kv.first);
    }
    uint32_t next = 18;
    for (auto& d : dirs)
        d.second.lba = next++;
    std::map<std::string, uint32_t> fileLba;
    for (const auto& kv : files) {
        fileLba[kv.first] = next;
        next += kv.second.empty() ? 1 : (uint32_t)((kv.second.size() + 2047) / 2048);
    }
    Bytes img((size_t)next * 2048, 0);
    auto rec = [](Bytes& out, uint32_t lba, uint32_t size, uint8_t flags, const std::string& name) {
        size_t len = 33 + name.size();
        len += len & 1;
        size_t p = out.size();
        out.resize(p + len, 0);
        out[p] = (uint8_t)len;
        for (int i = 0; i < 4; i++) {
            out[p + 2 + i] = (uint8_t)(lba >> (8 * i));
            out[p + 9 - i] = (uint8_t)(lba >> (8 * i));
            out[p + 10 + i] = (uint8_t)(size >> (8 * i));
            out[p + 17 - i] = (uint8_t)(size >> (8 * i));
        }
        out[p + 25] = flags;
        out[p + 32] = (uint8_t)name.size();
        std::memcpy(&out[p + 33], name.data(), name.size());
    };
    uint8_t* pvd = &img[16 * 2048];
    pvd[0] = 1;
    std::memcpy(pvd + 1, "CD001", 5);
    pvd[6] = 1;
    std::memset(pvd + 8, ' ', 64);
    std::memcpy(pvd + 8, systemId, std::strlen(systemId));
    std::memcpy(pvd + 40, "PMRTEST", 7);
    Bytes root;
    rec(root, dirs[""].lba, 2048, 2, std::string(1, '\0'));
    std::memcpy(pvd + 156, root.data(), 34);
    img[17 * 2048] = 255;
    std::memcpy(&img[17 * 2048 + 1], "CD001", 5);
    for (auto& d : dirs) {
        Bytes out;
        rec(out, d.second.lba, 2048, 2, std::string(1, '\0'));
        rec(out, dirs[d.second.parent].lba, 2048, 2, std::string(1, '\1'));
        for (const std::string& s : d.second.subdirs)
            rec(out, dirs[s].lba, 2048, 2, s.substr(s.rfind('/') == std::string::npos ? 0 : s.rfind('/') + 1));
        for (const std::string& f : d.second.files) {
            std::string name = f.substr(f.rfind('/') == std::string::npos ? 0 : f.rfind('/') + 1) + ";1";
            rec(out, fileLba[f], (uint32_t)files.at(f).size(), 0, name);
        }
        std::memcpy(&img[(size_t)d.second.lba * 2048], out.data(), out.size() < 2048 ? out.size() : 2048);
    }
    for (const auto& kv : files)
        if (!kv.second.empty())
            std::memcpy(&img[(size_t)fileLba[kv.first] * 2048], kv.second.data(), kv.second.size());
    return img;
}

// 2048-byte ISO sectors -> raw 2352-byte Mode 1 sectors (sync + header; EDC / ECC left zero).
inline Bytes MakeBin(const Bytes& iso)
{
    size_t sectors = iso.size() / 2048;
    Bytes out(sectors * 2352, 0);
    for (size_t s = 0; s < sectors; s++) {
        uint8_t* p = &out[s * 2352];
        std::memset(p + 1, 0xFF, 10);
        p[15] = 1;
        std::memcpy(p + 16, &iso[s * 2048], 2048);
    }
    return out;
}

} // namespace fixtures
