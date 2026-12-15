#!/bin/bash
# Builds the enhanced Windows x86 PMR.exe from this repository: the decompiled game (src/, include/) with the
# enhancement hooks, compiled with clang-cl (MSVC ABI) and linked with MSVC 7.1's link.exe against pmr_enh.dll.
# A release build by default (PMR_ENH_DEVELOPER=0: no scripted input, probe, audio capture or HUD log);
# --developer for the test tools. Needs no decomp checkout and no game files.
#
#   enhancements/packaging/windows/build_x86.sh --msvc DIR --libs DIR --dll-dir DIR [--out DIR] [--developer]
#                                               [--jobs N] [--src ROOT --link-data DIR] [--from clang]
#                                               [--embed-dll] [--res FILE]
#
#   --msvc DIR      YOUR MSVC 7.1 (Visual C++ .NET 2003): the folder holding Vc7/bin (link.exe, lib.exe, undname.exe
#                   and their DLLs), Vc7/include and Vc7/lib (libcmt.lib, oldnames.lib). Also MSVC71=DIR.
#   --libs DIR      YOUR Windows import libraries: ws2_32, dinput8, dxguid, kernel32, gdi32, opengl32, user32, winmm,
#                   ole32 (+ advapi32, glu32, shell32, uuid when present), e.g. from the Platform SDK of Visual Studio
#                   .NET 2003 or the Windows Server 2003 SP1 DDK (3790.1830). Also MSVC71_LIBS=DIR.
#   --dll-dir DIR   a MinGW build of pmr_enh.dll with its pmr_enh_exports.def, of the same flavour:
#                     mingw32-cmake -S enhancements -B build/enh32 -G Ninja -DCMAKE_BUILD_TYPE=Release \
#                                   -DPMR_ENH_TESTS=OFF -DPMR_ENH_DEVELOPER=OFF      (ON with --developer)
#                     ninja -C build/enh32 pmr_enh_dll
#   --out DIR       work and output folder (default: build/pmr-x86 in this repository); DIR/PMR.exe at the end
#   --src ROOT      the source tree (its src/ and include/; default: this repository) and
#   --link-data DIR the names-by-original-address list for it (default: enhancements/port/win32/link, made by the
#                   decomp's scripts/publish/export.sh linkdata for this repository's src/). The two must belong
#                   together: the script compares the tree's hash with LINKDATA/SOURCE and stops if they differ.
#   --from clang    start at the clang-cl step (the hooked tree of an earlier run kept)
#   --embed-dll     one file: pmr_enh.dll goes into PMR.exe as data and is loaded from memory before the game's first
#                   constructor (port/win32/EmbeddedDll.c, embed_dll.py) instead of being imported. The DLL must
#                   depend on Windows' own DLLs only: SDL3 static (-DPMR_ENH_STATIC_SDL3=ON with a static SDL3 for
#                   i686 MinGW) and the MinGW runtime static (as win32dll.cmake links it).
#   --res FILE      a compiled resource file (.res: icon, version information; make_res.sh) linked into PMR.exe
# Environment: CLANG_CL (clang-cl, default from the PATH), WINE / WINEPREFIX (Linux, macOS: the wine that runs
# MSVC's programs; a prefix of its own is best), CROSSOVER_BOTTLE (macOS CrossOver instead of WINE).
#
# Steps: tree = src/ + include/ with every hook set of enhancements/hooks/hooks.py applied; clang-cl of every unit
# (port/winlink.py's flags + /Ob0 /arch:IA32); HookBridge.obj; winlink.py extra (RtimeStub, GlExtLoader, EhCompat);
# pmr_enh.lib from the .def (lib.exe); winlink.py link. Then packaging/windows/package_x86.sh makes the zip. No game
# bytes go into PMR.exe (packaging/README.md).
set -euo pipefail
ENH="$(cd "$(dirname "$0")/../.." && pwd)"
REPO="$(cd "$ENH/.." && pwd)"
msvc="${MSVC71:-}" libs="${MSVC71_LIBS:-}" dlldir= src="$REPO" linkdata="$ENH/port/win32/link" out="$REPO/build/pmr-x86"
dev=0 jobs=8 from=tree embed=0 res=
usage() { sed -n '2,/^set -euo/p' "$0" | sed '$d'; exit 2; }
absdir() { (cd "$1" 2>/dev/null && pwd) || { echo "build_x86: no folder $1" >&2; exit 1; }; }
while [ $# -gt 0 ]; do
  case "$1" in
    --msvc) msvc="$(absdir "$2")"; shift 2 ;;
    --libs) libs="$(absdir "$2")"; shift 2 ;;
    --dll-dir) dlldir="$(absdir "$2")"; shift 2 ;;
    --src) src="$(absdir "$2")"; shift 2 ;;
    --link-data) linkdata="$(absdir "$2")"; shift 2 ;;
    --out) out="$2"; shift 2 ;;
    --developer) dev=1; shift ;;
    --jobs) jobs="$2"; shift 2 ;;
    --from) from="$2"; shift 2 ;;
    --embed-dll) embed=1; shift ;;
    --res) res="$(absdir "$(dirname "$2")")/$(basename "$2")"; shift 2 ;;
    *) usage ;;
  esac
