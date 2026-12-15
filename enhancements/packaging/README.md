# Packaging: one file per target

Releases contain **no game data**: on first launch the "Add your game" setup screen
([setup/README.md](../setup/README.md)) imports the player's own copy into the user-data folder,
then the game starts directly on every later launch.

| Platform | Release file | How |
| --- | --- | --- |
| macOS | `PacManWorldRally-0.1.0-macOS-universal.dmg`: `Pac-Man World Rally Enhanced Port.app` (universal arm64 + x86_64, SDL3 static) and a link to Applications | `packaging/macos/build_app.sh --game --sdl3-src DIR` |
| Windows x64 | `PacManWorldRally-0.1.0-Windows-x64.exe`, native 64-bit game | [LLVM MinGW build](#windows-x64) |
| Windows x86 | `PacManWorldRally-0.1.0-Windows-x86.exe`, one 32-bit file: the game, with `pmr_enh.dll` (SDL3 and the MinGW runtime static) inside | `packaging/windows/build_x86.sh --embed-dll --res FILE` |
| Linux | `PacManWorldRally-0.1.0-Linux-x86_64.AppImage` (SDL3 static) | `packaging/linux/build_appimage.sh --game --sdl3-src DIR` |

Release filenames use `PMR_APP_VERSION` from `Packaging.cmake`. The macOS game build creates the DMG by default. Use `--dmg FILE` to override its path. The Windows x86 build also keeps `PMR.exe` for local tools.

What goes in: the game (macOS, Linux and Windows x64 use the native 64-bit `pmr_game`. Windows x86 uses the 32-bit game build), whose
start-up runs the first-launch flow through `hooks::Startup`; our own placeholder icon (`make_icon.cpp` draws it at build time: a dark rounded
square, a teal track curve, a chequered band; no game art), and the metadata below. Nothing else:
the game data, saves and settings live in the per-user folders.

## macOS

```bash
packaging/macos/build_app.sh --game --sdl3-src ~/src/SDL3-3.4.20   # the release
packaging/macos/build_app.sh --sdl3-src ~/src/SDL3-3.4.20     # the setup program PMR alone, universal
packaging/macos/build_app.sh                                   # PMR alone, with the SDL3 CMake finds (Homebrew)
```

- `--game`: the app's program is the game. `pmr_game` is built once per architecture (`--arch`, default
  `arm64 x86_64`; each in its own folder, as the link report reads one architecture's objects; this
  repository must be a git checkout) and joined with `lipo`; the bundle (Info.plist, icon) is the `PMR`
  target's. `--developer` adds the test tools (scripted input, logs) for test runs; never for releases.
- `--dmg FILE`: a compressed disk image (UDZO) with the app and a link to `/Applications`.

- `--sdl3-src`: a local SDL3 source tree you fetched once yourself (release tarball or git
  checkout). The script builds it static and universal (`CMAKE_OSX_ARCHITECTURES=arm64;x86_64`,
  deployment target 11.0) and links it in: no dylib in the app.
- Without it, the SDL3 that CMake finds is used and its dylib is copied into
  `Contents/Frameworks` (install names rewritten to `@rpath`). Homebrew's SDL3 is built for this
  Mac's architecture and macOS version only, so the app is single-architecture (the script warns)
  and only for local testing.
- Bundle: `Info.plist` from `macos/Info.plist.in` (name, `org.pmwr-decomp.pmr` as
  `PMR_BUNDLE_ID`, version `PMR_APP_VERSION`, minimum macOS 11, HiDPI, racing-games category,
  game-controller interaction), `Resources/PMR.icns` (from `iconutil`).
- Signing: ad-hoc (`codesign --force --deep -s -`), verified with `codesign --verify --deep
  --strict`. **Notarisation needs an Apple Developer ID** (paid Apple Developer Program): sign with
  `codesign --force --deep --options runtime --timestamp -s "Developer ID Application: …"`, submit
  the zip with `xcrun notarytool submit … --wait`, then `xcrun stapler staple` the app. Without it,
  other Macs show the Gatekeeper warning (right-click → Open, or System Settings → Privacy &
  Security → Open Anyway).
