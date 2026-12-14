// The versions the importer recognises: file lists with sizes and SHA-256 of the player's own
// retail copies (metadata only: no game data). Identification is by file set; hashes decide
// whether a copy is "verified" (the exact version the decomp targets) or "unverified" (the file
// set is complete but some files differ: another release or a modified copy; imported with a
// warning).
#pragma once

#include "game/Content.h"

#include <cstdint>
#include <string>

namespace pmr { namespace enh { namespace import {

// The sources the importer takes: the PC copy (required) and, optionally, a PSP copy for the
// extras. GameCube and PS2 copies are recognised only to be refused (Sources.h).
enum class Platform { Unknown, Pc, Psp };
const char* PlatformName(Platform p);   // "PC", "PSP"
const char* PlatformKey(Platform p);    // manifest key: "PC", "PSP"

struct KnownFile
{
    enum class Role { Copy, Identify };
    const char* path;        // relative to the data folder (PC) or disc root, '/' separators
    uint64_t size;           // 0 = any
    const char* sha256;      // "" = not recorded (size only)
    Role role;               // Copy = imported; Identify = only hashed to name the version
    ContentItem item;        // the content it belongs to
    int level;               // clockbuster level for *_L2 packs, else -1
};

struct KnownRelease
{
    const char* id;          // "pc-retail", "psp-eu-1.03", ...
    const char* title;
    Platform platform;
    const char* gameId;      // disc id as content::Disc reports it ("ULES-00705"); "" for PC
    const KnownFile* files;
    int fileCount;
    // The file whose presence marks this platform's data in a folder / archive / disc.
    const char* anchor;
};

const KnownRelease* KnownReleases(int* count);
// Releases of a platform, best match first for `gameId` (exact id first, then the others of the
// platform: same file layout assumed, reported as unverified).
const KnownRelease* FindRelease(Platform p, const std::string& gameId, bool* exactId = nullptr);

// The SHA-256 of the retail PMR.exe (as in the decomp's config/build.json).
extern const char* const kRetailPmrExeSha256;

} } }
