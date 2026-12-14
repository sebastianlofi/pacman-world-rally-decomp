// The packaged PMR program (macOS .app, Windows PMR.exe, Linux AppImage).
//
// Until the relinked game links into the package (its WinMain calls
// hooks::Startup, which runs the same first-launch flow), this stand-in runs the flow on its own:
// the "Add your game" setup screen on first launch, then reports where the imported data is.
// Options: --setup (show the setup screen again, "Manage game content"), --user-data <dir>.
#include "setup/FirstLaunch.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <string>

using namespace pmr::enh;

int main(int argc, char** argv)
{
    std::string cmd, userData;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--user-data" && i + 1 < argc)
            userData = argv[++i];
        cmd += a + " ";
    }
#ifndef PMR_APP_ID
#define PMR_APP_ID "org.pmwr-decomp.pmr"
#endif
    SDL_SetAppMetadata("Pac-Man World Rally", "enhanced", PMR_APP_ID);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    if (userData.empty())
        userData = setup::DefaultUserDataPath();
    setup::FirstLaunchResult r = setup::RunFirstLaunch(userData, cmd.c_str());
    if (r.startGame) {
        int ready = 0;
        for (int i = 0; i < kContentItemCount; i++)
            ready += Content::Has((ContentItem)i) ? 1 : 0;
        std::string text = "Your game data is installed in\n" + r.gameDir + "\n\n" + std::to_string(ready) +
                           " content items are ready. This program only sets up the game data (start it with --setup to "
                           "manage it); the game itself is the Pac-Man World Rally Enhanced Port program.";
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Pac-Man World Rally", text.c_str(), nullptr);
    }
    SDL_Quit();
    return r.startGame ? 0 : 1;
}
