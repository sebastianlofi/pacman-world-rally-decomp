#!/bin/sh
# Builds a versioned Linux AppImage with --game, otherwise PMR-x86_64.AppImage (or the machine's architecture). No game data: the setup screen
# imports the player's copy on first launch into ~/.local/share/Pac-Man World Rally.
#
#   packaging/linux/build_appimage.sh [--build <dir>] [--sdl3-src <SDL3 source dir>] [--game] [--developer]
#
# --game        the AppImage runs the game: pmr_game (game.cmake: the decomp's units of this repository with the
#               hooks, the enhancement libraries; this repository must be a git checkout) instead of the
#               setup-screen program alone. With --sdl3-src it needs no shared library but the C / C++ runtime.
# --developer   the test tools in (PMR_ENH_DEVELOPER=ON: scripted input, probes, logs): test runs only.
#
# Tools (one-time install; this script never downloads anything):
#   linuxdeploy    https://github.com/linuxdeploy/linuxdeploy/releases  (linuxdeploy-<arch>.AppImage)
#   appimagetool   https://github.com/AppImage/appimagetool/releases    (used by linuxdeploy's output
#                  step; linuxdeploy bundles its own copy, so appimagetool alone is the fallback)
# Put them on the PATH (chmod +x, e.g. ~/.local/bin/linuxdeploy) or point LINUXDEPLOY /
# APPIMAGETOOL at them. On systems without FUSE run them with APPIMAGE_EXTRACT_AND_RUN=1.
# The AppImage runtime (the small loader at the front of the file): both tools download it from
# https://github.com/AppImage/type2-runtime/releases on every run unless APPIMAGE_RUNTIME points at a
# local copy (runtime-<arch> from that page, fetched once).
#
# SDL3: the distribution's (libsdl3-dev / SDL3-devel; linuxdeploy copies libSDL3.so into the
# AppImage), or --sdl3-src DIR to link a static SDL3 built from a local source tree. Build on the
# oldest distribution you want to support (glibc is not bundled).
set -eu

here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../.." && pwd)
build="$src/../build/pkg-linux"
sdl3src=""
game=0
dev=OFF
while [ $# -gt 0 ]; do
    case "$1" in
        --build) build=$2; shift 2 ;;
        --sdl3-src) sdl3src=$2; shift 2 ;;
        --game) game=1; shift ;;
        --developer) dev=ON; shift ;;
        *) echo "unknown option $1" >&2; exit 2 ;;
    esac
done
mkdir -p "$build"
build=$(cd "$build" && pwd)
jobs=${PMR_JOBS:-$(nproc 2>/dev/null || echo 4)}

ld=${LINUXDEPLOY:-$(command -v linuxdeploy || command -v linuxdeploy-"$(uname -m)".AppImage || true)}
ait=${APPIMAGETOOL:-$(command -v appimagetool || command -v appimagetool-"$(uname -m)".AppImage || true)}
if [ -z "$ld" ] && [ -z "$ait" ]; then
    echo "error: neither linuxdeploy nor appimagetool found (see the header of this script for the one-time install)" >&2
    exit 1
fi

runtime=""
if [ -n "${APPIMAGE_RUNTIME:-}" ]; then
    runtime=$(cd "$(dirname "$APPIMAGE_RUNTIME")" && pwd)/$(basename "$APPIMAGE_RUNTIME")
fi

extra=""
if [ -n "$sdl3src" ]; then
    cmake -S "$sdl3src" -B "$build/sdl3" -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF \
          -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_INSTALL_PREFIX="$build/sdl3-install" >/dev/null
    cmake --build "$build/sdl3" -j "$jobs" >/dev/null
    cmake --install "$build/sdl3" >/dev/null
    extra="-DPMR_ENH_STATIC_SDL3=ON"
fi
sdl3dir="$build/sdl3-install/lib/cmake/SDL3"
[ -d "$sdl3dir" ] || sdl3dir="$build/sdl3-install/lib64/cmake/SDL3"

