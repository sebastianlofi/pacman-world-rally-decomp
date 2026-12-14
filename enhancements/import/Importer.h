// The import pipeline behind the "Add your game" setup screen (content/README.md):
// copies the player's own files into the user-data folder once, converts what the
// converters can convert, and writes the manifest the game reads at start-up.
//
// User-data layout (IPlatform::UserDataPath(), SDL_GetPrefPath):
//   game/                      the PC game data, copied as is (packs, streams/Win32/*.ogg)
//   content/manifest.ini       what was imported (Manifest below; ContentSet for the game)
//   content/source/psp/        the PSP files the importer read, kept as originals so a newer
//                              importer converts them without asking for the disc again
//   content/packs/             converted packs (PC format), found by the content-path hook
//   content/loc/               PSP text tables (as is) and the <code>.lang tables built from them
//   content/fonts/             font sheets with the PSP's accented letters (<PC texture>.font)
//   content/movie/             the converted intro movie
//
// Every step writes into a ".partial" folder first and renames it when complete, and the
// manifest is written last (atomically), so a cancelled or failed import leaves the previous
// state untouched. Re-running with more sources adds to what is there (PC data is kept unless a
// new PC source is given).
#pragma once

#include "game/Content.h"
#include "import/Sources.h"

#include <atomic>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace import {

const int kImporterVersion = 1;
const int kManifestFormat = 1;

struct ImportPaths
{
    std::string userData;
    std::string GameDir() const;
    std::string ContentDir() const;
    std::string SourceDir(Platform p) const;   // content/source/psp ...
    std::string PacksDir() const;
    std::string LocDir() const;
    std::string FontsDir() const;              // content/fonts/: converted font sheets (PSP languages)
    std::string MovieDir() const;
    std::string ManifestPath() const;
    std::string GlyphsDir() const;             // glyphs/: the generated button glyphs (input/GlyphGen.h)
    std::string PspKartPack() const;           // the stored PSP Kart.xpp (button art)
};

struct Manifest
{
    struct FileRecord
    {
        std::string path;      // relative to the platform's folder (game/ or content/source/<p>/)
        uint64_t size = 0;
        std::string sha256;
    };
    struct SourceRecord
    {
        Platform platform = Platform::Unknown;
        std::string path;           // what the player chose
        std::string container;
        std::string release;        // KnownRelease id
        std::string gameId;
        std::string verification;   // "verified", "unverified", "size-only"
        std::vector<FileRecord> files;
    };

    int format = kManifestFormat;
    int importerVersion = 0;
    std::string updated;            // UTC, ISO 8601
    ContentSet content;
    std::vector<SourceRecord> sources;
    std::vector<std::pair<std::string, std::string>> notes;   // item key -> why it is not ready

    const SourceRecord* Source(Platform p) const;
    SourceRecord& SourceMut(Platform p);
    void SetNote(ContentItem i, const std::string& text);
    std::string Note(ContentItem i) const;

    bool Load(const std::string& path);
    bool Save(const std::string& path) const;   // write temp + rename
};

class ImportObserver
{
public:
    virtual ~ImportObserver() {}
    virtual void OnStage(const std::string& text) { (void)text; }
    virtual void OnProgress(uint64_t done, uint64_t total, const std::string& file) { (void)done; (void)total; (void)file; }
};

struct ImportResult
{
    bool ok = false;
    bool cancelled = false;
    std::string error;
    std::vector<std::string> warnings;
    Manifest manifest;
};

// Imports `sources` (from Identify) on top of the existing manifest. `cancel` is polled between
// file chunks. Runs on the calling thread (the setup screen calls it from a worker thread).
ImportResult RunImport(const ImportPaths& paths, const std::vector<SourceReport>& sources, ImportObserver* observer = nullptr,
                       const std::atomic<bool>* cancel = nullptr);

// ---- converters -------------------------------------------------------------------------------
// One per item that needs conversion. A missing converter leaves the item PendingConverter with
// the note `waitingFor`; once one is registered (a newer importer), ReconvertPending turns the
// stored originals into the item without the disc.
// A converter may also need a program the player has (the intro movie: the player's own FFmpeg,
// import/MovieConvert.h); while it is missing the item stays PendingConverter, the setup screen
// does not show it, and the next import or game start that finds the program converts it.
struct ConvertJob
{
    const ImportPaths* paths;
    ContentItem item;
    int level;                          // clockbuster level, else -1
    std::vector<std::string> inputs;    // stored originals (full paths)
    ImportObserver* observer = nullptr; // progress of long conversions (may be null)
    const std::atomic<bool>* cancel = nullptr;
};
typedef bool (*ConverterFn)(const ConvertJob& job, std::string* error);
// True if the converter can run now; false fills `waitingFor` (the manifest note).
typedef bool (*ConverterReadyFn)(std::string* waitingFor);

// The converter for an item (nullptr = not written yet) and what it waits for.
ConverterFn FindConverter(ContentItem item, const char** waitingFor = nullptr);
// Replaces a converter (tests; a later importer stage). Returns the previous one.
ConverterFn SetConverter(ContentItem item, ConverterFn fn);
// Replaces a converter's readiness check (tests). Returns the previous one.
ConverterReadyFn SetConverterReady(ContentItem item, ConverterReadyFn fn);
// True if the item has a converter that can run now (its program, if any, is present).
bool ConverterReady(ContentItem item, std::string* waitingFor = nullptr);
// True if the item has a converter that waits for a program the player does not have (the setup
// screen leaves such items out).
bool WaitsForMissingProgram(ContentItem item);
// Runs the registered converters on every PendingConverter item whose originals are stored.
// A cancelled conversion leaves the item pending. Returns true if the manifest changed.
bool ReconvertPending(const ImportPaths& paths, Manifest& manifest, std::vector<std::string>* warnings = nullptr,
                      ImportObserver* observer = nullptr, const std::atomic<bool>* cancel = nullptr);

// ---- button glyphs ---------------------------------------------------------------------------
// Builds glyphs/ from the imported PC data (and the PSP button art when PspButtonArt is ready).
// RunImport calls it after every import; a failure is a warning, never an import error (the game
// then shows button names as text).
bool RebuildGlyphs(const ImportPaths& paths, const Manifest& manifest, std::string* error = nullptr, int* count = nullptr);

// ---- first launch -----------------------------------------------------------------------------
enum class LaunchAction { Setup, Game };
struct LaunchDecision
{
    LaunchAction action = LaunchAction::Setup;
    std::string reason;          // why the setup screen is shown (our own text)
    Manifest manifest;
};
// No manifest, no PC data, or PC files gone -> Setup; else Game. `forceSetup` (command line
// --setup, PMR_SETUP=1) always gives Setup with the manifest loaded (the "Manage game content" view).
LaunchDecision DecideLaunch(const ImportPaths& paths, bool forceSetup = false);

} } }
