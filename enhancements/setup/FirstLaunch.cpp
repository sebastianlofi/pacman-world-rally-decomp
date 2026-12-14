#include "setup/FirstLaunch.h"
#include "setup/SetupScreen.h"

#include <SDL3/SDL.h>

#include <cstdlib>
#include <cstring>

namespace pmr { namespace enh { namespace setup {

using namespace pmr::enh::import;

std::string DefaultUserDataPath()
{
    if (const char* env = std::getenv("PMR_USER_DATA"))
        if (*env)
            return env;
#if PMR_ENH_DEVELOPER
    // Developer builds: the scratch data folder of PMR_ENH_DATA_DIR (PlatformSDL3::UserDataPath) also holds
    // the saves when PMR_USER_DATA does not move them, so such a run never writes the real folder.
    if (const char* env = std::getenv("PMR_ENH_DATA_DIR"))
        if (*env)
            return env;
#endif
    // Same org / app as hooks::Startup's IPlatform::Init("", "Pac-Man World Rally").
    char* p = SDL_GetPrefPath("", "Pac-Man World Rally");
    std::string s = p ? p : "";
    SDL_free(p);
    return s;
}

bool SetupRequested(const char* cmdLine)
{
    if (const char* env = std::getenv("PMR_SETUP"))
        if (!std::strcmp(env, "1"))
            return true;
    return cmdLine && std::strstr(cmdLine, "--setup") != nullptr;
}

bool LoadContent(const std::string& userData, Manifest* out)
{
    ImportPaths paths{ userData };
    Manifest m;
    if (!m.Load(paths.ManifestPath())) {
        Content::SetCurrent(ContentSet());
        if (out)
            *out = Manifest();
        return false;
    }
    // A newer program may convert what an older import left pending (no disc needed).
    if (ReconvertPending(paths, m) || m.importerVersion < kImporterVersion) {
        m.importerVersion = kImporterVersion;
        m.Save(paths.ManifestPath());
    }
    Content::SetCurrent(m.content);
    if (out)
        *out = m;
    return true;
}

FirstLaunchResult RunFirstLaunch(const std::string& userData, const char* cmdLine)
{
    FirstLaunchResult r;
    ImportPaths paths{ userData };
    LaunchDecision d = DecideLaunch(paths, SetupRequested(cmdLine));
    if (d.action == LaunchAction::Setup) {
        SetupOptions opt;
        opt.userData = userData;
        opt.mode = d.reason == "manage" ? SetupMode::Manage : SetupMode::FirstLaunch;
        opt.reason = d.reason;
        if (RunSetupScreen(opt) != SetupOutcome::StartGame)
            return r;
        if (DecideLaunch(paths).action != LaunchAction::Game)
            return r;
    }
    LoadContent(userData, &r.manifest);
    r.gameDir = paths.GameDir();
    r.startGame = true;
    return r;
}

bool ManageGameContent(const std::string& userData)
{
    ContentSet before = Content::Current();
    SetupOptions opt;
    opt.userData = userData;
    opt.mode = SetupMode::Manage;
    RunSetupScreen(opt);
    LoadContent(userData);
    return Content::Current() != before;
}

} } }
