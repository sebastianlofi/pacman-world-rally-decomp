// What the player gave the setup screen: a folder, a disc image, an archive or an installer.
// Identify() opens it, finds which version's files it holds (by file set: the anchor file of each
// known release, then every listed file and its size) and says what it unlocks. It is fast (file
// lists and sizes only); the SHA-256 check runs while the importer copies (Importer.h).
//
// Forms handled:
//   PC     the install folder (files directly or in "Data"), a copy of the game folder (also the
//          flat form found in download archives), the disc (mounted, copied, or as .iso / .bin+.cue
//          / .img), a .zip or .7z holding either; the disc's Setup.exe / Play.exe (their folder is
//          used: the PC disc holds the game files uncompressed, the game can run from it).
//          Installer packages with compressed cabinets (InstallShield .cab, .msi, Inno Setup,
//          NSIS) are recognised and refused with a clear message (install the game, then choose
//          the installed folder).
//   PSP    .iso, .cso, either inside .7z / .zip, or an extracted folder with PSP_GAME/
//          (optional: the PSP extras, content/README.md "Rules")
// GameCube and PS2 copies are not supported: their discs (.iso / .gcm / .ciso, also inside
// .7z / .zip) and extracted folders (their .xgc / .xps packs, the GameCube Intro.thp or the PS2
// INTRO.PSS movie) are recognised and refused with kUnsupportedConsoleMessage.
// Nothing is ever downloaded.
#pragma once

#include "content/Bytes.h"
#include "game/Content.h"
#include "import/KnownReleases.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace import {

using content::ByteSource;

// A read-only set of files (a folder tree, a disc image, an archive).
class FileSet
{
public:
    struct Entry
    {
        std::string path;   // '/' separators, relative to the set's root
        uint64_t size = 0;
    };
    virtual ~FileSet() {}
    const std::vector<Entry>& Entries() const { return m_entries; }
    // Index of an entry by path, case-insensitive; -1 if absent.
    int Find(const std::string& path) const;
    // Calls `sink` for each wanted entry (indices into Entries()), in the order that reads the
    // source fastest (disc order, solid-block order). Stops early when the sink returns false.
    virtual bool Read(const std::vector<size_t>& want, const std::function<bool(size_t, ByteSource&)>& sink, std::string* error) = 0;
    virtual std::string Describe() const = 0;   // "folder", "iso", "7z", ...

protected:
    std::vector<Entry> m_entries;
};

std::shared_ptr<FileSet> OpenFolderSet(const std::string& dir, std::string* error = nullptr);

enum class SourceForm { Folder, DiscImage, Archive, Installer };
const char* SourceFormName(SourceForm f);

enum class Verification { NotChecked, Verified, SizeMismatch, HashMismatch };

struct SourceReport
{
    std::string path;                  // what the player chose
    Platform platform = Platform::Unknown;
    SourceForm form = SourceForm::Folder;
    std::string container;             // "folder", "iso", "7z+iso", "zip", ...
    std::string gameId;                // console disc id
    const KnownRelease* release = nullptr;
    bool exactRelease = false;         // disc id (or for PC the file set) of a known release
    std::string root;                  // prefix of the data inside the set ("Data/", "")
    bool complete = false;             // every Copy file present
    Verification verification = Verification::NotChecked;
    std::vector<std::string> missing;      // Copy files not found
    std::vector<std::string> sizeDiffers;  // found with another size
    std::vector<ContentItem> unlocks;      // what importing this adds
    std::string error;                 // set when nothing usable was found
    std::string summary;               // one line for the setup screen (our own text)
    std::shared_ptr<FileSet> files;    // kept open for the import

    bool Usable() const { return error.empty() && complete && files; }
    // Index in files->Entries() of a release file, or -1.
    int EntryFor(const KnownFile& f) const;
};

// The refusal for a GameCube or PS2 copy (report.error and summary).
extern const char* const kUnsupportedConsoleMessage;

// Identifies one source. Never throws; problems go to report.error.
SourceReport Identify(const std::string& path);
// The same for an already-open file set (tests, or a folder inside an archive).
SourceReport IdentifySet(std::shared_ptr<FileSet> set, const std::string& path, SourceForm form, const std::string& gameId = std::string());

// What a platform's data unlocks, for the setup screen.
std::vector<ContentItem> UnlocksFor(Platform p);

} } }
