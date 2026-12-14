#include "import/Importer.h"
#include "common/Ini.h"
#include "content/Sha256.h"
#include "content/Texture.h"
#include "content/convert/Course.h"
#include "content/convert/Language.h"
#include "content/convert/Oracle.h"
#include "content/convert/Progression.h"
#include "import/MovieConvert.h"
#include "input/GlyphGen.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <map>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace import {

using content::ByteSource;
using content::Sha256;

// ---- paths ----------------------------------------------------------------------------------

std::string ImportPaths::GameDir() const { return (fs::path(userData) / "game").string(); }
std::string ImportPaths::ContentDir() const { return (fs::path(userData) / "content").string(); }
std::string ImportPaths::PacksDir() const { return (fs::path(ContentDir()) / "packs").string(); }
std::string ImportPaths::LocDir() const { return (fs::path(ContentDir()) / "loc").string(); }
std::string ImportPaths::FontsDir() const { return (fs::path(ContentDir()) / "fonts").string(); }
std::string ImportPaths::MovieDir() const { return (fs::path(ContentDir()) / "movie").string(); }
std::string ImportPaths::ManifestPath() const { return (fs::path(ContentDir()) / "manifest.ini").string(); }
std::string ImportPaths::GlyphsDir() const { return (fs::path(userData) / "glyphs").string(); }
std::string ImportPaths::PspKartPack() const
{
    return (fs::path(SourceDir(Platform::Psp)) / "PSP_GAME" / "USRDIR" / "Kart.xpp").string();
}

std::string ImportPaths::SourceDir(Platform p) const
{
    const char* n = p == Platform::Psp ? "psp" : "other";
    return (fs::path(ContentDir()) / "source" / n).string();
}

// ---- manifest -------------------------------------------------------------------------------

