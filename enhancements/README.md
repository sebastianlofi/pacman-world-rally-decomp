# Enhancements

The enhanced port: the decompiled game built natively with SDL3, plus optional improvements. All of it
is compiled only when the build defines `PMR_ENHANCED`. The matching build never does, so it stays
identical to the original `PMR.exe` function by function.

- The code in this folder is MIT-licensed ([LICENSE](LICENSE)); the licence covers only this folder.
  Third-party notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- No game data is in the repository. On first launch the "Add your game" setup screen imports the
  player's own copy ([setup/README.md](setup/README.md)).
- The game sources get only small, marked hook points; they are kept as patches in
  [hooks/](hooks/README.md) and applied to a copy of the sources when the game is built.
- Gameplay is the original's, bugs included. Comments starting with "Original bug:" mark them in the
  sources; enhancements do not change gameplay unless a setting says so.

## Platforms

| Build | What it is |
| --- | --- |
| macOS (Apple Silicon) | The native 64-bit game as `Pac-Man World Rally Enhanced Port.app` (ad-hoc signed); the release build |
| Linux x86_64 | The same native 64-bit game; builds and runs |
| Windows x86 | The game rebuilt for 32-bit Windows with the hooks (`PMR.exe`, `pmr_enh.dll`, `SDL3.dll`); builds and runs ([packaging/README.md](packaging/README.md)) |

The native builds draw through our renderer on SDL3's GPU API ([gfx/README.md](gfx/README.md)), play
sound through our own mixer in place of FMOD 3 ([audio/](audio/)) and have no network play (the
Sony network SDK is replaced by a stub that reports "no network", [net/RtimeStub.cpp](net/RtimeStub.cpp)).

## Features and settings

Settings are in the game's own Options menu: an **Enhancements** row on the Options page (front end and
pause menu) opens the hub with Display, Frame Rate, HUD Size, Language, Controls and Cheats (front end
also: Game Files). They are stored in `enhancements.ini` in the user data folder; every key is
described in [config/enhancements.example.ini](config/enhancements.example.ini). Some keys are only in
the file (marked "ini only" below).