- The release: `--game --sdl3-src` (SDL 3.4.20 release source): universal, no dylib in the app; it
  links only macOS's own libraries and frameworks (`otool -L`). Test runs on both slices (x86_64 under
  Rosetta) need no change of the app.

## Windows x64

Run from the repository root on macOS or Linux with LLVM MinGW on PATH, Python 3, a host C++
compiler and CMake with Unix Makefiles. Set `SDL_SRC` to an unpacked SDL3 source tree. Tested
with LLVM MinGW 20261202 (UCRT), CMake 4.4.5 and SDL 3.4.20. Use a fresh build directory when
switching architecture, developer flags or source revisions.

```bash
set -e
b="$PWD/build/win64"
target=x86_64-w64-mingw32
cross=(-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64
       -DCMAKE_CXX_COMPILER=$target-clang++ -DCMAKE_RC_COMPILER=$target-windres
       -DCMAKE_BUILD_TYPE=Release -G "Unix Makefiles")
cmake -S "$SDL_SRC" -B "$b/sdl" "${cross[@]}" -DCMAKE_C_COMPILER=$target-clang \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DCMAKE_INSTALL_PREFIX="$b/install"
cmake --build "$b/sdl" -j8 --target install
version=$(awk -F'"' '/^set\(PMR_APP_VERSION / {print $2; exit}' enhancements/packaging/Packaging.cmake)
bash enhancements/packaging/windows/make_res.sh "$b/res" "$version"
llvm-cvtres /machine:x64 "/out:$b/res/x64.obj" "$b/res/PMR.res"
cmake -S enhancements -B "$b/game" "${cross[@]}" -DPMR_GAME=ON -DPMR_DECOMP="$PWD" \
  -DPMR_GAME_RESOURCE="$b/res/x64.obj" -DPMR_ENH_TESTS=OFF -DPMR_ENH_DEVELOPER=OFF \
  -DPMR_ENH_STATIC_SDL3=ON -DSDL3_DIR="$b/install/lib/cmake/SDL3"
cmake --build "$b/game" -j8 --target pmr_game_report
cmake -S enhancements -B "$b/game"
cmake --build "$b/game" -j8 --target pmr_game
```

The report generates the Windows symbol aliases. Reconfiguring includes them in the final link.
Review the report for unresolved functions before release. The output is in `build/win64/game/`.
Developer builds use `pmr_game.exe` and enable the scripted input and race probes.

## Windows: the setup program as one exe (`build_exe.ps1`)

```powershell
powershell -ExecutionPolicy Bypass -File packaging\windows\build_exe.ps1 -Sdl3Src C:\src\SDL3-3.4.16
```

Visual Studio 2022 (or Build Tools) with the C++ workload, CMake on the PATH. The script builds
SDL3 static with the static runtime (`SDL_STATIC=ON`, `/MT`), then `PMR.exe` with
`-DPMR_ENH_STATIC_SDL3=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`: one exe depending only on
DLLs Windows ships. `windows/PMR.rc.in` embeds the icon and version info,
`windows/PMR.manifest` declares per-monitor DPI awareness, UTF-8 code page (paths with any
characters) and asInvoker. Unsigned exes may trigger SmartScreen; signing needs a code-signing
certificate (`signtool sign /fd SHA256 /tr <timestamp-url> /td SHA256 PMR.exe`). Not built here
(this Mac only); MinGW also works with `-DPMR_ENH_STATIC_SDL3=ON` (links `-static`).

## Windows: one PMR.exe (`build_x86.sh --embed-dll`)

