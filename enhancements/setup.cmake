# Content set, unlock rules, the importer pipeline, the "Add your game" setup screen and packaging
# (setup/README.md, packaging/README.md). Included from CMakeLists.txt.
#
# Targets
#   (pmr_enh_core)     + game/Content (Content::Has), game/Unlocks (rules against the content set),
#                      game/PlatformBranch, game/Language (PSP languages at run time)
#   (pmr_enh_content)  + SHA-256, .zip reader, raw CD (.bin / .cue)
#   pmr_enh_glyphgen   generated button glyphs from the player's own button art (input/GlyphGen.h)
#   pmr_enh_import     source identification, import pipeline, manifest, first-launch decision,
#                      the intro movie converter (runs the player's own FFmpeg if it is installed)
#   pmr_import         command-line front end (identify / import / status), no SDL
#   pmr_enh_setup      the setup screen (SDL3 only; built when SDL3 is found)
#   PMR                the packaged program: first-launch flow (setup screen, then the game)
#   pmr_enh_import_tests, pmr_enh_setup_tests   synthetic data only

target_sources(pmr_enh_core PRIVATE game/Content.cpp game/Unlocks.cpp game/Cheats.cpp game/PlatformBranch.cpp game/Language.cpp)
target_sources(pmr_enh_content PRIVATE content/Sha256.cpp content/Zip.cpp content/CdImage.cpp)

# Generated button glyphs (input/GlyphGen.h): built by the importer from the player's own data.
add_library(pmr_enh_glyphgen STATIC input/GlyphGen.cpp input/GlyphAtlasLoad.cpp)
target_link_libraries(pmr_enh_glyphgen PUBLIC pmr_enh_content pmr_enh_core)
target_compile_options(pmr_enh_glyphgen PRIVATE ${PMR_ENH_WARNINGS})

add_library(pmr_enh_import STATIC
  import/KnownReleases.cpp
  import/Sources.cpp
  import/Importer.cpp
  import/Process.cpp
  import/MovieConvert.cpp
  content/convert/Language.cpp   # PSP text tables and font sheets (needs game/Language from pmr_enh_core)
)
# pmr_enh_movie (movie.cmake): the PSMF demuxer and the movie file for the intro movie converter.
target_link_libraries(pmr_enh_import PUBLIC pmr_enh_glyphgen pmr_enh_movie pmr_enh_content pmr_enh_core)
target_compile_options(pmr_enh_import PRIVATE ${PMR_ENH_WARNINGS})

add_executable(pmr_import import/cli/pmr_import.cpp)
target_link_libraries(pmr_import PRIVATE pmr_enh_import)
target_compile_options(pmr_import PRIVATE ${PMR_ENH_WARNINGS})

if(PMR_ENH_TESTS)
  add_executable(pmr_enh_import_tests tests/test_import.cpp)
  target_link_libraries(pmr_enh_import_tests PRIVATE pmr_enh_import)
  target_compile_options(pmr_enh_import_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_import_tests COMMAND pmr_enh_import_tests)
  add_executable(pmr_enh_glyphgen_tests tests/test_glyphgen.cpp)
  target_link_libraries(pmr_enh_glyphgen_tests PRIVATE pmr_enh_glyphgen)
  target_compile_options(pmr_enh_glyphgen_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_glyphgen_tests COMMAND pmr_enh_glyphgen_tests)
endif()

if(PMR_ENH_SDL3_LINK)
  # PMR_ENH_SDL3_LINK: SDL3::SDL3 or, with PMR_ENH_STATIC_SDL3, SDL3::SDL3-static (CMakeLists.txt).
  add_library(pmr_enh_setup STATIC setup/SetupScreen.cpp setup/FirstLaunch.cpp)
  target_link_libraries(pmr_enh_setup PUBLIC pmr_enh_import ${PMR_ENH_SDL3_LINK})
  target_compile_options(pmr_enh_setup PRIVATE ${PMR_ENH_WARNINGS})

  # The packaged program. Until the relinked game links in here (hooks::Startup from
  # 01-platform-main.patch), it runs the first-launch flow and reports where the data is.
  add_executable(PMR WIN32 MACOSX_BUNDLE setup/main.cpp)
  target_link_libraries(PMR PRIVATE pmr_enh_setup)
  target_compile_options(PMR PRIVATE ${PMR_ENH_WARNINGS})
  include(${CMAKE_CURRENT_SOURCE_DIR}/packaging/Packaging.cmake)

  if(PMR_ENH_TESTS)
    add_executable(pmr_enh_setup_tests tests/test_setup.cpp)
    target_link_libraries(pmr_enh_setup_tests PRIVATE pmr_enh_setup)
    target_compile_options(pmr_enh_setup_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_setup_tests COMMAND pmr_enh_setup_tests)
    set_tests_properties(pmr_enh_setup_tests PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
  endif()
endif()

# The runtime's start-up (hooks::Startup) runs the first-launch flow.
if(TARGET pmr_enh_sdl3 AND TARGET pmr_enh_setup)
  target_link_libraries(pmr_enh_sdl3 PUBLIC pmr_enh_setup)
endif()