| Feature | What it does | Setting |
| --- | --- | --- |
| Start directly | No `Play.exe` launcher; the game starts straight away after the one-time setup. Settings.ini, enhancements.ini and the saves are in the user data folder (macOS `~/Library/Application Support/Pac-Man World Rally/`, Linux `~/.local/share/Pac-Man World Rally/`, Windows `%APPDATA%\Pac-Man World Rally\`); saves in the original's documents folder are copied there on the first start | Game Files (add a PSP copy later) |
| Window and resolution | Windowed, fullscreen or borderless window, switched while playing; any window size, resized live. Display changes ask "Keep these settings?" and revert after 15 s without an answer | Display: Window Mode, Resolution |
| Widescreen | The 3D view widens (Hor+; Vert+ for tall windows); HUD parts keep their shape at their own edge or corner; menus stay centred with their bars reaching the window's edges. The game logic keeps the original's 4:3 culling, so play is the same at any shape | `HudLayout`, `HudSafeArea`, `HudMaxAspect` (ini only) |
| HUD size | HUD and menu size: Auto (full size up to a 1080-point tall window, smaller above) or 50-150 % | HUD Size |
| Frame rate | 60 is the original's frame lock (default); 30 locks too. Off, 120, 144 and 240 draw more frames while the game itself steps exactly as at 60; frames between two steps show cameras and moving things blended between the steps. Particles, the HUD and menus move at the game's rate | Frame Rate: Frame Rate Limit, V-Sync |
| Intros | Logos, the copyright notice and the intro movie play; any key or button skips the one showing. During boot one press skips every screen up to the title | none |
| Controllers | Gamepads through SDL3 (Xbox, PlayStation, Switch, GameCube adapters, Steam Controller / Deck, generic), hot-plug, rumble. Button prompts show the player's own device and bindings, with glyphs generated at import from the game's own button art ([input/GLYPHS.md](input/GLYPHS.md)) | `[Controls] Rumble`, `NintendoButtonLayout` (ini only) |
| Controls and four players | Up to four local players, any mix of keyboard and controllers; several players may share the keyboard. The Controls screen shows each player's devices and every action's key and button: rebind, clear, reset to defaults, assign a device by pressing one of its buttons. Player 1's keyboard starts with the original keys, players 2-4 start unbound; controllers start with the original's controller map. A newly connected controller can join as a player with one button | Controls |
| Split screen | Two players side by side (the default; it uses the one-player camera framing, so it plays slightly differently from the original's top / bottom split); three and four players in quarters, the free quarter black or a race overview | `TwoPlayerSplit`, `ThreePlayerView` (ini only) |
| Split-screen content | With 2-4 players, Full keeps everything a one-player race has: 8 karts, full draw and detail distances, the scenery the course scripts leave out for split screen. Reduced keeps the original's cuts. Rules: [game/SplitScreenContent.h](game/SplitScreenContent.h) | Frame Rate: Split-Screen Content (Full default; Original mode: Reduced only) |
| Definitive content | Mappy and Mr. Driller can be unlocked as on the PSP; the PSP battle arenas, Letter Hunt and the Challenges menu are switched on. From the player's own PSP copy: Subterranean Speedway, Clockbuster, the intro movie and the French, German, Italian and Spanish text. Original mode keeps the retail PC rules ([content/README.md](content/README.md)) | `[Content] Mode` (ini only); Language |
| CPU opponents | Every unlocked character can race as a CPU opponent (locked ones stay out) | none |
| Volume | Music and SFX 0-100 in steps of 5 on a loudness curve (default 50; 100 is the original's maximum). The intro movie follows Music | the game's Sound Settings |
| Cheats | Unlock: All Tracks, All Characters, Tracks + Characters or Everything. Answered while playing, never written to the save: turning it off gives back the save's own state. Lock list: [game/Cheats.h](game/Cheats.h) | Cheats: Unlock (Off default) |

## Building

Needs CMake, a C++17 compiler (Apple clang, clang or gcc), Python 3 and SDL3 (Homebrew `sdl3`, or
the distribution's `SDL3-devel` / `libsdl3-dev`).

```bash
# the enhancement libraries and their tests
cmake -S enhancements -B build/enh -DCMAKE_BUILD_TYPE=Release
cmake --build build/enh -j4
ctest --test-dir build/enh --output-on-failure

# the native game, from this repository's own src/ (or a decomp checkout) with the hooks applied
cmake -S enhancements -B build/game -DPMR_GAME=ON -DPMR_DECOMP=. -DCMAKE_BUILD_TYPE=Release
cmake --build build/game --target pmr_game -j4
cmake --build build/game --target pmr_game_report   # writes the link bridge
cmake build/game && cmake --build build/game --target pmr_game -j4
```

- The game is built from `git archive` of `PMR_DECOMP_REF` (default `HEAD`) plus `hooks/hooks.py
  apply`, so only committed sources are used ([game.cmake](game.cmake)).
- Packaging (`.app`, AppImage, Windows files): [packaging/README.md](packaging/README.md).
- `-DPMR_ENH_DEVELOPER=ON` builds the developer options below; release builds leave them out.
- The tests are `pmr_enh_tests` (pure logic, no SDL), the SDL3 checks (dummy video driver), the
  renderer against a software GL reference, audio and GLU. Frame-rate integration test:
  [tests/fps/README.md](tests/fps/README.md).

## Hook-point rules

A hook in the game sources looks like this and nothing else:

```cpp
#ifdef PMR_ENHANCED   // ENH-HOOK: split-screen-layout (enhancements/game/SplitScreen.h)
    layout = pmr::enh::SplitLayoutForPlayers(n, pmr::enh::Settings().twoPlayerSplit);
#else
    switch (n) { case 1: layout = 1; break; case 2: layout = 2; break; case 3: layout = 4; break; case 4: layout = 5; break; }
#endif
```

- The `#else` branch is the original source, unchanged; the matching build never defines
  `PMR_ENHANCED`, so its objects do not change.
- Every hook carries an `ENH-HOOK: <name>` tag; the names are in [game/Hooks.h](game/Hooks.h).
- Hooks call functions declared in [game/HookApi.h](game/HookApi.h). They add no members to game
  classes (layouts are checked by `PMR_OFFSET`); new state lives in `enhancements/`.
- A hook is a few lines; the logic belongs in `enhancements/`, with unit tests where possible.
- Hooks are defined in [hooks/hooks.py](hooks/hooks.py), which finds each function by its address
  annotation and writes the patches; `hooks.py check <root>` confirms every set still applies.

## Developer options

Only in builds configured with `-DPMR_ENH_DEVELOPER=ON` (except `PMR_GAME_DIR` and `PMR_USER_DATA`).
Environment variables:

| Variable | What |
| --- | --- |
| `PMR_GAME_DIR=<folder>` | the game data folder; skips the setup screen |
| `PMR_USER_DATA=<folder>` | the folder for settings and saves |
| `PMR_ENH_DATA_DIR=<folder>` | replaces the whole user data folder (`game/`, `content/`, `glyphs/`, saves), e.g. a scratch import made with `pmr_import` |
| `PMR_ENH_INPUT_SCRIPT=<file>` | timed keyboard / gamepad input (virtual pads), captures, resizes, code variables, the autopilot; format in [input/ScriptedInput.h](input/ScriptedInput.h) |
| `PMR_ENH_SNAPSHOT=<folder>` | frame captures (BMP) and `presents.txt`; every `PMR_ENH_SNAPSHOT_EVERY`-th present |
| `PMR_ENH_PROBE=<file>`, `PMR_ENH_SEED=<n>` | race state lines and a fixed random seed (hook set 20) |
| `PMR_ENH_FPS_LOG=<file>` | presented frames per second, gaps and hitches |
| `PMR_ENH_HUD_LOG=<file>` | every interface object the HUD anchoring places |
| `PMR_ENH_MENU_LOG=<file>` | the Options pages built and every setting change |
| `PMR_ENH_INPUT_LOG=1` | controller routing and the state the engine gets |
| `PMR_ENH_AUDIO_CAPTURE=<file.wav>`, `PMR_ENH_AUDIO_LOG=<file>` | the mixer's output; per-voice levels |

## Folder layout

```
enhancements/
  common/        Ini, Paths (game paths on any OS)
  platform/      platform interface and its SDL3 backend
  display/       aspect / FOV math, HUD anchoring, resolution list
  input/         controllers, families, bindings, glyphs, prompt text, scripted input
  game/          what the hooks call: HookApi, Settings, Options pages, HUD, split screen, frame timing,
                 content, unlocks, cheats, Controls screen
  hooks/         the hook definitions (hooks.py) and the generated patches
  gfx/           the renderer: GL 1.x state tracker, SDL_GPU backend, opengl32 shim, GLU
  audio/         FMOD 3 replacement: mixer, PCM / WAV, Ogg Vorbis decoder
  movie/         the intro movie player
  content/       the PSP content importer and converters
  import/        "Add your game": source identification, import pipeline, manifest
  setup/         the setup screen and first-launch flow
  packaging/     .app, AppImage, Windows packaging
  port/          native 64-bit pack loading and the native game link (game.cmake, port.cmake)
  net/           the "no network" stub
  config/        enhancements.example.ini
  tests/         unit and integration tests
```