The release is the 32-bit game build below as one file. `pmr_enh.dll` is built with a static SDL3
(`-DPMR_ENH_STATIC_SDL3=ON -DSDL3_DIR=<SDL3 built for i686 MinGW with SDL_STATIC=ON>/lib/cmake/SDL3`;
the MinGW runtime is static already), so it needs only Windows' own DLLs. `--embed-dll` puts it into
`PMR.exe` as data instead of importing it: `windows/embed_dll.py` writes the DLL's bytes and, for every
export, the `__imp__` pointer and thunk the import library gave the link; `port/win32/EmbeddedDll.c`
maps the DLL from memory before the game's first constructor (sections, relocations, imports, page
protections, its TLS callbacks and entry point), fills the pointers from its exports, and passes the
thread and process notifications on through the exe's TLS callback. The DLL must not use implicit TLS
(`embed_dll.py` refuses one that reads `fs:[0x2C]`, or that imports a DLL Windows does not ship).
`--res FILE` links a resource file (`windows/make_res.sh <dir> [version]`: the icon and the version
information of `PMR.rc.in`, compiled with `i686-w64-mingw32-windres`; no manifest, so the game keeps
the code page and DPI behaviour it was tested with). The exe imports `ws2_32`, `dinput8`, `kernel32`,
`gdi32`, `opengl32`, `user32`, `winmm`, `ole32` only. Like the original, it returns 1 from `WinMain`
on a normal exit (the native builds' `main` maps that to 0).

## Windows: the enhanced x86 build in three files (`package_x86.sh`)

The decompiled game rebuilt for 32-bit Windows with the enhancement hooks, next to the enhancement
library. That is three files and no game data:

| File | What | Built by |
| --- | --- | --- |
| `PMR.exe` | the game from the decomp source with the hook patches (`hooks/hooks.py apply`): clang-cl i686 objects linked with MSVC 7.1 `link.exe` + `libcmt`. It imports `pmr_enh.dll`, not `fmod.dll` | `port/winlink.py` |
| `pmr_enh.dll` | SDL3 window, input and audio, the renderer bridge, the setup screen, the Options pages | CMake target `pmr_enh_dll` (MinGW i686) |
| `SDL3.dll` | SDL 3 (zlib licence; its `LICENSE.txt` goes along as `LICENSE-SDL3.txt`) | SDL's release or the distribution's MinGW package |
| `pmr_import.exe` (optional) | the command-line importer | CMake target `pmr_import`, linked with `-static -static-libgcc -static-libstdc++` (MinGW) |

```bash
packaging/windows/package_x86.sh --exe PMR.exe --dll pmr_enh.dll --sdl3 SDL3.dll \
    --sdl3-license /usr/share/licenses/mingw32-SDL3/LICENSE.txt [--import pmr_import.exe] [--version 0.1] [--strip]
```

The script writes `PMR-enhanced-win32-<version>/` and its `.zip`. `--strip` removes the debug
information from the MinGW binaries (`i686-w64-mingw32-strip`, or `STRIP=`). The folder holds the files above
plus a `README.txt` with the install steps below. The script **refuses game files**:

- any input or packaged file with a game-data extension (`.xpc`, `.ogg`, `.bik`, `.xmv`, `.wav`,
  `.ini`, `.sav`), or named like one of the game's libraries (`fmod.dll`, `binkw32.dll`, `mss32.dll`);
- a `PMR.exe` with the retail executable's SHA-256;
- a `PMR.exe` that does not import `pmr_enh.dll`, or that imports `fmod.dll` (checked with
  `objdump -p` when one is installed);
- a `pmr_enh.dll`, `SDL3.dll` or `pmr_import.exe` that needs MinGW's runtime DLLs (`libgcc_s`,
  `libstdc++`, `libwinpthread`): they are not packaged, so link those binaries statically;
- any file in the folder besides the listed ones.

**Installing it (players):**