done
die() { echo "build_x86: $*" >&2; exit 1; }
[ -n "$msvc" ] && [ -n "$libs" ] && [ -n "$dlldir" ] || usage
for f in bin/link.exe bin/lib.exe include/stdio.h lib/libcmt.lib lib/oldnames.lib; do
  [ -f "$msvc/Vc7/$f" ] || die "no $msvc/Vc7/$f: --msvc is the folder that holds MSVC 7.1's Vc7/"
done
for l in ws2_32 dinput8 dxguid kernel32 gdi32 opengl32 user32 winmm ole32; do
  ls "$libs" | grep -qix "$l.lib" || die "no $l.lib in $libs (--libs: the Windows import libraries)"
done
[ -f "$dlldir/pmr_enh.dll" ] && [ -f "$dlldir/pmr_enh_exports.def" ] || die "no pmr_enh.dll + pmr_enh_exports.def in $dlldir"
for f in units.tsv aliases.tsv; do [ -f "$linkdata/$f" ] || die "no $linkdata/$f (--link-data)"; done
[ -d "$src/src" ] && [ -d "$src/include" ] || die "no src/ and include/ in $src"
CLANG_CL="${CLANG_CL:-$(command -v clang-cl || echo /opt/homebrew/opt/llvm/bin/clang-cl)}"
[ -x "$CLANG_CL" ] || die "no clang-cl (set CLANG_CL)"
export MSVC71="$msvc" CLANG_CL
python3 -I "$ENH/port/winlink.py" check-stamp "$src" "$linkdata" \
  || die "the link data does not belong to $src/src (regenerate it: decomp scripts/publish/export.sh linkdata)"
# the hook sets follow the decomp; src/ is an export of one revision of it: both must be from the same time
if ! hc="$(python3 -I "$ENH/hooks/hooks.py" check "$src" 2>&1)"; then
  echo "$hc" | tail -5 >&2
  die "the hook sets do not match $src/src (export src/ from the decomp revision the hooks were made for)"
fi
echo "$hc" | tail -1
mkdir -p "$out"; out="$(cd "$out" && pwd)"
T="$out/tree"; O="$out/obj"; X="$out/extra"; L="$out/link"
log() { echo "== $*"; }

case "$from" in tree|clang) ;; *) usage ;; esac
rm -rf "$O" "$X" "$L"; mkdir -p "$O" "$X"
if [ "$from" = tree ]; then
log "tree: $src (src/, include/) + hooks"
rm -rf "$T"; mkdir -p "$T"
cp -R "$src/src" "$src/include" "$T/"
python3 -I - "$ENH/hooks/hooks.py" "$src" "$T" <<'PY'
import importlib.util, os, sys
spec = importlib.util.spec_from_file_location("hooks", sys.argv[1]); h = importlib.util.module_from_spec(spec)
spec.loader.exec_module(h)
root, dest = sys.argv[2], sys.argv[3]
names = sorted(h.FEATURES)
for path, (_, new) in h.patched_files(root, names).items():   # exits with the reason if a hook does not match
    os.makedirs(os.path.dirname(os.path.join(dest, path)), exist_ok=True)
    open(os.path.join(dest, path), "w", newline="").write(new)
print("hook sets applied:", " ".join(names))
PY
fi
[ -d "$T/src" ] || die "no $T/src (run without --from)"

# the clang-cl flags of every game unit (port/winlink.py UNIT_FLAGS + /Ob0 /arch:IA32); a
# function, so the parallel compiles (bash -c) get them with the paths' spaces intact. Never a response file:
# clang-cl reads an absolute macOS path starting with /U there as its /U option.
export MSVC_INC="$msvc/Vc7/include" ENH DEV="$dev"
unit_flags() {
  FLAGS=(--target=i686-pc-windows-msvc -fms-compatibility-version=13.10 /c /O2 /EHsc /std:c++17 /Zc:sizedDealloc-
         /Zc:alignedNew- /Zc:wchar_t- /w -imsvc "$MSVC_INC" /I include /I src /Ob0 /arch:IA32 /DPMR_ENHANCED=1
         "/DPMR_ENH_DEVELOPER=$DEV" /I "$ENH")
}
export -f unit_flags
log "clang-cl: every unit (PMR_ENH_DEVELOPER=$dev, $("$CLANG_CL" --version | head -1))"
export O
cc_one() {
  local u="$1" l=/Tp; case "$u" in *.c) l=/Tc ;; esac
  unit_flags; mkdir -p "$O/$(dirname "$u")"
  if "$CLANG_CL" "${FLAGS[@]}" $l "$u" "/Fo$O/$u.obj" > "$O/$u.log" 2>&1; then rm -f "$O/$u.log"; else echo "FAIL $u"; fi
}
export -f cc_one
(cd "$T" && find src \( -name '*.cpp' -o -name '*.c' \) | LC_ALL=C sort > "$out/units.txt" &&
  tr '\n' '\0' < "$out/units.txt" | xargs -0 -P "$jobs" -n 1 bash -c 'cc_one "$0"') | tee "$out/clang.fail"
