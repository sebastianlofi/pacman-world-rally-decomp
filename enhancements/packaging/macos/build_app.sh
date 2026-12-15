#!/bin/sh
# Builds "Pac-Man World Rally Enhanced Port.app" (macOS), ad-hoc signed. No game data goes into the app: the setup
# screen imports the player's copy on first launch.
#
#   packaging/macos/build_app.sh --game --sdl3-src <SDL3 source dir> [--build <dir>] [--arch "arm64 x86_64"]
#                                [--developer] [--dmg <file>|auto]            the release: the game, universal, one .dmg
#   packaging/macos/build_app.sh [--sdl3-src <SDL3 source dir>] [--build <dir>] [--native]
#                                                                        the setup-screen program PMR alone
#
# --game         the app runs the game: pmr_game (game.cmake: the decomp's units of this repository with the hooks,
#                the enhancement libraries) is built once per architecture of --arch (default "arm64 x86_64"), in
#                its own build folder each (the link report reads one architecture's objects), and the slices are
#                joined with lipo. The bundle (Info.plist, icon) is the PMR target's. Needs this repository as a git
#                checkout (game_tree.py takes src/ and include/ at --decomp-ref, default HEAD).
# --developer    the test tools in (PMR_ENH_DEVELOPER=ON: scripted input, probes, logs): for test runs, never for
#                release.
# --dmg FILE     also write FILE: a compressed disk image (UDZO) holding the app and a link to /Applications.
# --sdl3-src DIR a local SDL3 source tree (a release tarball or git checkout you fetched yourself; this script never
#                downloads anything). It is built static for the architectures of --arch (deployment target 11.0),
#                so the app has no SDL3 dylib at all.
#                Without it the SDL3 that CMake finds (e.g. Homebrew) is used and its dylib is copied into
#                Contents/Frameworks; Homebrew's SDL3 is single-architecture, so the app is built for this Mac's
#                architecture only (a warning says so); --native forces that.
#
# Signing: ad-hoc ("codesign -s -"). Gatekeeper on other Macs still warns for an ad-hoc app;
# distributing without that warning needs an Apple Developer ID certificate, then
#   codesign --force --deep --options runtime --timestamp -s "Developer ID Application: <name>" <app>
#   xcrun notarytool submit <dmg> --apple-id <id> --team-id <team> --password <app-password> --wait
#   xcrun stapler staple <dmg>
set -eu

here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../.." && pwd)            # enhancements/
repo=$(cd "$src/.." && pwd)
build="$src/../build/pkg-macos"
sdl3src=""
native=0
game=0
dev=OFF
dmg=""
ref=HEAD
archs_arg=""
while [ $# -gt 0 ]; do
    case "$1" in
        --sdl3-src) sdl3src=$2; shift 2 ;;
        --build) build=$2; shift 2 ;;
        --native) native=1; shift ;;
        --game) game=1; shift ;;
        --developer) dev=ON; shift ;;
        --dmg) dmg=$2; shift 2 ;;
        --arch) archs_arg=$2; shift 2 ;;
        --decomp-ref) ref=$2; shift 2 ;;
        *) echo "unknown option $1" >&2; exit 2 ;;
    esac
done
mkdir -p "$build"
build=$(cd "$build" && pwd)
jobs=${PMR_JOBS:-$(sysctl -n hw.ncpu)}
app_name="Pac-Man World Rally Enhanced Port"   # PMR_APP_NAME: the bundle and its executable

# The architectures: --arch, else universal with a static SDL3, else this Mac's.
if [ -n "$archs_arg" ]; then
    archs=$archs_arg
elif [ -n "$sdl3src" ]; then
    archs="arm64 x86_64"
else
    archs=$(uname -m)
    lib=$(ls /opt/homebrew/lib/libSDL3.dylib /usr/local/lib/libSDL3.dylib 2>/dev/null | head -1 || true)
    if [ "$native" = 0 ] && [ "$game" = 0 ] && [ -n "$lib" ] && lipo -info "$lib" | grep -q "x86_64" && lipo -info "$lib" | grep -q "arm64"; then
        echo "== SDL3 dylib is universal: $lib"
        archs="arm64 x86_64"
    else
        echo "warning: SDL3 is not universal; building for $archs only (use --sdl3-src for a universal app)" >&2
    fi
fi
cmake_archs=$(echo $archs | tr ' ' ';')

cmake_extra=""
if [ -n "$sdl3src" ]; then
    echo "== SDL3 (static; $archs) from $sdl3src"
    cmake -S "$sdl3src" -B "$build/sdl3" -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF \
          -DCMAKE_OSX_ARCHITECTURES="$cmake_archs" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_INSTALL_PREFIX="$build/sdl3-install" >/dev/null
    cmake --build "$build/sdl3" -j "$jobs" >/dev/null
    cmake --install "$build/sdl3" >/dev/null
    cmake_extra="-DPMR_ENH_STATIC_SDL3=ON"
fi
# (the folder may hold spaces: passed on its own, quoted; SDL3_DIR so that no other SDL3, e.g. Homebrew's, is taken)
sdl3dir=OFF
[ -n "$sdl3src" ] && sdl3dir="$build/sdl3-install/lib/cmake/SDL3"

