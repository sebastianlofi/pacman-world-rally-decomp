// First-launch flow of the packaged game:
//
//   start -> DecideLaunch(user data)
//            no manifest / no PC data / PC files gone  -> "Add your game" setup screen -> game
//            manifest present                          -> game, straight away
//
// Before the game starts, pending items are re-converted when this program has a converter the
// earlier import did not (ReconvertPending), and the content set is published to the hooks
// (Content::SetCurrent). The game then reads its data from <user data>/game.
//
// Called by hooks::Startup (platform/sdl3/RuntimeSDL3.cpp) and by the stand-in PMR program
// (setup/main.cpp) until the relinked game links into the package.
#pragma once

#include "import/Importer.h"

#include <string>

namespace pmr { namespace enh { namespace setup {

// <SDL_GetPrefPath("", "Pac-Man World Rally")>, the same folder IPlatform::UserDataPath() gives
// the game (platform/sdl3/RuntimeSDL3.cpp). Overridden by PMR_USER_DATA (tests, portable use).
std::string DefaultUserDataPath();

// True if the command line asks for the setup screen (--setup) or PMR_SETUP=1 is set.
bool SetupRequested(const char* cmdLine);

struct FirstLaunchResult
{
    bool startGame = false;      // false: the player quit the setup screen
    std::string gameDir;         // <user data>/game, the PC data the game opens
    import::Manifest manifest;
};

// Runs the flow above. `cmdLine` may be null.
FirstLaunchResult RunFirstLaunch(const std::string& userData, const char* cmdLine);

// Options -> "Manage game content": the setup screen in Manage mode over the running game, then
// the content set is reloaded. Returns true if the content changed.
bool ManageGameContent(const std::string& userData);

// Loads the manifest (if any) and publishes its content set; runs pending conversions first.
bool LoadContent(const std::string& userData, import::Manifest* out = nullptr);

} } }