1. Unzip the folder anywhere. It does not go into the game folder and replaces nothing there.
2. Start `PMR.exe`. On the first start the "Add your game" screen ([setup/README.md](../setup/README.md))
   asks for the game folder (the one with `PMR.exe` and the `.xpc` files). It imports that folder into
   the user-data folder `%APPDATA%\Pac-Man World Rally\`, which then holds `game/`, the settings and
   the save profiles. Saves from the original's documents folder are copied over. Every later start
   goes straight to the game.
   To import without the screen: `pmr_import.exe import "%APPDATA%\Pac-Man World Rally" "C:\path\to\the\game"`.
3. To uninstall, delete the folder and `%APPDATA%\Pac-Man World Rally\`.

**Building it** (`packaging/windows/build_x86.sh`) needs this repository and the tools below. It needs no
game files and no decomp checkout.

| You supply (not in this repository) | Why |
| --- | --- |
| **MSVC 7.1** (Visual C++ .NET 2003): the `Vc7` folder with `bin/` (`link.exe`, `lib.exe`, `undname.exe` and their DLLs), `include/` and `lib/` (`libcmt.lib`, `oldnames.lib`). Copied anywhere; nothing is installed. | The game links against MSVC 7.1's C runtime, as the original did. Microsoft's files cannot be published. |
| **Windows import libraries**: `ws2_32`, `dinput8`, `dxguid`, `kernel32`, `gdi32`, `opengl32`, `user32`, `winmm`, `ole32` (and `advapi32`, `glu32`, `shell32`, `uuid` when present), in one folder. Tested with the libraries of the Windows Server 2003 SP1 DDK (3790.1830). Those of the Platform SDK that comes with Visual Studio .NET 2003, with a DirectX SDK for `dinput8` / `dxguid` if it lacks them, should work too (not tested). | `link.exe` needs them. Microsoft's files cannot be published. |
| **wine** on Linux or macOS (any recent wine; tested: Proton Experimental's), or CrossOver on macOS. Not needed on Windows. | Runs `link.exe`, `lib.exe` and `undname.exe`. |
| **clang-cl** (LLVM; tested: clang 23.1.6). `llvm-undname` is used when present, otherwise MSVC's `undname.exe`. | Compiles the game (MSVC ABI, i686). |
| **MinGW-w64 i686** (gcc, CMake, Ninja) and **SDL3** built for it (`SDL3.dll`). | Builds `pmr_enh.dll` and `pmr_import.exe`. |
| **python3** (3.8 or later). | `hooks/hooks.py`, `port/winlink.py`. |
| **Your own copy of the game**, only to play: the setup screen or `pmr_import` imports it on the first start. | Game data is never in the build or the package. |

| This repository provides | |
| --- | --- |
| `src/`, `include/` | the decompiled game, with its annotation lines |
| `enhancements/hooks/` | the hook sets applied to `src/` |
| `enhancements/port/win32/link/` | the link data: which name stands for which original address (`aliases.tsv`, `defined.tsv`), which units are linked (`units.tsv`), and `SOURCE` (the decomp revision and the hash of `src/` + `include/` it was made for); for the native 64-bit build's bridge (`port/game_link_report.py`) also `names_cur.json` (names by original address) and `msvc_demangled.tsv` (the MSVC names spelled out, for machines without `llvm-undname`) |
| `enhancements/port/winlink.py`, `port/win32/coff.py`, `port/win32/msvc71.sh` | the link, a COFF reader / writer, the runner for MSVC's programs |
| `net/RtimeStub.cpp`, `port/win32/GlExtLoader.cpp`, `port/win32/EhCompat.cpp`, `port/win32/HookBridge.cpp` | our replacements for the third-party code of the original link, and the bridge to `pmr_enh.dll` |
| everything else under `enhancements/` | `pmr_enh.dll`, `pmr_import`, this packaging |

```bash
mingw32-cmake -S enhancements -B build/enh32 -G Ninja -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF -DPMR_ENH_DEVELOPER=OFF
ninja -C build/enh32 pmr_enh_dll
mingw32-cmake -S enhancements -B build/imp32 -G Ninja -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF \
    "-DCMAKE_EXE_LINKER_FLAGS=-static -static-libgcc -static-libstdc++"
