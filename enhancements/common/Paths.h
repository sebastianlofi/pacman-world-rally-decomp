// Game paths on any OS.
//
// The original opens files with fopen() and Windows paths: backslashes, mixed case, an extension
// -> directory lookup (OpenFile_475000, 0x00475000, LookupName_4769A0), and a save root from
// SHGetSpecialFolderPathA(CSIDL_PERSONAL) + "\Pac-Man World Rally" (SetSaveRoot_4762D0).
// On macOS (usually case-insensitive) and Linux (case-sensitive) the enhanced build resolves
// those paths here.
//
// Hooks (enhancements/hooks/01-platform-main.patch): save-root gives the game SaveLayoutFor(user data)
// .saveRoot instead of the CSIDL_PERSONAL folder; files calls ResolveGamePath() inside OpenFile_475000.
#pragma once

#include <string>
#include <vector>

namespace pmr { namespace enh {

// "movies\Win32\x.bik" -> "movies/Win32/x.bik" on POSIX; unchanged on Windows.
std::string ToNativeSeparators(const std::string& path);

// Joins with the native separator.
std::string JoinPath(const std::string& a, const std::string& b);

// Finds an existing file whose path matches `relative` case-insensitively under `root`
// (component by component). Returns the full native path, or an empty string if nothing matches.
// On a case-insensitive file system this is a plain existence check.
std::string ResolveGamePath(const std::string& root, const std::string& relative);

// True if `dir` looks like the player's game install: it holds the game's packs (any *.xpc file,
// e.g. Kart.xpc / Intrface.xpc) or PMR.exe, directly or in a "Data" folder (the launcher runs the
// game from "<InstallDirectory>Data"). Returns the folder that matched through `matched`.
bool IsGameDataDir(const std::string& dir, std::string* matched = nullptr);
// First candidate that IsGameDataDir accepts (the configured GameDir, PMR_GAME_DIR, the working
// folder, the executable's folder ...), or an empty string.
std::string FindGameDataDir(const std::vector<std::string>& candidates);

// Where the game's own files go. The game builds its
// paths as <save root>\Pac-Man World Rally\Settings.ini and <save root>\Pac-Man World Rally\<profile>\*.sav
// (LoadSettings 0x00413C70, OpenSave_475790), so the save root is the parent of the user data folder
// (SDL_GetPrefPath("", "Pac-Man World Rally"): macOS ~/Library/Application Support/Pac-Man World Rally,
// Linux $XDG_DATA_HOME/Pac-Man World Rally, Windows %APPDATA%\Pac-Man World Rally) and everything lands in
// that folder once: Settings.ini, enhancements.ini, the profile folders next to game/, content/, glyphs/.
// A PMR_USER_DATA folder with another name keeps the game's files in its "Pac-Man World Rally" subfolder.
struct SaveLayout
{
    std::string saveRoot;   // what SetSaveRoot_4762D0 / CSIDL_PERSONAL answer
    std::string gameDir;    // <saveRoot>/Pac-Man World Rally: Settings.ini, enhancements.ini, profiles
};
SaveLayout SaveLayoutFor(const std::string& userData);

// True if `dir` holds a Settings.ini or any *.sav below it.
bool HasSaves(const std::string& dir);
// First start with the new layout: if `newDir` has no saves and `oldDir` (Documents/Pac-Man World Rally, the
// original game's and earlier enhanced builds' folder) has, COPIES every file over (the original's files
// stay). Returns the number of files copied.
int MigrateSaves(const std::string& oldDir, const std::string& newDir);

} }