if [ "$game" = 1 ]; then
    git -C "$repo" rev-parse --verify -q "$ref^{commit}" >/dev/null || { echo "error: --game needs $repo as a git checkout ($ref)" >&2; exit 1; }
    first=""
    for a in $archs; do
        b="$build/game-$a"
        echo "== configure the game ($a, PMR_ENH_DEVELOPER=$dev)"
        # shellcheck disable=SC2086
        cmake -S "$src" -B "$b" -DPMR_GAME=ON -DPMR_DECOMP="$repo" -DPMR_DECOMP_REF="$ref" -DCMAKE_BUILD_TYPE=Release \
              -DPMR_ENH_TESTS=OFF -DPMR_ENH_DEVELOPER=$dev -DCMAKE_OSX_ARCHITECTURES="$a" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
              -DPMR_APP_NAME="$app_name" $cmake_extra ${sdl3src:+"-DSDL3_DIR=$sdl3dir"} > "$b-configure.log" 2>&1 || { tail -20 "$b-configure.log" >&2; exit 1; }
        echo "== build the game ($a): objects, link report and bridge, program"
        # The first link of a fresh folder fails (no bridge yet); pmr_game_report writes the bridge, the second
        # configure picks it up (game.cmake).
        cmake --build "$b" --target pmr_game -j "$jobs" > "$b-build1.log" 2>&1 || true
        cmake --build "$b" --target pmr_game_report > "$b-report.log" 2>&1 || { tail -20 "$b-report.log" >&2; exit 1; }
        cmake "$b" > "$b-reconfigure.log" 2>&1
        cmake --build "$b" --target pmr_game PMR -j "$jobs" > "$b-build2.log" 2>&1 || { tail -30 "$b-build2.log" >&2; exit 1; }
        [ -x "$b/pmr_game" ] || { echo "error: $b/pmr_game not built" >&2; exit 1; }
        [ -n "$first" ] || first=$b
    done
    rm -rf "$build/out"
    mkdir -p "$build/out"
    app="$build/out/$app_name.app"
    ditto "$first/$app_name.app" "$app"
    exe="$app/Contents/MacOS/$app_name"
    rm -f "$exe"
    set --
    for a in $archs; do set -- "$@" "$build/game-$a/pmr_game"; done
    lipo -create "$@" -output "$exe"
    chmod 755 "$exe"
    # the game links the libraries CMake found by absolute path: a Homebrew SDL3 goes into Frameworks (below)
    for rp in $(otool -l "$exe" | awk '/LC_RPATH/{f=1} f && $1=="path"{print $2; f=0}'); do
        case "$rp" in @*) ;; *) install_name_tool -delete_rpath "$rp" "$exe" ;; esac
    done
else
    echo "== configure ($archs)"
    # shellcheck disable=SC2086
    cmake -S "$src" -B "$build/enh" -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF \
          -DCMAKE_OSX_ARCHITECTURES="$cmake_archs" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DPMR_APP_NAME="$app_name" $cmake_extra ${sdl3src:+"-DSDL3_DIR=$sdl3dir"} >/dev/null
    echo "== build"
    cmake --build "$build/enh" --target PMR -j "$jobs" >/dev/null
    app="$build/enh/$app_name.app"
    exe="$app/Contents/MacOS/$app_name"
fi
[ -x "$exe" ] || { echo "error: $exe not built" >&2; exit 1; }

# Bundle every non-system dylib the program links (only the SDL3 dylib when not static).
mkdir -p "$app/Contents/Frameworks"
otool -L "$exe" | grep '^[[:space:]]' | awk '{print $1}' | sort -u | while read -r dep; do
    case "$dep" in
        /usr/lib/*|/System/*|@*|"$exe"*) continue ;;
    esac
    name=$(basename "$dep")
    echo "== bundling $name"
    cp -L "$dep" "$app/Contents/Frameworks/$name"
    chmod u+w "$app/Contents/Frameworks/$name"
    install_name_tool -id "@rpath/$name" "$app/Contents/Frameworks/$name"
    install_name_tool -change "$dep" "@rpath/$name" "$exe"
done
if [ -n "$(ls "$app/Contents/Frameworks")" ] && ! otool -l "$exe" | grep -q "@executable_path/../Frameworks"; then
    install_name_tool -add_rpath "@executable_path/../Frameworks" "$exe"
fi
rmdir "$app/Contents/Frameworks" 2>/dev/null || true

echo "== ad-hoc signing"
codesign --force --deep -s - "$app"
codesign --verify --deep --strict "$app"
lipo -info "$exe"

if [ "$game" = 0 ]; then
    zip="$build/Pac-Man-World-Rally-Enhanced-Port-macOS.zip"
    rm -f "$zip"
    ditto -c -k --keepParent "$app" "$zip"
    echo "   zip: $zip"
fi
if [ "$game" = 1 ] && [ "$dev" = OFF ] && [ -z "$dmg" ]; then dmg=auto; fi
if [ "$dmg" = auto ]; then
    version=$(awk -F'"' '/^set\(PMR_APP_VERSION / {print $2; exit}' "$src/packaging/Packaging.cmake")
    : "${version:?Missing PMR_APP_VERSION}"
    arch=$(lipo -archs "$exe")
    case "$arch" in
        "arm64 x86_64"|"x86_64 arm64") arch=universal ;;
    esac
    dmg="$build/PacManWorldRally-$version-macOS-$arch.dmg"
fi
if [ -n "$dmg" ]; then
    # drag-to-install layout: the app and a link to /Applications, compressed (UDZO)
    stage="$build/dmg-stage"
    rm -rf "$stage"
    mkdir -p "$stage"
    ditto "$app" "$stage/$app_name.app"
    ln -s /Applications "$stage/Applications"
    rm -f "$dmg"
    hdiutil create -quiet -volname "Pac-Man World Rally" -srcfolder "$stage" -fs HFS+ -format UDZO -ov "$dmg"
    rm -rf "$stage"
    hdiutil verify -quiet "$dmg"
    echo "   dmg: $dmg"
fi
echo "== done: $app"
