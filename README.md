# Pac-Man World Rally Decomp

Dec 13, 2026 · Project contributors

![Two-player Canyon Crusade race on lap two](enhancements/readme-2p-cc-lap2.png)

## What this is

A full decomp of the PC game Pac-Man World Rally (2006), rebuilt from the original PC executable, plus an enhanced port that runs natively on modern Windows, macOS and Linux.

- The decomp (`src/`, `include/`): all 4,700 of the game's functions, written as C++ that compiles to the same machine code as the original `PMR.exe`, function by function.
- The enhanced port (`enhancements/`): the same game code on SDL3, with widescreen, higher frame rates, modern controllers, left-right 2-player split screen and an updated in-game Options menu. Gameplay is the original's, bugs included. Also allows to import PSP exclusive content.

## Download

Ready-made builds for macOS, Windows and Linux are on the Releases page.

## What you need

Your own, legally obtained copy of the PC game. This repository contains no game assets, data or executables, and nothing here can be played without them.

On first launch, the enhanced port asks for your game files and imports them into its own user-data folder. An optional PSP disc image adds the PSP exclusive content.

## Build and run

Enhanced port (CMake, a C++17 compiler, SDL3):

```sh
cmake -S enhancements -B build/enh -DPMR_GAME=ON -DPMR_DECOMP="$PWD" -DCMAKE_BUILD_TYPE=Release
cmake --build build/enh -j
```

Then start `build/enh/pmr_game` and point it at your game files. SDL3 comes from Homebrew on macOS (`brew install sdl3`), your distribution on Linux, or the SDL3 release package on Windows.

Matching decomp (Microsoft Visual C++ .NET 2003, `cl` 13.10.3077 exactly): run `nmake` in a Visual Studio .NET 2003 prompt, or through Wine on macOS and Linux. It compiles every file into `build/PMR.lib`.

## Enhancements

Every enhancement is set in the in-game Options menu, and each has an Original setting that plays exactly like the 2006 game.

| Area | What it does |
| --- | --- |
| Display | Any window size, fullscreen, live resize; widescreen and ultrawide with the HUD anchored to the screen edges |
| Frame rate | Caps above 60 fps (up to 240) or none, with the game logic still running at its original 60 steps a second |
| Controls | Keyboard and modern gamepads with hot-plug, rumble, matching button glyphs and rebinding |
| Multiplayer | 2 players split left-right or stacked; 3-4 players; no longer removes objects when playing multiplayer |
| Content | PSP courses, languages and intro movie from your PSP copy; skippable intros |
| Cheats | Unlock all tracks and characters |

## Status

All 4,700 game functions and all 193 compiler-generated start-up and shut-down functions match the original byte for byte. About 87 functions reach that match through an unnatural construct and are flagged STANDIN for a cleaner rewrite.

The enhanced port runs the whole game on macOS, Windows and Linux. Its game logic is checked against the original exe run side by side: same race and battle outcomes, with only floating-point rounding differences.

Known limits:

- No wireless play: the original's network library is licensed third-party code and is not included.
- Third-party code linked into the original exe (Sony's network SDK, an ATI OpenGL loader, the Microsoft C runtime) is not decompiled; rebuilding the original exe takes those bytes from your own `PMR.exe`.

## Legal

This is an unofficial, non-commercial fan project for preservation and education. It is not affiliated with or endorsed by Bandai Namco Entertainment or Smartbomb Interactive. Pac-Man World Rally and Pac-Man are trademarks of Bandai Namco Entertainment Inc.

The repository holds only code written by its contributors, no game assets or executables. Code in `enhancements/` is MIT-licensed; see [`enhancements/THIRD_PARTY_NOTICES.md`](enhancements/THIRD_PARTY_NOTICES.md) for the libraries it uses. Rights holders who want the project taken down can open an issue, and it will be removed promptly.