if [ "$game" = 1 ]; then
    repo=$(cd "$src/.." && pwd)
    git -C "$repo" rev-parse --verify -q "HEAD^{commit}" >/dev/null || { echo "error: --game needs $repo as a git checkout" >&2; exit 1; }
    # shellcheck disable=SC2086
    cmake -S "$src" -B "$build/enh" -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF -DCMAKE_INSTALL_PREFIX=/usr \
          -DPMR_GAME=ON -DPMR_DECOMP="$repo" -DPMR_DECOMP_REF=HEAD -DPMR_ENH_DEVELOPER=$dev $extra \
          ${sdl3src:+"-DSDL3_DIR=$sdl3dir"} > "$build/configure.log" 2>&1 || { tail -20 "$build/configure.log" >&2; exit 1; }
    # the first link of a fresh folder fails (no bridge yet); pmr_game_report writes it, the re-configure takes it
    cmake --build "$build/enh" --target pmr_game -j "$jobs" > "$build/build1.log" 2>&1 || true
    cmake --build "$build/enh" --target pmr_game_report > "$build/report.log" 2>&1 || { tail -20 "$build/report.log" >&2; exit 1; }
    cmake "$build/enh" > "$build/reconfigure.log" 2>&1
    cmake --build "$build/enh" --target pmr_game PMR -j "$jobs" > "$build/build2.log" 2>&1 || { tail -30 "$build/build2.log" >&2; exit 1; }
else
    # shellcheck disable=SC2086
    cmake -S "$src" -B "$build/enh" -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF -DCMAKE_INSTALL_PREFIX=/usr $extra \
          ${sdl3src:+"-DSDL3_DIR=$sdl3dir"} >/dev/null
    cmake --build "$build/enh" --target PMR -j "$jobs" >/dev/null
fi
rm -rf "$build/AppDir"
DESTDIR="$build/AppDir" cmake --install "$build/enh" >/dev/null
if [ "$game" = 1 ]; then
    cp "$build/enh/pmr_game" "$build/AppDir/usr/bin/PMR"
fi

cd "$build"
image="PMR-$(uname -m).AppImage"
if [ "$game" = 1 ] && [ "$dev" = OFF ]; then
    version=$(awk -F'"' '/^set\(PMR_APP_VERSION / {print $2; exit}' "$src/packaging/Packaging.cmake")
    : "${version:?Missing PMR_APP_VERSION}"
    image="PacManWorldRally-$version-Linux-$(uname -m).AppImage"
fi
if [ -n "$ld" ] && { [ -z "$sdl3src" ] || [ -z "$ait" ]; }; then
    # linuxdeploy copies the shared libraries PMR needs (SDL3 unless static), writes AppRun and
    # builds the AppImage. Its bundled strip predates .relr.dyn sections (current Fedora / Arch
    # libraries: "unknown type [0x13] section"), so stripping is off unless NO_STRIP is set to "".
    if [ -n "$runtime" ]; then
        LDAI_RUNTIME_FILE=$runtime
        export LDAI_RUNTIME_FILE
    fi
    NO_STRIP=${NO_STRIP-1} OUTPUT="$image" "$ld" --appdir AppDir --executable AppDir/usr/bin/PMR \
          --desktop-file AppDir/usr/share/applications/pmr.desktop \
          --icon-file AppDir/usr/share/icons/hicolor/256x256/apps/pmr.png --output appimage
else
    # appimagetool alone (also with a static SDL3: nothing to bundle): AppDir needs AppRun, the .desktop file and
    # the icon at its root.
    cp "$here/AppRun" AppDir/AppRun
    chmod +x AppDir/AppRun
    cp AppDir/usr/share/applications/pmr.desktop AppDir/
    cp AppDir/usr/share/icons/hicolor/256x256/apps/pmr.png AppDir/
    ARCH=$(uname -m) "$ait" ${runtime:+--runtime-file "$runtime"} AppDir "$image"
fi
ls -la "$build"/*.AppImage
