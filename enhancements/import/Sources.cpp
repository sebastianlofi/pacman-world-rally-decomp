#include "import/Sources.h"
#include "common/Ini.h"
#include "content/CdImage.h"
#include "content/DiscImage.h"
#include "content/SevenZip.h"
#include "content/Zip.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <system_error>

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace import {

using namespace pmr::enh::content;

namespace {

std::string Lower(std::string s)
{
    for (char& c : s)
        c = (char)std::tolower((unsigned char)c);
    return s;
}

bool EndsWithPath(const std::string& full, const std::string& tail)
{
    // `full` ends with `tail` at a path boundary, case-insensitive.
    if (full.size() < tail.size())
        return false;
    std::string a = Lower(full.substr(full.size() - tail.size())), b = Lower(tail);
    if (a != b)
        return false;
    return full.size() == tail.size() || full[full.size() - tail.size() - 1] == '/';
}

std::string Ext(const std::string& path)
{
    return Lower(fs::path(path).extension().string());
}

bool IsImageName(const std::string& name)
{
    std::string e = Ext(name);
    return e == ".iso" || e == ".bin" || e == ".img" || e == ".cso" || e == ".ciso" || e == ".gcm";
}

// ---- file sets ------------------------------------------------------------------------------

class FolderSet : public FileSet
{
public:
    bool Open(const std::string& dir, std::string* error)
    {
        m_root = dir;
        std::error_code ec;
        fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
        if (ec) {
            if (error)
                *error = "cannot read the folder";
            return false;
        }
        for (; it != end; it.increment(ec)) {
            if (ec)
                break;
            if (it.depth() > 8) {
                it.disable_recursion_pending();
                continue;
            }
            if (m_entries.size() > 100000)
                break;
            if (!it->is_regular_file(ec))
                continue;
            Entry e;
            e.path = fs::relative(it->path(), dir, ec).generic_string();
            e.size = it->file_size(ec);
            m_entries.push_back(e);
        }
        return true;
    }
    bool Read(const std::vector<size_t>& want, const std::function<bool(size_t, ByteSource&)>& sink, std::string* error) override
    {
        for (size_t i : want) {
            FileSource f;
            if (!f.Open((fs::path(m_root) / fs::path(m_entries[i].path)).string())) {
                if (error)
                    *error = "cannot open " + m_entries[i].path;
                return false;
            }
            if (!sink(i, f))
                return false;
        }
        return true;
    }
    std::string Describe() const override { return "folder"; }
private:
    std::string m_root;
};

class DiscSet : public FileSet
{
public:
    explicit DiscSet(std::unique_ptr<Disc> d) : m_disc(std::move(d))
    {
        for (const DiscFile& f : m_disc->files)
            m_entries.push_back(Entry{ f.path, f.size });
    }
    bool Read(const std::vector<size_t>& want, const std::function<bool(size_t, ByteSource&)>& sink, std::string* error) override
    {
        std::vector<size_t> order(want);
        std::sort(order.begin(), order.end(), [this](size_t a, size_t b) { return m_disc->files[a].offset < m_disc->files[b].offset; });
        for (size_t i : order) {
            SubSource s(m_disc->image, m_disc->files[i].offset, m_disc->files[i].size);
            if (!sink(i, s))
                return false;
        }
        (void)error;
        return true;
    }
    std::string Describe() const override { return m_disc->container; }
    const Disc& GetDisc() const { return *m_disc; }
private:
    std::unique_ptr<Disc> m_disc;
};

class ZipSet : public FileSet
{
public:
    explicit ZipSet(std::shared_ptr<ZipArchive> z) : m_zip(std::move(z))
    {
        for (const ZipArchive::File& f : m_zip->Files())
            if (!f.isDir) {
                m_entries.push_back(Entry{ f.name, f.size });
                m_index.push_back(&f - &m_zip->Files()[0]);
            }
    }
    bool Read(const std::vector<size_t>& want, const std::function<bool(size_t, ByteSource&)>& sink, std::string* error) override
    {
        std::vector<size_t> order(want);
        std::sort(order.begin(), order.end(), [this](size_t a, size_t b) {
            return m_zip->Files()[m_index[a]].localOffset < m_zip->Files()[m_index[b]].localOffset;
        });
        for (size_t i : order) {
            std::shared_ptr<ByteSource> s = m_zip->OpenFile(m_index[i]);
            if (!s) {
                if (error)
                    *error = m_entries[i].path + ": " + m_zip->Error();
                return false;
            }
            if (!sink(i, *s))
                return false;
        }
        return true;
    }
    std::string Describe() const override { return "zip"; }
private:
    std::shared_ptr<ZipArchive> m_zip;
    std::vector<size_t> m_index;
};

class SevenZipSet : public FileSet
{
public:
    explicit SevenZipSet(std::shared_ptr<SevenZipArchive> a) : m_arc(std::move(a))
    {
        const auto& files = m_arc->Files();
        for (size_t i = 0; i < files.size(); i++)
            if (!files[i].isDir) {
                m_entries.push_back(Entry{ files[i].name, files[i].size });
                m_index.push_back(i);
            }
    }
    bool Read(const std::vector<size_t>& want, const std::function<bool(size_t, ByteSource&)>& sink, std::string* error) override
    {
        const auto& files = m_arc->Files();
        std::map<int, std::vector<size_t>> byFolder;
        for (size_t i : want) {
            const auto& f = files[m_index[i]];
            if (!f.hasStream) {
                MemorySource empty;
                if (!sink(i, empty))
                    return false;
                continue;
            }
            byFolder[f.folder].push_back(i);
        }
        for (auto& kv : byFolder) {
            std::vector<size_t>& list = kv.second;
            std::sort(list.begin(), list.end(), [&](size_t a, size_t b) { return files[m_index[a]].offsetInFolder < files[m_index[b]].offsetInFolder; });
            std::unique_ptr<SeqReader> r = m_arc->OpenFolder(kv.first);
            if (!r) {
                if (error)
                    *error = "7z: " + m_arc->Error();
                return false;
            }
            uint64_t pos = 0;
            for (size_t i : list) {
                const auto& f = files[m_index[i]];
                if (f.offsetInFolder < pos || !SkipBytes(*r, f.offsetInFolder - pos)) {
                    if (error)
                        *error = "7z: decode error";
                    return false;
                }
                Bytes data((size_t)f.size);
                size_t got = 0;
                while (got < data.size()) {
                    size_t n = r->Read(data.data() + got, data.size() - got);
                    if (!n)
                        break;
                    got += n;
                }
                if (got != data.size()) {
                    if (error)
                        *error = "7z: decode error in " + f.name;
                    return false;
                }
                pos = f.offsetInFolder + f.size;
                MemorySource m(std::move(data));
                if (!sink(i, m))
                    return false;
            }
        }
        return true;
    }
    std::string Describe() const override { return "7z"; }
private:
    std::shared_ptr<SevenZipArchive> m_arc;
    std::vector<size_t> m_index;
};

// ---- installers -----------------------------------------------------------------------------

// Recognises installer packages whose files are compressed (not readable without the installer).
std::string InstallerKind(const std::string& path)
{
    std::string e = Ext(path);
    if (e == ".msi")
        return "Windows Installer package";
    if (e == ".cab" || e == ".hdr")
        return "installer cabinet";
    if (e != ".exe")
        return std::string();
    FileSource f;
    if (!f.Open(path))
        return std::string();
    Bytes head;
    uint64_t n = std::min<uint64_t>(f.Size(), 4u << 20);
    if (!f.ReadRange(0, n, head) || head.size() < 2 || head[0] != 'M' || head[1] != 'Z')
        return std::string();
    std::string s(head.begin(), head.end());
    if (s.find("Inno Setup") != std::string::npos)
        return "Inno Setup installer";
    if (s.find("NullsoftInst") != std::string::npos)
        return "NSIS installer";
    if (s.find("InstallShield") != std::string::npos)
        return "InstallShield installer";
    return "program";
}

bool FolderLooksLikeInstaller(const FileSet& set)
{
    bool cab = false, setup = false;
    for (const FileSet::Entry& e : set.Entries()) {
        std::string n = Lower(fs::path(e.path).filename().string());
        if (Ext(n) == ".cab" || Ext(n) == ".msi" || n == "data1.hdr")
            cab = true;
        if (n == "setup.exe" || Ext(n) == ".msi")
            setup = true;
    }
    return cab && setup;
}

std::string Plural(size_t n, const char* one, const char* many)
{
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

SourceReport Fail(const std::string& path, const std::string& msg, SourceForm form = SourceForm::Folder)
{
    SourceReport r;
    r.path = path;
    r.form = form;
    r.error = msg;
    r.summary = msg;
    return r;
}

// A GameCube or PS2 copy of the game in a folder or archive (the disc itself is told by its kind):
// the console packs (.xgc / .xps) or the console intro movies.
bool LooksLikeUnsupportedConsole(const FileSet& set)
{
    for (const FileSet::Entry& e : set.Entries()) {
        std::string x = Ext(e.path);
        if (x == ".xgc" || x == ".xps" || EndsWithPath(e.path, "movies/NGC/Intro.thp") || EndsWithPath(e.path, "PMR/STREAMS/INTRO.PSS"))
            return true;
    }
    return false;
}

SourceReport FromDisc(std::unique_ptr<Disc> d, const std::string& path, const std::string& containerPrefix)
{
    if (d->kind == DiscKind::Ps2 || d->kind == DiscKind::GameCube)
        return Fail(path, kUnsupportedConsoleMessage, containerPrefix.empty() ? SourceForm::DiscImage : SourceForm::Archive);
    std::string id = d->gameId;
    std::string container = containerPrefix + d->container;
    auto set = std::make_shared<DiscSet>(std::move(d));
    SourceReport r = IdentifySet(set, path, containerPrefix.empty() ? SourceForm::DiscImage : SourceForm::Archive, id);
    r.container = container;
    return r;
}

SourceReport FromImageSource(std::shared_ptr<ByteSource> src, const std::string& name, const std::string& path, const std::string& prefix)
{
    std::string raw;
    std::shared_ptr<ByteSource> img = UnwrapRawCd(src, &raw);
    std::string err;
    std::unique_ptr<Disc> d = OpenDiscSource(img, raw.empty() ? name : "image.iso", &err);
    if (!d)
        return Fail(path, "Not a disc image this setup can read (" + err + ").", SourceForm::DiscImage);
    if (!raw.empty())
        d->container = "bin";
    return FromDisc(std::move(d), path, prefix);
}

}

const char* const kUnsupportedConsoleMessage =
    "GameCube and PS2 copies aren't supported; add your PC copy, and optionally a PSP copy for the extras.";

// ---- FileSet --------------------------------------------------------------------------------

int FileSet::Find(const std::string& path) const
{
    for (size_t i = 0; i < m_entries.size(); i++)
        if (EqualsNoCase(m_entries[i].path, path))
            return (int)i;
    return -1;
}

std::shared_ptr<FileSet> OpenFolderSet(const std::string& dir, std::string* error)
{
    auto s = std::make_shared<FolderSet>();
    if (!s->Open(dir, error))
        return nullptr;
    return s;
}

const char* SourceFormName(SourceForm f)
{
    switch (f) {
    case SourceForm::Folder: return "folder";
    case SourceForm::DiscImage: return "disc image";
    case SourceForm::Archive: return "archive";
    case SourceForm::Installer: return "installer";
    }
    return "";
}

int SourceReport::EntryFor(const KnownFile& f) const
{
    return files ? files->Find(root + f.path) : -1;
}

std::vector<ContentItem> UnlocksFor(Platform p)
{
    switch (p) {
    case Platform::Pc:
        return { ContentItem::PcBase, ContentItem::Mappy, ContentItem::MrDriller, ContentItem::BattleArenas, ContentItem::LetterHunt,
                 ContentItem::ChallengesMenu };
    case Platform::Psp:
        return { ContentItem::SubterraneanSpeedway, ContentItem::PspProgression, ContentItem::Clockbuster, ContentItem::PspLanguages,
                 ContentItem::IntroMovie, ContentItem::PspButtonArt };
    default:
        return {};
    }
}

SourceReport IdentifySet(std::shared_ptr<FileSet> set, const std::string& path, SourceForm form, const std::string& gameId)
{
    SourceReport r;
    r.path = path;
    r.form = form;
    r.gameId = gameId;
    r.container = set->Describe();
    r.files = set;

    // Find the anchor of each known release; the shallowest match wins (PC first).
    int count = 0;
    const KnownRelease* rel = KnownReleases(&count);
    Platform found = Platform::Unknown;
    for (int k = 0; k < count && found == Platform::Unknown; k++) {
        size_t bestDepth = (size_t)-1;
        for (const FileSet::Entry& e : set->Entries()) {
            if (!EndsWithPath(e.path, rel[k].anchor))
                continue;
            std::string root = e.path.substr(0, e.path.size() - std::string(rel[k].anchor).size());
            size_t depth = (size_t)std::count(root.begin(), root.end(), '/');
            if (depth < bestDepth) {
                bestDepth = depth;
                r.root = root;
                found = rel[k].platform;
            }
        }
    }
    if (found == Platform::Unknown) {
        if (LooksLikeUnsupportedConsole(*set))
            return Fail(path, kUnsupportedConsoleMessage, form);
        if (FolderLooksLikeInstaller(*set))
            return Fail(path, "This is an installer whose files are compressed. Install the game with it first, then choose the "
                              "installed game folder.", SourceForm::Installer);
        if (!gameId.empty())
            return Fail(path, "This disc (" + gameId + ") does not hold Pac-Man World Rally files this setup knows.", form);
        if (form != SourceForm::Folder)
            return Fail(path, "This is not a copy of Pac-Man World Rally this setup can use (the PC version, or the PSP version for the extras).", form);
        return Fail(path, "No Pac-Man World Rally files were found here.", form);
    }
    r.platform = found;
    r.release = FindRelease(found, gameId, &r.exactRelease);

    size_t present = 0;
    for (int i = 0; i < r.release->fileCount; i++) {
        const KnownFile& f = r.release->files[i];
        int idx = r.EntryFor(f);
        if (idx < 0) {
            if (f.role == KnownFile::Role::Copy)
                r.missing.push_back(f.path);
            continue;
        }
        if (f.role == KnownFile::Role::Copy)
            present++;
        if (f.size && set->Entries()[(size_t)idx].size != f.size)
            r.sizeDiffers.push_back(f.path);
    }
    if (found == Platform::Pc) {
        r.complete = r.missing.empty();
        r.unlocks = UnlocksFor(found);
    } else {
        // Console sources are optional extras: whatever is there is used.
        r.complete = present > 0;
        std::vector<ContentItem> items;
        for (int i = 0; i < r.release->fileCount; i++) {
            const KnownFile& f = r.release->files[i];
            if (f.role == KnownFile::Role::Copy && r.EntryFor(f) >= 0 && std::find(items.begin(), items.end(), f.item) == items.end())
                items.push_back(f.item);
        }
        for (ContentItem i : UnlocksFor(found))
            if (std::find(items.begin(), items.end(), i) != items.end())
                r.unlocks.push_back(i);
    }
    if (!r.sizeDiffers.empty())
        r.verification = Verification::SizeMismatch;

    std::string what = std::string(PlatformName(found)) + " data";
    if (!gameId.empty())
        what += " (" + gameId + ")";
    if (!r.complete) {
        r.error = what + " found, but " + Plural(r.missing.size(), "required file is", "required files are") + " missing (first: " +
                  r.missing.front() + ").";
        r.summary = r.error;
    } else {
        r.summary = what + (form == SourceForm::Archive ? " from an " : " from a ") + std::string(SourceFormName(form)) + ": " + (r.exactRelease ? r.release->title : "another release of the game");
        if (!r.sizeDiffers.empty())
            r.summary += "; " + Plural(r.sizeDiffers.size(), "file differs", "files differ") + " from the known version";
        if (found != Platform::Pc && !r.missing.empty())
            r.summary += "; " + Plural(r.missing.size(), "optional file", "optional files") + " not on this copy";
    }
    return r;
}

SourceReport Identify(const std::string& path)
{
    std::error_code ec;
    if (path.empty() || !fs::exists(path, ec))
        return Fail(path, "The file or folder does not exist.");
    if (fs::is_directory(path, ec)) {
        std::string err;
        std::shared_ptr<FileSet> set = OpenFolderSet(path, &err);
        if (!set)
            return Fail(path, "The folder cannot be read (" + err + ").");
        return IdentifySet(set, path, SourceForm::Folder);
    }
    std::string e = Ext(path);
    std::string name = Lower(fs::path(path).filename().string());
    if (e == ".exe" && (name == "setup.exe" || name == "play.exe" || name == "pmr.exe" || name == "autorun.exe")) {
        // The PC disc's own programs: the game files sit next to them (or under them).
        SourceReport r = Identify(fs::path(path).parent_path().string());
        r.path = path;
        return r;
    }
    if (e == ".cue") {
        Bytes text;
        if (!ReadFileBytes(path, text))
            return Fail(path, "The .cue file cannot be read.", SourceForm::DiscImage);
        std::string bin = CueDataTrackFile(std::string(text.begin(), text.end()));
        if (bin.empty())
            return Fail(path, "The .cue sheet names no data track.", SourceForm::DiscImage);
        SourceReport r = Identify((fs::path(path).parent_path() / bin).string());
        r.path = path;
        return r;
    }
    std::string inst = InstallerKind(path);
    if (!inst.empty())
        return Fail(path, "This is a " + inst + ", not the game files. Install the game with it first, then choose the installed "
                          "game folder (or choose the game disc).", SourceForm::Installer);

    auto file = std::make_shared<FileSource>();
    if (!file->Open(path))
        return Fail(path, "The file cannot be opened.");
    uint8_t magic[6] = {};
    file->Read(0, magic, file->Size() < 6 ? (size_t)file->Size() : 6);

    if (e == ".zip" || (magic[0] == 'P' && magic[1] == 'K' && magic[2] == 3 && magic[3] == 4)) {
        auto zip = std::make_shared<ZipArchive>();
        if (!zip->Open(file))
            return Fail(path, "The archive cannot be read (" + zip->Error() + ").", SourceForm::Archive);
        auto set = std::make_shared<ZipSet>(zip);
        SourceReport r = IdentifySet(set, path, SourceForm::Archive);
        if (r.platform != Platform::Unknown)
            return r;
        // A disc image inside: the largest image member.
        int best = -1;
        for (size_t i = 0; i < zip->Files().size(); i++)
            if (!zip->Files()[i].isDir && IsImageName(zip->Files()[i].name) && (best < 0 || zip->Files()[i].size > zip->Files()[(size_t)best].size))
                best = (int)i;
        if (best < 0)
            return r;
        std::shared_ptr<ByteSource> m = zip->OpenFile((size_t)best, 1ull << 30);
        if (!m)
            return Fail(path, "The disc image in the archive cannot be read (" + zip->Error() + ").", SourceForm::Archive);
        return FromImageSource(m, zip->Files()[(size_t)best].name, path, "zip+");
    }
    static const uint8_t k7z[6] = { '7', 'z', 0xBC, 0xAF, 0x27, 0x1C };
    if (e == ".7z" || std::equal(magic, magic + 6, k7z)) {
        auto arc = std::make_shared<SevenZipArchive>();
        if (!arc->Open(file))
            return Fail(path, "The archive cannot be read (" + arc->Error() + ").", SourceForm::Archive);
        auto set = std::make_shared<SevenZipSet>(arc);
        SourceReport r = IdentifySet(set, path, SourceForm::Archive);
        if (r.platform != Platform::Unknown)
            return r;
        int best = -1;
        for (size_t i = 0; i < arc->Files().size(); i++)
            if (!arc->Files()[i].isDir && IsImageName(arc->Files()[i].name) && (best < 0 || arc->Files()[i].size > arc->Files()[(size_t)best].size))
                best = (int)i;
        if (best < 0)
            return r;
        size_t idx = (size_t)best;
        auto stream = std::make_shared<StreamSource>([arc, idx]() { return arc->OpenFile(idx); }, arc->Files()[idx].size);
        return FromImageSource(stream, arc->Files()[idx].name, path, "7z+");
    }
    return FromImageSource(file, path, path, "");
}

} } }