namespace {

const Platform kPlatforms[] = { Platform::Pc, Platform::Psp };

bool ParsePlatformKey(const std::string& k, Platform* out)
{
    for (Platform p : kPlatforms)
        if (EqualsNoCase(k, PlatformKey(p))) {
            *out = p;
            return true;
        }
    return false;
}

std::string NowUtc()
{
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

const KnownRelease* ReleaseById(const std::string& id)
{
    int n = 0;
    const KnownRelease* r = KnownReleases(&n);
    for (int i = 0; i < n; i++)
        if (id == r[i].id)
            return &r[i];
    return nullptr;
}

const KnownFile* KnownFileOf(const KnownRelease* rel, const std::string& path)
{
    if (!rel)
        return nullptr;
    for (int i = 0; i < rel->fileCount; i++)
        if (EqualsNoCase(rel->files[i].path, path))
            return &rel->files[i];
    return nullptr;
}

}

const Manifest::SourceRecord* Manifest::Source(Platform p) const
{
    for (const SourceRecord& s : sources)
        if (s.platform == p)
            return &s;
    return nullptr;
}

Manifest::SourceRecord& Manifest::SourceMut(Platform p)
{
    for (SourceRecord& s : sources)
        if (s.platform == p)
            return s;
    sources.push_back(SourceRecord());
    sources.back().platform = p;
    return sources.back();
}

void Manifest::SetNote(ContentItem i, const std::string& text)
{
    std::string key = ContentItemKey(i);
    for (auto& n : notes)
        if (n.first == key) {
            n.second = text;
            if (text.empty())
                notes.erase(notes.begin() + (&n - &notes[0]));
            return;
        }
    if (!text.empty())
        notes.push_back(std::make_pair(key, text));
}

std::string Manifest::Note(ContentItem i) const
{
    for (const auto& n : notes)
        if (n.first == ContentItemKey(i))
            return n.second;
    return std::string();
}

bool Manifest::Load(const std::string& path)
{
    Ini ini;
    if (!ini.Load(path))
        return false;
    *this = Manifest();
    format = ini.GetInt("Manifest", "Format", 0);
    importerVersion = ini.GetInt("Manifest", "Importer", 0);
    updated = ini.Get("Manifest", "Updated");
    if (format < 1)
        return false;
    content.Load(ini);
    for (const Ini::Section& s : ini.Sections()) {
        Platform p;
        if (s.name.compare(0, 7, "Source.") == 0 && ParsePlatformKey(s.name.substr(7), &p)) {
            SourceRecord& r = SourceMut(p);
            r.path = ini.Get(s.name, "Path");
            r.container = ini.Get(s.name, "Container");
            r.release = ini.Get(s.name, "Release");
            r.gameId = ini.Get(s.name, "GameId");
            r.verification = ini.Get(s.name, "Verification");
        }
    }
    for (const Ini::Section& s : ini.Sections()) {
        Platform p;
        if (s.name.compare(0, 6, "Files.") == 0 && ParsePlatformKey(s.name.substr(6), &p)) {
            SourceRecord& r = SourceMut(p);
            for (const Ini::Entry& e : s.entries) {
                if (e.key.empty())
                    continue;
                FileRecord f;
                f.path = e.key;
                char hash[80] = {};
                unsigned long long size = 0;
                if (std::sscanf(e.value.c_str(), "%llu %79s", &size, hash) >= 1) {
                    f.size = size;
                    f.sha256 = hash;
                    r.files.push_back(f);
                }
            }
        }
    }
    if (const Ini::Section* n = ini.FindSection("Notes"))
        for (const Ini::Entry& e : n->entries)
            if (!e.key.empty())
                notes.push_back(std::make_pair(e.key, e.value));
    return true;
}

bool Manifest::Save(const std::string& path) const
{
    Ini ini;
    ini.Parse("; Pac-Man World Rally (enhanced build): game content imported from the player's own copies.\n"
              "; Written by the setup screen; delete this file to run the setup again.\n");
    ini.SetInt("Manifest", "Format", format);
    ini.SetInt("Manifest", "Importer", importerVersion);
    ini.Set("Manifest", "Updated", updated);
    content.Save(ini);
    for (const SourceRecord& s : sources) {
        std::string sec = std::string("Source.") + PlatformKey(s.platform);
        ini.Set(sec, "Path", s.path);
        ini.Set(sec, "Container", s.container);
        ini.Set(sec, "Release", s.release);
        ini.Set(sec, "GameId", s.gameId);
        ini.Set(sec, "Verification", s.verification);
    }
    for (const SourceRecord& s : sources) {
        std::string sec = std::string("Files.") + PlatformKey(s.platform);
        for (const FileRecord& f : s.files)
            ini.Add(sec, f.path, std::to_string(f.size) + " " + f.sha256);
    }
    for (const auto& n : notes)
        ini.Set("Notes", n.first, n.second);
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    std::string tmp = path + ".tmp";
    if (!ini.Save(tmp))
        return false;
    fs::rename(tmp, path, ec);
    if (ec) {
        fs::remove(path, ec);
        fs::rename(tmp, path, ec);
    }
    return !ec;
}

// ---- converters -----------------------------------------------------------------------------

namespace {

// PSP languages (content/convert/Language.h): the text tables are kept as they
// are in content/loc/ and turned into English text -> translation tables (<code>.lang) there; the PSP
// font sheets (gShared.xpp, Intrface.xpp) with the PC packs of the same names give the converted
// font sheets in content/fonts/. Files that do not parse (a damaged or synthetic copy) give no table /
// sheet; the item stays ready (the game then shows English and the PC fonts).
bool ConvertLanguages(const ConvertJob& job, std::string* error)
{
    std::error_code ec;
    fs::create_directories(job.paths->LocDir(), ec);
    std::vector<std::string> loc, packs;
    for (const std::string& in : job.inputs) {
        std::string ext = fs::path(in).extension().string();
        for (char& c : ext)
            c = (char)std::tolower((unsigned char)c);
        if (ext == ".xpp") {
            packs.push_back(in);
            continue;
        }
        fs::path dst = fs::path(job.paths->LocDir()) / fs::path(in).filename();
        fs::copy_file(in, dst, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            if (error)
                *error = "cannot write " + dst.string();
            return false;
        }
        loc.push_back(in);
    }
    std::string err;
    content::ConvertLanguageFiles(loc, job.paths->LocDir(), &err);
    if (!err.empty()) {
        if (error)
            *error = err;
        return false;
    }
    if (!packs.empty()) {
        err.clear();
        content::FontConvertReport rep;
        fs::remove_all(job.paths->FontsDir(), ec);
        if (!content::ConvertFontSheets(packs, job.paths->GameDir(), job.paths->FontsDir(), &rep, &err) &&
            err.compare(0, 12, "cannot write") == 0) {
            if (error)
                *error = err;
            return false;
        }
    }
    return true;
}

// The PSP button art is used by the glyph generator (RebuildGlyphs): ready once the three
// textures decode.
bool CheckButtonArt(const ConvertJob& job, std::string* error)
{
    glyphgen::Sources src;
    std::string err;
    for (const std::string& in : job.inputs) {
        content::PackFile pack;
        content::Bytes raw;
        if (!content::ReadFileBytes(in, raw) || !pack.Parse(raw, content::DetectPackPlatform(in, raw), &err))
            continue;
        for (const content::PackFile::Entry& e : pack.entries)
            for (const content::TexDesc& t : pack.Textures(e)) {
                content::Image* dst = t.name == glyphgen::kTexPspCross ? &src.pspCross
                                    : t.name == glyphgen::kTexPspCircle ? &src.pspCircle
                                    : t.name == glyphgen::kTexPspTriangle ? &src.pspTriangle : nullptr;
                if (dst && !dst->w)
                    content::DecodeTexture(pack, e, t, *dst, nullptr);
            }
    }
    if (src.HasPsp())
        return true;
    if (error)
        *error = "the PSP button textures were not found in Kart.xpp";
    return false;
}

// PSP course packs (SS_L1, the 16 *_L2) -> PC packs in content/packs/ (content/convert/Course.h):
// textures, models and sounds from the player's PC packs where they hold the same ones, the rest
// decoded; the PSP's English text table resolves the localised strings. The result must pass the
// PC structure check (content/convert/Oracle.h) or the item fails.
bool ConvertCoursePack(const ConvertJob& job, std::string* error)
{
    std::string psp;
    for (const std::string& in : job.inputs)
        if (EqualsNoCase(fs::path(in).extension().string(), ".xpp")) {
            psp = in;
            break;
        }
    if (psp.empty()) {
        if (error)
            *error = "no PSP course pack stored";
        return false;
    }
    fs::path out = fs::path(job.paths->PacksDir()) / (fs::path(psp).stem().string() + ".xpc");
    fs::path loc = fs::path(job.paths->SourceDir(Platform::Psp)) / "PSP_GAME" / "USRDIR" / "LOC" / "PMR.eng";
    std::error_code ec;
    content::CourseReport rep;
    std::string err;
    if (!content::ConvertCourseFile(psp, out.string(), job.paths->GameDir(), fs::exists(loc, ec) ? loc.string() : std::string(), &rep, &err)) {
        if (error)
            *error = fs::path(psp).filename().string() + ": " + err;
        return false;
    }
    content::Bytes raw;
    content::PackFile pc;
    std::vector<std::string> problems;
    if (!content::ReadFileBytes(out.string(), raw) || !pc.Parse(raw, content::PackPlatform::PC, &err) || !content::CheckPcPack(pc, &problems)) {
        fs::remove(out, ec);
        if (error)
            *error = out.filename().string() + ": " + (problems.empty() ? err : problems[0]);
        return false;
    }
    return true;
}

// The PSP progression pack (mcp.xpp) -> content/packs/mcp.xpc (content/convert/Progression.h): the
// container conversion, then a check that it names only PC packs and Subterranean Speedway's. The
// game loads it in place of the PC's only when Subterranean Speedway is installed as well.
bool ConvertProgressionPack(const ConvertJob& job, std::string* error)
{
    std::string psp;
    for (const std::string& in : job.inputs)
        if (EqualsNoCase(fs::path(in).extension().string(), ".xpp")) {
            psp = in;
            break;
        }
    if (psp.empty()) {
        if (error)
            *error = "no PSP progression pack stored";
        return false;
    }
    std::error_code ec;
    fs::create_directories(job.paths->PacksDir(), ec);
    fs::path out = fs::path(job.paths->PacksDir()) / "mcp.xpc";
    std::string err;
    if (!content::ConvertProgressionFile(psp, out.string(), job.paths->GameDir(), &err)) {
        if (error)
            *error = "mcp.xpp: " + err;
        return false;
    }
    return true;
}

struct ConverterSlot
{
    ContentItem item;
    ConverterFn fn;
    const char* waitingFor;
    ConverterReadyFn ready;     // nullptr = always ready
};

ConverterSlot g_converters[] = {
    { ContentItem::SubterraneanSpeedway, &ConvertCoursePack, "", nullptr },
    { ContentItem::PspProgression, &ConvertProgressionPack, "", nullptr },
    { ContentItem::Clockbuster, &ConvertCoursePack, "", nullptr },
    // The player's own FFmpeg, found automatically (import/MovieConvert.h); never shipped or downloaded.
    { ContentItem::IntroMovie, &ConvertIntroMovie, "", &IntroMovieConverterReady },
    { ContentItem::PspLanguages, &ConvertLanguages, "", nullptr },
    { ContentItem::PspButtonArt, &CheckButtonArt, "", nullptr },
};

ConverterSlot* Slot(ContentItem i)
{
    for (ConverterSlot& s : g_converters)
        if (s.item == i)
            return &s;
    return nullptr;
}

}

ConverterFn FindConverter(ContentItem item, const char** waitingFor)
{
    ConverterSlot* s = Slot(item);
    if (waitingFor)
        *waitingFor = s ? s->waitingFor : "no converter";
    return s ? s->fn : nullptr;
}

ConverterFn SetConverter(ContentItem item, ConverterFn fn)
{
    ConverterSlot* s = Slot(item);
    if (!s)
        return nullptr;
    ConverterFn old = s->fn;
    s->fn = fn;
    return old;
}

ConverterReadyFn SetConverterReady(ContentItem item, ConverterReadyFn fn)
{
    ConverterSlot* s = Slot(item);
    if (!s)
        return nullptr;
    ConverterReadyFn old = s->ready;
    s->ready = fn;
    return old;
}

bool ConverterReady(ContentItem item, std::string* waitingFor)
{
    ConverterSlot* s = Slot(item);
    if (!s || !s->fn) {
        if (waitingFor)
            *waitingFor = s ? s->waitingFor : "no converter";
        return false;
    }
    return !s->ready || s->ready(waitingFor);
}

bool WaitsForMissingProgram(ContentItem item)
{
    ConverterSlot* s = Slot(item);
    return s && s->fn && s->ready && !s->ready(nullptr);
}

bool ReconvertPending(const ImportPaths& paths, Manifest& m, std::vector<std::string>* warnings, ImportObserver* observer,
                      const std::atomic<bool>* cancel)
{
    // Stored originals per (item, level); all of them come from the PSP copy.
    std::map<std::pair<int, int>, std::vector<std::string>> inputs;
    if (const Manifest::SourceRecord* s = m.Source(Platform::Psp)) {
        const KnownRelease* rel = ReleaseById(s->release);
        if (!rel)
            rel = FindRelease(Platform::Psp, s->gameId);
        for (const Manifest::FileRecord& f : s->files) {
            const KnownFile* kf = KnownFileOf(rel, f.path);
            if (!kf)
                continue;
            std::string full = (fs::path(paths.SourceDir(Platform::Psp)) / fs::path(f.path)).string();
            inputs[std::make_pair((int)kf->item, kf->level)].push_back(full);
        }
    }
    bool changed = false;
    std::string levelNote;
    for (auto& kv : inputs) {
        ContentItem item = (ContentItem)kv.first.first;
        int level = kv.first.second;
        ItemStatus st = level >= 0 ? m.content.ClockbusterLevelStatus(level) : m.content.Status(item);
        if (st == ItemStatus::Ready)
            continue;
        const char* waiting = "";
        ConverterFn fn = FindConverter(item, &waiting);
        ItemStatus next;
        std::string note;
        std::string why;
        if (!fn) {
            next = ItemStatus::PendingConverter;
            note = waiting;
        } else if (!ConverterReady(item, &why)) {
            next = ItemStatus::PendingConverter;   // a program it needs is missing: no warning
            note = why;
        } else {
            ConvertJob job{ &paths, item, level, kv.second, observer, cancel };
            if (level >= 0)   // the L1 + L2 shortcut also reads the player's PC L1 pack
                job.inputs.push_back(paths.GameDir());
            std::string err;
            if (fn(job, &err)) {
                next = ItemStatus::Ready;
            } else if (cancel && cancel->load()) {
                next = st;                        // cancelled: as it was, tried again next time
                note = level >= 0 ? std::string() : m.Note(item);
            } else {
                next = ItemStatus::Failed;
                note = "conversion failed: " + err;
                if (warnings)
                    warnings->push_back(std::string(ContentItemTitle(item)) + ": " + note);
            }
        }
        if (level >= 0) {
            if (next != st) {
                m.content.SetClockbusterLevel(level, next);
                changed = true;
            }
            if (!note.empty())
                levelNote = note;
            continue;
        }
        if (next != st) {
            m.content.SetStatus(item, next);
            changed = true;
        }
        if (m.Note(item) != note) {
            m.SetNote(item, note);
            changed = true;
        }
    }
    // The clockbuster note covers its levels: kept while none of them is ready.
    std::string cbNote = m.content.Has(ContentItem::Clockbuster) ? std::string() : levelNote.empty() ? m.Note(ContentItem::Clockbuster) : levelNote;
    if (m.Note(ContentItem::Clockbuster) != cbNote) {
        m.SetNote(ContentItem::Clockbuster, cbNote);
        changed = true;
    }
    return changed;
}

// ---- import ---------------------------------------------------------------------------------

namespace {

struct Progress
{
    ImportObserver* obs;
    const std::atomic<bool>* cancel;
    uint64_t done = 0, total = 0;
    bool Cancelled() const { return cancel && cancel->load(); }
    void Report(const std::string& file)
    {
        if (obs)
            obs->OnProgress(done, total, file);
    }
};

// Copies (dst non-empty) or only hashes a source, polling cancel between 1 MB chunks.
bool CopyHashed(ByteSource& src, const std::string& dst, std::string* hash, Progress& pr, const std::string& label, std::string* error)
{
    std::FILE* out = nullptr;
    if (!dst.empty()) {
        std::error_code ec;
        fs::create_directories(fs::path(dst).parent_path(), ec);
        out = std::fopen(dst.c_str(), "wb");
        if (!out) {
            *error = "cannot write " + dst;
            return false;
        }
    }
    Sha256 h;
    std::vector<uint8_t> buf(1u << 20);
    uint64_t size = src.Size(), off = 0;
    bool ok = true;
    while (off < size) {
        if (pr.Cancelled()) {
            ok = false;
            break;
        }
        size_t n = (size_t)std::min<uint64_t>(buf.size(), size - off);
        if (!src.Read(off, buf.data(), n)) {
            *error = "read error in " + label;
            ok = false;
            break;
        }
        h.Update(buf.data(), n);
        if (out && std::fwrite(buf.data(), 1, n, out) != n) {
            *error = "write error (is the disk full?)";
            ok = false;
            break;
        }
        off += n;
        pr.done += n;
        pr.Report(label);
    }
    if (out && std::fclose(out) != 0 && ok) {
        *error = "write error (is the disk full?)";
        ok = false;
    }
    *hash = h.FinalHex();
    return ok;
}

bool ReplaceDir(const std::string& partial, const std::string& final, std::string* error)
{
    std::error_code ec;
    fs::remove_all(final, ec);
    fs::rename(partial, final, ec);
    if (ec) {
        *error = "cannot move the imported files into place (" + ec.message() + ")";
        return false;
    }
    return true;
}

std::string JoinNames(const std::vector<std::string>& v, size_t max)
{
    std::string s;
    for (size_t i = 0; i < v.size() && i < max; i++)
        s += (i ? ", " : "") + v[i];
    if (v.size() > max)
        s += ", ...";
    return s;
}

// Imports one source into `dir` (renamed from dir.partial). Returns false on error / cancel.
bool ImportSource(const ImportPaths& paths, const SourceReport& src, Manifest& m, Progress& pr, ImportResult& res)
{
    const bool pc = src.platform == Platform::Pc;
    const std::string dir = pc ? paths.GameDir() : paths.SourceDir(src.platform);
    const std::string partial = dir + ".partial";
    std::error_code ec;
    fs::remove_all(partial, ec);
    fs::create_directories(partial, ec);
    if (ec) {
        res.error = "cannot create " + partial;
        return false;
    }

    std::vector<size_t> want;
    std::map<size_t, const KnownFile*> known;
    for (int i = 0; i < src.release->fileCount; i++) {
        const KnownFile& f = src.release->files[i];
        int idx = src.EntryFor(f);
        if (idx < 0)
            continue;
        want.push_back((size_t)idx);
        known[(size_t)idx] = &f;
    }
    Manifest::SourceRecord rec;
    rec.platform = src.platform;
    rec.path = src.path;
    rec.container = src.container;
    rec.release = src.release->id;
    rec.gameId = src.gameId;
    std::vector<std::string> differ;
    bool exeOk = true, exeSeen = false, anyHash = false;
    std::string err;
    bool ok = src.files->Read(want, [&](size_t idx, ByteSource& data) {
        const KnownFile& f = *known[idx];
        bool copy = f.role == KnownFile::Role::Copy;
        std::string hash;
        if (pr.obs)
            pr.obs->OnStage(std::string(copy ? "Copying " : "Checking ") + f.path);
        if (!CopyHashed(data, copy ? (fs::path(partial) / fs::path(f.path)).string() : std::string(), &hash, pr, f.path, &err))
            return false;
        bool match = !*f.sha256 || hash == f.sha256;
        anyHash |= *f.sha256 != 0;
        if (f.role == KnownFile::Role::Identify) {
            exeSeen = true;
            exeOk = hash == kRetailPmrExeSha256;
        } else if (!match) {
            differ.push_back(f.path);
        }
        if (copy)
            rec.files.push_back(Manifest::FileRecord{ f.path, data.Size(), hash });
        return true;
    }, &err);
    if (!ok || pr.Cancelled()) {
        fs::remove_all(partial, ec);
        if (pr.Cancelled())
            res.cancelled = true;
        else
            res.error = std::string(PlatformName(src.platform)) + " import failed: " + (err.empty() ? "read error" : err);
        return false;
    }
    if (!ReplaceDir(partial, dir, &res.error)) {
        fs::remove_all(partial, ec);
        return false;
    }
    if (!differ.empty())
        res.warnings.push_back(std::string(PlatformName(src.platform)) + ": " + std::to_string(differ.size()) +
                               " file(s) differ from the known retail version (" + JoinNames(differ, 3) + "); imported anyway.");
    if (pc && exeSeen && !exeOk)
        res.warnings.push_back("PMR.exe is not the 2006 retail version; the game data was imported anyway.");
    rec.verification = !differ.empty() ? "unverified" : anyHash && src.exactRelease ? "verified" : "size-only";
    m.SourceMut(src.platform) = rec;

    if (pc) {
        m.content.SetPcBase(ItemStatus::Ready);
        return true;
    }
    // PSP items: originals stored; ReconvertPending turns them into content where it can.
    for (const Manifest::FileRecord& f : rec.files) {
        const KnownFile* kf = KnownFileOf(src.release, f.path);
        if (!kf)
            continue;
        if (kf->level >= 0) {
            if (m.content.ClockbusterLevelStatus(kf->level) != ItemStatus::Ready)
                m.content.SetClockbusterLevel(kf->level, ItemStatus::PendingConverter);
        } else if (m.content.Status(kf->item) != ItemStatus::Ready) {
            m.content.SetStatus(kf->item, ItemStatus::PendingConverter);
        }
    }
    return true;
}

}

ImportResult RunImport(const ImportPaths& paths, const std::vector<SourceReport>& sources, ImportObserver* obs, const std::atomic<bool>* cancel)
{
    ImportResult res;
    Manifest m;
    if (!m.Load(paths.ManifestPath()))
        m = Manifest();

    // One source per platform (the last one given wins), PC first.
    std::vector<const SourceReport*> list;
    for (const SourceReport& s : sources) {
        if (!s.Usable() || !s.release) {
            res.error = s.path + ": " + (s.error.empty() ? "not usable" : s.error);
            return res;
        }
        for (auto it = list.begin(); it != list.end(); ++it)
            if ((*it)->platform == s.platform) {
                list.erase(it);
                break;
            }
        list.push_back(&s);
    }
    std::stable_sort(list.begin(), list.end(), [](const SourceReport* a, const SourceReport* b) {
        return (a->platform == Platform::Pc) > (b->platform == Platform::Pc);
    });
    bool havePc = !list.empty() && list.front()->platform == Platform::Pc;
    if (!havePc && !m.content.Has(ContentItem::PcBase)) {
        res.error = "The PC game data is needed first: add your PC install folder, disc or disc image.";
        return res;
    }

    Progress pr{ obs, cancel };
    uint64_t converted = 0;   // the converted course packs: about 3.5 times their PSP size (RGBA, PCM, floats)
    for (const SourceReport* s : list)
        for (int i = 0; i < s->release->fileCount; i++) {
            int idx = s->EntryFor(s->release->files[i]);
            if (idx < 0)
                continue;
            uint64_t size = s->files->Entries()[(size_t)idx].size;
            pr.total += size;
            ContentItem item = s->release->files[i].item;
            if (item == ContentItem::SubterraneanSpeedway || item == ContentItem::Clockbuster)
                converted += size * 4;
        }
    std::error_code ec;
    fs::create_directories(paths.ContentDir(), ec);
    if (ec) {
        res.error = "cannot create the data folder " + paths.ContentDir();
        return res;
    }
    fs::space_info sp = fs::space(paths.userData, ec);
    if (!ec && sp.available < pr.total + converted + (64u << 20)) {
        res.error = "Not enough free disk space: " + std::to_string(((pr.total + converted) >> 20) + 64) + " MB are needed in " + paths.userData + ".";
        return res;
    }

    for (const SourceReport* s : list)
        if (!ImportSource(paths, *s, m, pr, res)) {
            res.manifest = m;
            return res;
        }
    if (obs)
        obs->OnStage("Converting");
    ReconvertPending(paths, m, &res.warnings, obs, cancel);
    if (obs)
        obs->OnStage("Building button glyphs");
    std::string glyphError;
    if (!RebuildGlyphs(paths, m, &glyphError))
        res.warnings.push_back("Button glyphs: " + glyphError + " (button names are shown as text).");
    m.format = kManifestFormat;
    m.importerVersion = kImporterVersion;
    m.updated = NowUtc();
    if (!m.Save(paths.ManifestPath())) {
        res.error = "cannot write " + paths.ManifestPath();
        return res;
    }
    res.ok = true;
    res.manifest = m;
    return res;
}

// ---- button glyphs ---------------------------------------------------------------------------

bool RebuildGlyphs(const ImportPaths& paths, const Manifest& m, std::string* error, int* count)
{
    if (!m.content.Has(ContentItem::PcBase)) {
        if (error)
            *error = "no PC game data";
        return false;
    }
    std::string psp = m.content.Has(ContentItem::PspButtonArt) ? paths.PspKartPack() : std::string();
    glyphgen::GenerateReport rep;
    if (!glyphgen::GenerateGlyphFolder(paths.GameDir(), psp, paths.GlyphsDir(), &rep, error))
        return false;
    if (count)
        *count = rep.glyphs;
    return true;
}

// ---- first launch -----------------------------------------------------------------------------

LaunchDecision DecideLaunch(const ImportPaths& paths, bool forceSetup)
{
    LaunchDecision d;
    if (!d.manifest.Load(paths.ManifestPath())) {
        d.manifest = Manifest();
        d.reason = "first-launch";
        return d;
    }
    if (forceSetup) {
        d.reason = "manage";
        return d;
    }
    if (!d.manifest.content.Has(ContentItem::PcBase)) {
        d.reason = "no-pc-data";
        return d;
    }
    const Manifest::SourceRecord* pc = d.manifest.Source(Platform::Pc);
    if (!pc || pc->files.empty()) {
        d.reason = "no-pc-data";
        return d;
    }
    for (const Manifest::FileRecord& f : pc->files) {
        std::error_code ec;
        fs::path p = fs::path(paths.GameDir()) / fs::path(f.path);
        if (!fs::exists(p, ec) || fs::file_size(p, ec) != f.size) {
            d.reason = "pc-data-damaged:" + f.path;
            return d;
        }
    }
    d.action = LaunchAction::Game;
    return d;
}

} } }
