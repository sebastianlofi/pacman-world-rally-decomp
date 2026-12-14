# Enhancements library for the ENHANCED build only (PMR_ENHANCED).
# The matching build (MSVC 7.1, scripts/build.py, check.py) never uses this file.
#
#   cmake -S enhancements -B build/enh -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/enh -j
#   ctest --test-dir build/enh --output-on-failure
#
# Targets
#   pmr_enh_core  pure logic (settings, display math, HUD anchoring, split screen, frame timing,
#                 controller families, glyph tables, bindings, options); no SDL
#   pmr_enh_content  content importer core: disc images (ISO 9660, CSO, GameCube CISO / FST, .7z
#                 with LZMA / LZMA2), the game's pack format (read / write), texture and sound
#                 decoders (content/FORMATS.md); no SDL, no game data
#   pmr_content   command-line front end of the importer core (list / extract / pack tools)
#   pmr_enh_content_tests  unit tests for pmr_enh_content (synthetic data only)
#   pmr_enh_net_stub  "no network" definitions of the RTIME SDK entry points (linked instead of the SDK)
#   pmr_enh_sdl3  SDL3 platform backend and gamepads (only when SDL3 is found)
#   pmr_enh_tests unit tests for pmr_enh_core
#   pmr_enh_sdl3_tests  SDL3 backend checks that need no window (dummy video driver)
#   (setup.cmake) pmr_enh_import, pmr_import, pmr_enh_setup, PMR: "Add your game" importer, setup
#                 screen, first launch and packaging (setup/README.md, packaging/README.md)
#   (movie.cmake) pmr_enh_movie, pmr_movie, pmr_enh_movie_sdl3: the intro movie (content/MOVIE.md)
cmake_minimum_required(VERSION 3.16)
project(pmr_enhancements LANGUAGES CXX)

