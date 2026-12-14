#!/bin/bash
# Runs a tool of your own MSVC 7.1 (Visual C++ .NET 2003: link.exe, lib.exe, undname.exe ...) for winlink.py and
# packaging/windows/build_x86.sh. This repository does not contain MSVC: point MSVC71 at your copy.
#
#   MSVC71=/path/to/msvc71 enhancements/port/win32/msvc71.sh link @link.rsp
#
#   MSVC71      the folder that holds Vc7/bin, Vc7/include and Vc7/lib (the "Vc7" folder of a Visual Studio .NET 2003
#               installation, copied anywhere; nothing has to be installed)
#   WINE        Linux / macOS: the wine program to run it with (default: `wine` on the PATH; on macOS CrossOver's
#               wine when CROSSOVER_BOTTLE is set). WINEPREFIX is passed through: a prefix of its own is best.
#   CROSSOVER_BOTTLE  macOS: run in this CrossOver bottle (CrossOver's wine, then `wineserver -w`, because CrossOver
#               can return before the program has finished writing its output)
# On Windows (Git Bash / MSYS2 / Cygwin) the tool runs directly.
# Paths given to the tool should be relative to the current directory; the LIB / INCLUDE folders are passed as
# Windows paths (Z:\... under wine).
set -euo pipefail
TOOL="$1"; shift
[ -n "${MSVC71:-}" ] || { echo "msvc71.sh: set MSVC71 to your MSVC 7.1 folder (the one with Vc7/)" >&2; exit 2; }
VC="$MSVC71/Vc7"
[ -f "$VC/bin/$TOOL.exe" ] || { echo "msvc71.sh: no $VC/bin/$TOOL.exe" >&2; exit 2; }
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    winp() { cygpath -w "$1"; }
    export INCLUDE="$(winp "$VC/include")" LIB="$(winp "$VC/lib")${MSVC71_EXTRA_LIB:+;$MSVC71_EXTRA_LIB}"
    exec "$VC/bin/$TOOL.exe" "$@" ;;
esac
winp() { local a; a="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; echo "Z:${a//\//\\}"; }
export INCLUDE="$(winp "$VC/include")" LIB="$(winp "$VC/lib")${MSVC71_EXTRA_LIB:+;$MSVC71_EXTRA_LIB}"
export WINEDEBUG="${WINEDEBUG:--all}" WINEDLLOVERRIDES="${WINEDLLOVERRIDES:-mscoree,mshtml=}"
if [ -n "${CROSSOVER_BOTTLE:-}" ]; then
  CX="${CX:-$HOME/Applications/CrossOver.app/Contents/SharedSupport/CrossOver}"
  [ -x "$CX/bin/wine" ] || CX="/Applications/CrossOver.app/Contents/SharedSupport/CrossOver"
  set +e
  "$CX/bin/wine" --bottle "$CROSSOVER_BOTTLE" "$VC/bin/$TOOL.exe" "$@" 2>&1 | grep -v "Wow64 mode"
  rc=${PIPESTATUS[0]}
  WINEPREFIX="$HOME/Library/Application Support/CrossOver/Bottles/$CROSSOVER_BOTTLE" "$CX/bin/wineserver" -w 2>/dev/null
  exit $rc
fi
W="${WINE:-$(command -v wine || true)}"
[ -n "$W" ] && [ -x "$W" ] || { echo "msvc71.sh: no wine (set WINE to the wine program)" >&2; exit 2; }
# a wine started here returns when the Windows program has exited; its console output keeps CR LF
set +e
"$W" "$VC/bin/$TOOL.exe" "$@" 2>&1 | tr -d '\r' | grep -v -e '^ntsync' -e 'radv is not' -e 'Wow64 mode'
exit "${PIPESTATUS[0]}"