ninja -C build/imp32 pmr_import                                  # optional, for the package
WINE=/path/to/wine WINEPREFIX=$HOME/.wine-pmr \
enhancements/packaging/windows/build_x86.sh --msvc <folder with Vc7/> --libs <import libraries> \
    --dll-dir build/enh32 [--developer]
enhancements/packaging/windows/package_x86.sh --exe build/pmr-x86/PMR.exe --dll build/enh32/pmr_enh.dll \
    --sdl3 <SDL3.dll> --sdl3-license <SDL3 LICENSE.txt> --import build/imp32/pmr_import.exe --strip
```

The script makes a release build by default (`PMR_ENH_DEVELOPER=0` in the game objects; the DLL must be
configured the same way). `--developer` turns on the test tools: scripted input, the probe, audio capture,
the audio voice log and the HUD log. Its steps:

1. `src/` and `include/` with every hook set of `hooks/hooks.py` applied. The hooks find their functions by
   the `// FUNCTION: PMR 0x...` annotation lines;
2. clang-cl of every unit, then `HookBridge.obj` and `winlink.py extra`;
3. `pmr_enh.lib` from the DLL's `.def` file (`lib.exe`);
4. `winlink.py link` with the link data, MSVC 7.1's `link.exe` and `libcmt.lib`.

Before step 1 it checks that `port/win32/link/SOURCE` names the hash of this `src/` and `include/`: the link
data belongs to one export of the source, and after a change of `src/` it has to be made again.

**The link data** is generated, not written by hand. The game's code uses many names for one function or global
(local views and stand-ins, `?Get@C433720_Src@@...`), and only the original executable says which address each of
them means. The decomp's maintainers learn that by linking the matching cl 13.10 build and comparing every
matching function's relocations with the original `PMR.exe` (`data_audit.py source`), and publish the result
with every export of `src/` (decomp `scripts/publish/export.sh linkdata`). It holds names, original addresses and
unit names only, the same kind of information as the annotation lines; no bytes of the game. The annotations
alone cannot replace it: they record where each *definition* is (2,081 of the 2,085 addresses), but none of the
2,085 *names used* for them.

To build other source, for example a decomp checkout, pass `--src <tree> --link-data <dir>` with link data
made for that tree (`export.sh clean REV && export.sh linkdata`, or the output folder of the decomp's
`data_audit.py source` run on it).

The packaged `PMR.exe` holds no bytes of the original executable. Sony's RTIME and ATI's loader are
replaced (`net/RtimeStub.cpp`, `port/win32/GlExtLoader.cpp`), FMOD 3 is replaced by our mixer, and
without `--res` the exe has no resources.

## Linux (AppImage)

```bash
CC=clang CXX=clang++ APPIMAGETOOL=... APPIMAGE_RUNTIME=... \
packaging/linux/build_appimage.sh --game --sdl3-src ~/src/SDL3-3.4.20   # the release: the game, SDL3 static
packaging/linux/build_appimage.sh                     # the setup program PMR alone, distribution SDL3 (linuxdeploy)
packaging/linux/build_appimage.sh --sdl3-src ~/src/SDL3-3.4.16   # PMR alone, SDL3 static
```

