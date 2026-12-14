# Builds the single-file Windows PMR.exe: SDL3 and the C/C++ runtime linked in statically, our
# icon and version resource embedded. No game data: the setup screen imports the player's copy on
# first launch.
#
#   powershell -ExecutionPolicy Bypass -File packaging\windows\build_exe.ps1 -Sdl3Src C:\src\SDL3 [-Build build\pkg-windows] [-Arch x64]
#
# -Sdl3Src: a local SDL3 source tree you fetched yourself (release zip or git checkout); this
# script never downloads anything. It is built as a static library with the static runtime (/MT).
# Needs Visual Studio 2022 (or the Build Tools) with the C++ workload and CMake on the PATH.
param(
    [Parameter(Mandatory = $true)][string]$Sdl3Src,
    [string]$Build = "",
    [string]$Arch = "x64"
)
$ErrorActionPreference = "Stop"
$src = Resolve-Path (Join-Path $PSScriptRoot "..\..")
if (-not $Build) { $Build = Join-Path $src "..\build\pkg-windows" }
New-Item -ItemType Directory -Force -Path $Build | Out-Null
$Build = Resolve-Path $Build

Write-Host "== SDL3 (static, /MT) from $Sdl3Src"
cmake -S $Sdl3Src -B "$Build\sdl3" -A $Arch -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF `
      -DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded" -DCMAKE_INSTALL_PREFIX="$Build\sdl3-install"
cmake --build "$Build\sdl3" --config Release
cmake --install "$Build\sdl3" --config Release

Write-Host "== PMR.exe"
cmake -S $src -B "$Build\enh" -A $Arch -DPMR_ENH_TESTS=OFF -DPMR_ENH_STATIC_SDL3=ON `
      -DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded" -DCMAKE_PREFIX_PATH="$Build\sdl3-install"
cmake --build "$Build\enh" --config Release --target PMR

$exe = Join-Path $Build "enh\Release\PMR.exe"
if (-not (Test-Path $exe)) { throw "PMR.exe was not built" }
# One file: no DLL besides the ones Windows ships.
$dumpbin = Get-Command dumpbin -ErrorAction SilentlyContinue
if ($dumpbin) { & dumpbin /dependents $exe | Select-String "\.dll" }
Copy-Item $exe (Join-Path $Build "PMR.exe") -Force
Write-Host "== done: $(Join-Path $Build 'PMR.exe')"
Write-Host "   Unsigned: SmartScreen may warn on other PCs. Signing needs a code-signing certificate (signtool sign /fd SHA256 /tr <timestamp-url> /td SHA256 PMR.exe)."
