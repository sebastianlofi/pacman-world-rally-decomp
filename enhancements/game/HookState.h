// State shared between the pure hook functions (game/HookApi.cpp) and the platform runtime
// (platform/sdl3/RuntimeSDL3.cpp). Not for game sources (they only include game/HookApi.h).
#pragma once

#include "game/PromptArt.h"
#include "input/PromptText.h"

#include <string>

namespace pmr { namespace enh { namespace hookstate {

const int kMaxPromptPlayers = 4;

// Prompt text for each local player's current device (set by the runtime when a player's device
// or bindings change).
void SetPromptGlyphs(int player, const PromptGlyphs& g);
const PromptGlyphs& GetPromptGlyphs(int player);
// The prompt images (glyph-resolve): the runtime sets the atlas and drawer, the hooks queue, the
// runtime draws before presenting.
PromptArt& GetPromptArt();

// The engine's screen size (the size it was opened or last resized with) and the split-screen
// layout in use: what HUD anchoring places the full-screen and per-player interfaces in.
void SetScreenSize(int width, int height);
void GetScreenSize(int* width, int* height);
// The display's scale (HiDPI: pixels per point), for the automatic GUI / HUD scale.
void SetDisplayScale(float scale);
float DisplayScale();
void SetSplitLayout(int layout);
int SplitLayout();

// The folder relative game paths are resolved against (the player's install; empty = working
// directory).
void SetDataRoot(const std::string& dir);
const std::string& DataRoot();
// <user data>/content: converted packs (packs/), the movie, the PSP text tables (content-path).
// Also starts the PSP languages there (game/Language.h: tables, font sheets, the chosen language from
// the settings and the content set): call it after both are loaded.
void SetContentRoot(const std::string& dir);
const std::string& ContentRoot();

} } }
