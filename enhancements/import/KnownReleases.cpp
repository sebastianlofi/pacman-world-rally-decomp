#include "import/KnownReleases.h"
#include "common/Ini.h"

namespace pmr { namespace enh { namespace import {

namespace {

typedef KnownFile::Role Role;

#include "import/KnownReleasesData.inc"

const KnownRelease kReleases[] = {
    { "pc-retail", "Pac-Man World Rally for Windows (2006 retail)", Platform::Pc, "", kPcRetailFiles,
      (int)(sizeof(kPcRetailFiles) / sizeof(kPcRetailFiles[0])), "Intrface.xpc" },
    { "psp-eu-1.03", "Pac-Man World Rally for PSP (Europe, v1.03)", Platform::Psp, "ULES-00705", kPspEuFiles,
      (int)(sizeof(kPspEuFiles) / sizeof(kPspEuFiles[0])), "PSP_GAME/USRDIR/mcp.xpp" },
};

}

const char* const kRetailPmrExeSha256 = "a017c5ec378b83474f57f496638f3a4d144add1f54f314e0d1e120fcac923f4c";

const char* PlatformName(Platform p)
{
    switch (p) {
    case Platform::Pc: return "PC";
    case Platform::Psp: return "PSP";
    default: return "unknown";
    }
}

const char* PlatformKey(Platform p)
{
    switch (p) {
    case Platform::Pc: return "PC";
    case Platform::Psp: return "PSP";
    default: return "Unknown";
    }
}

const KnownRelease* KnownReleases(int* count)
{
    *count = (int)(sizeof(kReleases) / sizeof(kReleases[0]));
    return kReleases;
}

const KnownRelease* FindRelease(Platform p, const std::string& gameId, bool* exactId)
{
    const KnownRelease* first = nullptr;
    for (const KnownRelease& r : kReleases) {
        if (r.platform != p)
            continue;
        if (!gameId.empty() && EqualsNoCase(gameId, r.gameId)) {
            if (exactId)
                *exactId = true;
            return &r;
        }
        if (!first)
            first = &r;
    }
    if (exactId)
        *exactId = p == Platform::Pc && first;   // the PC has no disc id: matched by files
    return first;
}

} } }
