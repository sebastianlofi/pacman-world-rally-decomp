#!/bin/bash
# Packages today's enhanced Windows build (32-bit x86): the game rebuilt from the decomp source with the
# enhancement hooks (PMR.exe, clang-cl + MSVC 7.1 link, port/winlink.py), the enhancement library
# (pmr_enh.dll, MinGW i686, CMake target pmr_enh_dll), SDL3.dll and, optionally, the pmr_import command-line
# importer. The player adds their own copy of the game on the first start ("Add your game" setup screen).
#
#   packaging/windows/package_x86.sh --exe PMR.exe --dll pmr_enh.dll --sdl3 SDL3.dll --sdl3-license LICENSE.txt \
#                                    [--import pmr_import.exe] [--version 0.1] [--out DIR] [--strip]
#
# Output: DIR/PMR-enhanced-win32-<version>/ and DIR/PMR-enhanced-win32-<version>.zip (default DIR: build/pkg-win32
# next to the repository). Never game data: the script refuses
#   - any input or staged file with a game-data extension (.xpc, .ogg, .bik, .xmv, .wav, .ini, .sav) or the
#     game's own libraries (fmod.dll, binkw32.dll, mss32.dll);
#   - a PMR.exe that is the retail executable (SHA-256 listed below) or that does not import pmr_enh.dll
#     (any other PMR.exe is not ours), or that imports fmod.dll (the enhanced build replaces FMOD 3);
#   - a pmr_enh.dll / SDL3.dll / pmr_import.exe that needs MinGW's runtime DLLs (they are not packaged);
#   - a staged folder holding anything but the files listed in ALLOWED.
# --strip removes the debug information from the packaged MinGW binaries (pmr_enh.dll, pmr_import.exe; STRIP=
# names the tool, default i686-w64-mingw32-strip): a debug build of pmr_enh.dll is ~40 MB, stripped a few MB.
# Checked with objdump when one is on the PATH (i686-w64-mingw32-objdump, llvm-objdump or objdump).
set -euo pipefail

RETAIL_SHA256="a017c5ec378b83474f57f496638f3a4d144add1f54f314e0d1e120fcac923f4c"   # PMR.exe, PC release (1.0)
ALLOWED="PMR.exe pmr_enh.dll SDL3.dll pmr_import.exe README.txt LICENSE-SDL3.txt"
GAME_EXT='\.(xpc|ogg|bik|xmv|wav|ini|sav)$'
GAME_LIBS='^(fmod|binkw32|mss32)\.dll$'

here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../../.." && pwd)"
exe= dll= sdl3= lic= imp= version=0.1 out="$repo/../build/pkg-win32" strip=0
while [ $# -gt 0 ]; do
  case "$1" in
    --exe) exe="$2"; shift 2 ;;
    --dll) dll="$2"; shift 2 ;;
    --sdl3) sdl3="$2"; shift 2 ;;
    --sdl3-license) lic="$2"; shift 2 ;;
    --import) imp="$2"; shift 2 ;;
    --version) version="$2"; shift 2 ;;
    --out) out="$2"; shift 2 ;;
    --strip) strip=1; shift ;;
    *) sed -n '2,/^set -euo/p' "$0" | sed '$d'; exit 2 ;;
  esac
done
die() { echo "package_x86: $*" >&2; exit 1; }
[ -n "$exe" ] && [ -n "$dll" ] && [ -n "$sdl3" ] && [ -n "$lic" ] || { sed -n '2,/^set -euo/p' "$0" | sed '$d'; exit 2; }
for f in "$exe" "$dll" "$sdl3" "$lic" ${imp:+"$imp"}; do
  [ -f "$f" ] || die "missing $f"
  b="$(basename "$f" | tr 'A-Z' 'a-z')"
  if echo "$b" | grep -Eq "$GAME_EXT" || echo "$b" | grep -Eq "$GAME_LIBS"; then die "refused: $f is game data"; fi
done

sha256() { if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1; else shasum -a 256 "$1" | cut -d' ' -f1; fi; }
[ "$(sha256 "$exe")" != "$RETAIL_SHA256" ] || die "refused: $exe is the retail PMR.exe (game file)"
od=""
for t in i686-w64-mingw32-objdump llvm-objdump objdump /opt/homebrew/opt/llvm/bin/llvm-objdump; do
  if command -v "$t" >/dev/null 2>&1; then od="$t"; break; fi
