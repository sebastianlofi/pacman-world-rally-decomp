#!/bin/sh
# The resource file of the x86 PMR.exe (build_x86.sh --res): our placeholder icon (make_icon.cpp, built for this
# machine and run here) and the version information of PMR.rc.in. No manifest: the game keeps the code page and DPI
# behaviour it was tested with.
#
#   packaging/windows/make_res.sh <out-dir> [version]      -> <out-dir>/PMR.res
# Needs a host C++ compiler (CXX, default c++) and a Windows resource compiler for i686 (WINDRES, default
# i686-w64-mingw32-windres).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
enh=$(cd "$here/../.." && pwd)
out=$1
ver=${2:-0.1.0}
mkdir -p "$out/icon/PMR.iconset"
out=$(cd "$out" && pwd)
"${CXX:-c++}" -std=c++17 -O2 -I "$enh" "$enh/packaging/make_icon.cpp" -o "$out/make_icon"
"$out/make_icon" "$out/icon" >/dev/null
v4=$(echo "$ver" | awk -F. '{printf "%d,%d,%d,0", $1, $2, $3}')
sed -e "s|@PMR_ICON_DIR@|$out/icon|g" -e "s|@PMR_APP_NAME@|Pac-Man World Rally Enhanced Port|g" \
    -e "s|@PMR_APP_VERSION@|$ver|g" -e "s|^FILEVERSION .*|FILEVERSION $v4|" -e "s|^PRODUCTVERSION .*|PRODUCTVERSION $v4|" \
    "$here/PMR.rc.in" > "$out/PMR.rc"
"${WINDRES:-i686-w64-mingw32-windres}" -O res -o "$out/PMR.res" "$out/PMR.rc"
echo "make_res: $out/PMR.res"