`--game` puts the game (`pmr_game`, built with clang: gcc refuses the game units' anonymous aggregates) in
as `usr/bin/PMR`; `--developer` adds the test tools for test runs. With a static SDL3 the script uses
appimagetool alone (nothing to bundle), so linuxdeploy is not needed.

One-time tool install (the script itself downloads nothing):

1. `linuxdeploy`: from https://github.com/linuxdeploy/linuxdeploy/releases download
   `linuxdeploy-x86_64.AppImage` (or `-aarch64`), `chmod +x`, put it on the PATH as `linuxdeploy`
   (e.g. `~/.local/bin/linuxdeploy`) or set `LINUXDEPLOY=/path/to/it`.
2. Optional fallback, `appimagetool` from https://github.com/AppImage/appimagetool/releases, same
   way (`APPIMAGETOOL=`). linuxdeploy brings its own, so this is only needed without linuxdeploy.
3. Optional, the AppImage runtime `runtime-x86_64` from
   https://github.com/AppImage/type2-runtime/releases, pointed at with `APPIMAGE_RUNTIME=`: without it
   appimagetool (also the copy inside linuxdeploy) downloads the runtime on every run.
4. Without FUSE (containers, some distributions) run with `APPIMAGE_EXTRACT_AND_RUN=1`.

The CMake install tree (`DESTDIR=AppDir`, prefix `/usr`) holds `usr/bin/PMR`,
`usr/share/applications/pmr.desktop` (from `linux/pmr.desktop.in`) and
`usr/share/icons/hicolor/256x256/apps/pmr.png`; linuxdeploy adds the shared libraries (SDL3 when
not static) and `AppRun`. With appimagetool alone (`linux/AppRun`) no shared library is bundled: the
AppImage then needs the system's SDL3 unless SDL3 is static (`--sdl3-src`). linuxdeploy's own `strip`
cannot read current distributions' libraries (`.relr.dyn` sections), so the script sets `NO_STRIP=1`
(set `NO_STRIP=` to strip). Build on the oldest distribution to support (glibc is not bundled).

`--sdl3-src` builds SDL3 with its default Linux back ends, so it needs SDL's build dependencies
(https://wiki.libsdl.org/SDL3/README-linux#build-dependencies: X11 incl. Xcursor / Xi / Xrandr / Xss /
Xfixes, Wayland, xkbcommon, libdecor, PipeWire / PulseAudio / ALSA, udev, dbus); an SDL3 without X11 and
Wayland could not open a window on a desktop, so the script does not switch them off. The static SDL3
loads its back ends (X11 / Wayland / libdecor, ALSA / PulseAudio / PipeWire, KMSDRM, libusb) with `dlopen`
at run time, so the AppImage needs none of them installed to start, only the one it uses.

Checked on Linux (Fedora 45, x86_64, gcc 16 and clang 23; system SDL3-devel 3.4.20; linuxdeploy
1-alpha-20251107-1, appimagetool 1.9.1): `PMR-x86_64.AppImage` builds with linuxdeploy (2.7 MB, bundles
`libSDL3.so.0`) and with appimagetool alone (1.3 MB), and starts into the setup screen (dummy video
driver; no desktop session was available). With `--sdl3-src` (SDL 3.4.20 release source, every Linux
back end on): 3.0 MB, `PMR` depends only on glibc, libm, libstdc++ and libgcc_s (`ldd`; no libSDL3), and it
starts into the setup screen with the dummy and offscreen video drivers.

## CMake options and targets

| | |
| --- | --- |
| `PMR` | the packaged program (`MACOSX_BUNDLE` / `WIN32`) |
| `pmr_make_icon`, `pmr_icon` | the icon drawer and its outputs (`icon_*.png`, `PMR.ico`, `PMR.iconset`, `PMR.icns`) |
| `PMR_ENH_STATIC_SDL3` | link SDL3 statically (needs `SDL3::SDL3-static`, i.e. SDL3 built with `SDL_STATIC=ON`) |
| `PMR_APP_NAME`, `PMR_BUNDLE_ID`, `PMR_APP_VERSION` | metadata |
| `cpack` | convenience ZIP / TGZ of the install tree; the release files come from the scripts above |

## First launch

No manifest in the user-data folder → setup screen; manifest present → game. Details, the
manifest and the user-data layout: [setup/README.md](../setup/README.md).