option(PMR_ENH_WITH_SDL3 "Build the SDL3 backend (needs SDL3 development files)" ON)
option(PMR_ENH_TESTS "Build the unit tests" ON)
# Developer-only features, never in a release: the scripted input source (PMR_ENH_INPUT_SCRIPT,
# input/ScriptedInput.h). Defines PMR_ENH_DEVELOPER=1 for everything that links pmr_enh_core.
option(PMR_ENH_DEVELOPER "Developer build: scripted input (PMR_ENH_INPUT_SCRIPT)" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  set(PMR_ENH_WARNINGS /W4 /permissive-)
else()
  set(PMR_ENH_WARNINGS -Wall -Wextra -Wpedantic)
endif()

add_library(pmr_enh_core STATIC
  common/Ini.cpp
  common/Paths.cpp
  display/DisplayMath.cpp
  display/HudLayout.cpp
  display/Resolution.cpp
  input/ControllerFamily.cpp
  input/InputLog.cpp
  input/Glyphs.cpp
  input/Bindings.cpp
  input/Rumble.cpp
  input/EngineInput.cpp
  input/PromptText.cpp
  input/GlyphAtlas.cpp
  game/PromptArt.cpp
  gfx/PromptGlyphDraw.cpp
  gfx/OverlayText.cpp
  gfx/OverlayCanvas.cpp
  gfx/LightFont.cpp
  game/Settings.cpp
  game/AudioVolume.cpp
  game/IntroSkip.cpp
  game/SideBySideHud.cpp
  game/SplitScreen.cpp
  game/DisplayHooks.cpp
  game/DisplayConfirm.cpp
  game/ControlsScreen.cpp
  game/PadJoin.cpp
  game/FrameTiming.cpp
  game/OptionsMenu.cpp
  game/Interpolation.cpp
  game/HudHooks.cpp
  game/OptionsOverlay.cpp
  game/CharacterSelect.cpp
  game/CharacterWheel.cpp
  game/OptionsPages.cpp
  game/HookApi.cpp
  game/CpuRoster.cpp
  game/Probe.cpp
)
target_include_directories(pmr_enh_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(pmr_enh_core PUBLIC PMR_ENHANCED=1)
target_compile_options(pmr_enh_core PRIVATE ${PMR_ENH_WARNINGS})
if(PMR_ENH_DEVELOPER)
  target_sources(pmr_enh_core PRIVATE input/ScriptedInput.cpp game/AutoDrive.cpp audio/WavCapture.cpp)
  target_compile_definitions(pmr_enh_core PUBLIC PMR_ENH_DEVELOPER=1)
endif()

# Content importer core (reads the player's own disc images and packs; writes PC packs).
add_library(pmr_enh_content STATIC
  content/Bytes.cpp
  content/Inflate.cpp
  content/Lzma.cpp
  content/SevenZip.cpp
  content/DiscImage.cpp
  content/Pack.cpp
  content/Texture.cpp
  content/Sound.cpp
  content/Convert.cpp
  content/convert/GeVertex.cpp
  content/convert/Models.cpp
  content/convert/Course.cpp
  content/convert/Oracle.cpp
  content/convert/Progression.cpp
)
target_include_directories(pmr_enh_content PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(pmr_enh_content PUBLIC PMR_ENHANCED=1)
target_compile_options(pmr_enh_content PRIVATE ${PMR_ENH_WARNINGS})

add_executable(pmr_content content/cli/pmr_content.cpp)
target_link_libraries(pmr_content PRIVATE pmr_enh_content)
target_compile_options(pmr_content PRIVATE ${PMR_ENH_WARNINGS})

# The enhanced build links this instead of Sony's RTIME SDK bytes: every SDK entry point the game's
# network layer calls, reporting "no network" (net/RtimeStub.h).
add_library(pmr_enh_net_stub STATIC net/RtimeStub.cpp)
target_include_directories(pmr_enh_net_stub PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(pmr_enh_net_stub PUBLIC PMR_ENHANCED=1)
target_compile_options(pmr_enh_net_stub PRIVATE ${PMR_ENH_WARNINGS})

if(PMR_ENH_WITH_SDL3)
  find_package(SDL3 CONFIG QUIET)
  if(SDL3_FOUND)
    message(STATUS "pmr_enhancements: SDL3 ${SDL3_VERSION} found, building pmr_enh_sdl3")
    # PMR_ENH_STATIC_SDL3: link SDL3 statically (the Windows single-file PMR.exe; also macOS / Linux with
    # a static SDL3 build). Needs SDL3 built with SDL_STATIC=ON. One choice for every SDL3 user (backend,
    # renderer, setup screen, PMR): an SDL3 install with both libraries must not end up linked twice.
    option(PMR_ENH_STATIC_SDL3 "Link SDL3 statically into the setup screen and PMR" OFF)
    if(PMR_ENH_STATIC_SDL3 AND TARGET SDL3::SDL3-static)
      set(PMR_ENH_SDL3_LINK SDL3::SDL3-static)
    elseif(PMR_ENH_STATIC_SDL3)
      message(FATAL_ERROR "PMR_ENH_STATIC_SDL3=ON but this SDL3 has no static library (build SDL3 with -DSDL_STATIC=ON)")
    else()
      set(PMR_ENH_SDL3_LINK SDL3::SDL3)
    endif()
    add_library(pmr_enh_sdl3 STATIC
      platform/sdl3/PlatformSDL3.cpp
      platform/sdl3/RuntimeSDL3.cpp
      input/sdl3/GamepadsSDL3.cpp
    )
    target_link_libraries(pmr_enh_sdl3 PUBLIC pmr_enh_core ${PMR_ENH_SDL3_LINK})
    if(PMR_ENH_DEVELOPER)
      target_sources(pmr_enh_sdl3 PRIVATE input/sdl3/ScriptedInputSDL3.cpp)
    endif()
    target_compile_options(pmr_enh_sdl3 PRIVATE ${PMR_ENH_WARNINGS})
  else()
    message(WARNING "pmr_enhancements: SDL3 not found; building pmr_enh_core only "
                    "(install SDL3 development files or set SDL3_DIR / CMAKE_PREFIX_PATH)")
  endif()
endif()

if(PMR_ENH_TESTS)
  enable_testing()
  add_executable(pmr_enh_tests tests/test_core.cpp)
  # The opengl32 shim and GLU: the overlays drawn through the native builds' GL (TestOverlaysOnShim).
  target_link_libraries(pmr_enh_tests PRIVATE pmr_enh_core pmr_enh_net_stub pmr_enh_ffgl_shim pmr_enh_glu_core)
  target_compile_options(pmr_enh_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_tests COMMAND pmr_enh_tests)
  # The Controls screen's model and layout, the overlay canvas (game/ControlsScreen.h, gfx/OverlayCanvas.h).
  add_executable(pmr_enh_controls_tests tests/test_controls.cpp)
  target_link_libraries(pmr_enh_controls_tests PRIVATE pmr_enh_core)
  target_compile_options(pmr_enh_controls_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_controls_tests COMMAND pmr_enh_controls_tests)

  add_executable(pmr_enh_font_tests tests/test_lightfont.cpp)
  target_link_libraries(pmr_enh_font_tests PRIVATE pmr_enh_core)
  target_compile_options(pmr_enh_font_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_font_tests COMMAND pmr_enh_font_tests)
  add_executable(pmr_enh_content_tests tests/test_content.cpp)
  target_link_libraries(pmr_enh_content_tests PRIVATE pmr_enh_content)
  target_compile_options(pmr_enh_content_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_content_tests COMMAND pmr_enh_content_tests)
  add_executable(pmr_enh_convert_tests tests/test_convert.cpp)
  target_link_libraries(pmr_enh_convert_tests PRIVATE pmr_enh_content)
  target_compile_options(pmr_enh_convert_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_convert_tests COMMAND pmr_enh_convert_tests)
  # Headers that must compile on their own.
  add_library(pmr_enh_header_check OBJECT tests/header_check.cpp)
  target_link_libraries(pmr_enh_header_check PRIVATE pmr_enh_core)
  if(TARGET pmr_enh_sdl3)
    add_executable(pmr_enh_sdl3_tests tests/test_sdl3.cpp)
    target_link_libraries(pmr_enh_sdl3_tests PRIVATE pmr_enh_sdl3)
    target_compile_options(pmr_enh_sdl3_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_sdl3_tests COMMAND pmr_enh_sdl3_tests)
    # No real HID / IOKit / GameController devices (headless; on macOS no Input Monitoring prompt): virtual pads only.
    set_tests_properties(pmr_enh_sdl3_tests PROPERTIES ENVIRONMENT
      "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_JOYSTICK_HIDAPI=0;SDL_JOYSTICK_IOKIT=0;SDL_JOYSTICK_MFI=0")
  endif()
endif()

# Audio (FMOD 3 replacement) and GLU replacement.
include(${CMAKE_CURRENT_SOURCE_DIR}/audio_gfx.cmake)

# Modern renderer (GL 1.x fixed function on SDL_GPU).
include(${CMAKE_CURRENT_SOURCE_DIR}/renderer.cmake)

# Content set, importer, setup screen and packaging.
include(${CMAKE_CURRENT_SOURCE_DIR}/setup.cmake)

# Intro movie: PSMF demuxer, the FMVideo player and its SDL3 output (content/MOVIE.md).
include(${CMAKE_CURRENT_SOURCE_DIR}/movie.cmake)

# The native game binary (PMR_GAME, needs PMR_DECOMP): its tree is made at configure time, and the pack
# loader below builds against that tree's include/ unless PMR_DECOMP_INCLUDE says otherwise.
include(${CMAKE_CURRENT_SOURCE_DIR}/game.cmake)
if(PMR_GAME AND NOT PMR_DECOMP_INCLUDE)
  set(PMR_DECOMP_INCLUDE ${PMR_GAME_SRC}/tree/include CACHE PATH "The decomp's include/ folder" FORCE)
endif()

# 64-bit pack loading: record schema, relocation census, translator (needs PMR_DECOMP_INCLUDE).
include(${CMAKE_CURRENT_SOURCE_DIR}/port.cmake)
# game/InterfaceRecords.h (the Options pages' record views) checked against the decomp's interface records: static_asserts
# only, compiled wherever the decomp's include/ is known.
if(TARGET pmr_enh_port_packs)
  target_sources(pmr_enh_port_packs PRIVATE game/InterfaceRecordsCheck.cpp)
endif()

# pmr_enh.dll: the enhancements for the clang-cl Windows x86 game build (MinGW only).
include(${CMAKE_CURRENT_SOURCE_DIR}/win32dll.cmake)