done
if [ -n "$od" ]; then
  imports="$("$od" -p "$exe" 2>/dev/null | sed -n 's/.*DLL Name: //p' | tr 'A-Z' 'a-z')"
  echo "$imports" | grep -qx "pmr_enh.dll" || die "refused: $exe does not import pmr_enh.dll (not the enhanced build)"
  ! echo "$imports" | grep -qx "fmod.dll" || die "refused: $exe imports fmod.dll (not the enhanced build)"
  "$od" -p "$dll" 2>/dev/null | sed -n 's/.*DLL Name: //p' | tr 'A-Z' 'a-z' | grep -qx "sdl3.dll" \
    || die "refused: $dll does not import SDL3.dll (not pmr_enh.dll)"
  # MinGW's runtime DLLs are not packaged: every MinGW binary links it statically (-static)
  for f in "$dll" "$sdl3" ${imp:+"$imp"}; do
    if "$od" -p "$f" 2>/dev/null | sed -n 's/.*DLL Name: //p' | grep -Eiq '^lib(gcc|stdc\+\+|winpthread)'; then
      die "refused: $f needs MinGW's runtime DLLs: link it with -static -static-libgcc -static-libstdc++"
    fi
  done
  echo "imports checked with $od: $(echo $imports)"
else
  echo "warning: no objdump on the PATH: the import checks were skipped" >&2
fi

name="PMR-enhanced-win32-$version"
stage="$out/$name"
rm -rf "$stage" "$out/$name.zip"; mkdir -p "$stage"
cp "$exe" "$stage/PMR.exe"; cp "$dll" "$stage/pmr_enh.dll"; cp "$sdl3" "$stage/SDL3.dll"
cp "$lic" "$stage/LICENSE-SDL3.txt"
[ -z "$imp" ] || cp "$imp" "$stage/pmr_import.exe"
if [ "$strip" = 1 ]; then
  st="${STRIP:-i686-w64-mingw32-strip}"
  command -v "$st" >/dev/null || die "no $st for --strip"
  "$st" --strip-debug "$stage/pmr_enh.dll"; [ -z "$imp" ] || "$st" --strip-debug "$stage/pmr_import.exe"
fi
cat > "$stage/README.txt" <<EOF
Pac-Man World Rally, enhanced PC build ($name)
==============================================

This folder contains no game data. You need your own copy of the PC release of Pac-Man World Rally
(the folder with PMR.exe and its .xpc files).

Install
  1. Unzip this folder anywhere (it does not have to be the game folder; do not overwrite the game's PMR.exe).
  2. Start PMR.exe. The first start shows the "Add your game" screen: choose your game folder (the one with the
     .xpc files) and "Import and play". The files are copied to your user-data folder
     (%APPDATA%\\Pac-Man World Rally); every later start goes straight to the game.
     Without the screen: pmr_import.exe import "%APPDATA%\\Pac-Man World Rally" "C:\\path\\to\\your\\game"
  3. Settings: %APPDATA%\\Pac-Man World Rally\\enhancements.ini (written on the first start; Options menu in game).
     Saves from the original's documents folder are copied over on the first start.

Uninstall: delete this folder and %APPDATA%\\Pac-Man World Rally.

Files: PMR.exe (the game, rebuilt from the decompiled source with the enhancements), pmr_enh.dll (the
enhancements: SDL3 window / input / audio, the setup screen), SDL3.dll (zlib licence: LICENSE-SDL3.txt),
pmr_import.exe (optional command-line importer).
EOF

# Final guard: the staged folder holds exactly the allowed files.
for f in "$stage"/*; do
  b="$(basename "$f")"
  case " $ALLOWED " in *" $b "*) ;; *) die "refused: unexpected file $b in the package" ;; esac
done
if command -v zip >/dev/null; then
  (cd "$out" && zip -qr "$name.zip" "$name")
else
  python3 -I -c 'import shutil, sys; shutil.make_archive(sys.argv[1], "zip", sys.argv[2], sys.argv[3])' \
    "$out/$name" "$out" "$name"
fi
echo "packaged: $out/$name.zip"
(cd "$stage" && for f in *; do printf '  %-16s %9d  %s\n' "$f" "$(wc -c < "$f")" "$(sha256 "$f")"; done)