[ -s "$out/clang.fail" ] && die "$(wc -l < "$out/clang.fail" | tr -d ' ') units failed (logs: $O/<unit>.log)"
echo "$(wc -l < "$out/units.txt" | tr -d ' ') units compiled"

log "HookBridge, third-party replacements, pmr_enh.lib"
unit_flags; (cd "$T" && "$CLANG_CL" "${FLAGS[@]}" /Tp "$ENH/port/win32/HookBridge.cpp" "/Fo$X/HookBridge.obj")
python3 -I "$ENH/port/winlink.py" extra "$X" --msvc "$msvc"
cp "$dlldir/pmr_enh_exports.def" "$X/"
if [ "$embed" = 1 ]; then
  # one file: the DLL as data, the import library's names as pointers the loader fills (embed_dll.py)
  CLANG="${CLANG:-$(dirname "$CLANG_CL")/clang}"
  [ -x "$CLANG" ] || die "no clang next to clang-cl (set CLANG)"
  python3 -I "$ENH/packaging/windows/embed_dll.py" "$dlldir/pmr_enh.dll" "$X/pmr_enh_exports.def" "$X/pmr_enh_embed.s"
  "$CLANG" --target=i686-pc-windows-msvc -c "$X/pmr_enh_embed.s" -o "$X/pmr_enh_embed.obj"
  "$CLANG_CL" --target=i686-pc-windows-msvc /c /O2 /W3 /TC "$ENH/port/win32/EmbeddedDll.c" "/Fo$X/EmbeddedDll.obj"
  enh_inputs=("$X/pmr_enh_embed.obj" "$X/EmbeddedDll.obj")
else
  (cd "$X" && bash "$ENH/port/win32/msvc71.sh" lib /NOLOGO /MACHINE:X86 /DEF:pmr_enh_exports.def /OUT:pmr_enh.lib \
     | grep -v "Creating library" || true)
  [ -f "$X/pmr_enh.lib" ] || die "lib.exe made no pmr_enh.lib"
  enh_inputs=("$X/pmr_enh.lib")
fi
if [ -n "$res" ]; then
  [ -f "$res" ] || die "no $res (--res)"
  cp "$res" "$X/PMR.res"
  enh_inputs+=("$X/PMR.res")
fi

log "link (MSVC 7.1 link.exe)"
python3 -I "$ENH/port/winlink.py" link "$T" "$linkdata" "$O" "$L" --msvc "$msvc" --libs "$libs" \
  --extra "$X/RtimeStub.obj" "$X/GlExtLoader.obj" "$X/EhCompat.obj" "$X/HookBridge.obj" "${enh_inputs[@]}"
[ -f "$L/PMR.exe" ] || die "no PMR.exe linked"
# a hook of game/HookApi.h missing from game/HookApiExports.h links as a trap (int3 at its first call)
if grep -q '@hooks@enh@pmr@@' "$L/traps.tsv" 2>/dev/null; then
  grep '@hooks@enh@pmr@@' "$L/traps.tsv" | cut -f2 >&2
  die "hook functions missing from enhancements/game/HookApiExports.h (above): add them there"
fi
if [ "$embed" = 1 ] && command -v "${OBJDUMP:-objdump}" >/dev/null 2>&1; then
  if "${OBJDUMP:-objdump}" -p "$L/PMR.exe" | grep -qi "DLL Name: pmr_enh.dll"; then die "PMR.exe still imports pmr_enh.dll"; fi
fi
cp "$L/PMR.exe" "$out/PMR.exe"
echo "built: $out/PMR.exe ($( [ "$dev" = 1 ] && echo developer || echo release ) build; traps: $L/traps.tsv)"
if [ "$embed" = 1 ]; then
    if [ "$dev" = 0 ]; then
        version=$(awk -F'"' '/^set\(PMR_APP_VERSION / {print $2; exit}' "$ENH/packaging/Packaging.cmake")
        : "${version:?Missing PMR_APP_VERSION}"
        asset="$out/PacManWorldRally-$version-Windows-x86.exe"
        cp "$out/PMR.exe" "$asset"
        echo "release: $asset"
    fi
    exit 0
fi
echo "next: enhancements/packaging/windows/package_x86.sh --exe $out/PMR.exe --dll $dlldir/pmr_enh.dll --sdl3 <SDL3.dll> ..."
