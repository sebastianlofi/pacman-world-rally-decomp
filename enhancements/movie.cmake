# Intro movie of the enhanced build (content/MOVIE.md). Included by CMakeLists.txt.
#
#   pmr_enh_movie        PSMF demuxer (movie/Psmf.h), the player behind PSP FMVideo
#                        (movie/MoviePlayer.h) and its in-game GL output (movie/GameMovieOutput.h),
#                        Y'CbCr -> RGBA (movie/Yuv.h), our baseline JPEG
#                        decoder (movie/Jpeg.h) and the converted movie file (movie/MovieFile.h);
#                        no SDL, no third-party decoder
#   pmr_movie            command-line tool: info / demux / convert of the player's own Intro.pmf,
#                        check / frames of a converted movie (convert runs the player's own FFmpeg)
#   pmr_enh_movie_sdl3   SDL3 output: streaming YUV texture + audio stream, any-button skip loop
#   pmr_enh_movie_tests, pmr_enh_movie_convert_tests, pmr_enh_movie_sdl3_tests   synthetic data only

add_library(pmr_enh_movie STATIC
  movie/Psmf.cpp
  movie/MoviePlayer.cpp
  movie/Yuv.cpp
  movie/Jpeg.cpp
  movie/MovieFile.cpp
  movie/GameMovieOutput.cpp
)
target_link_libraries(pmr_enh_movie PUBLIC pmr_enh_core)
target_compile_options(pmr_enh_movie PRIVATE ${PMR_ENH_WARNINGS})

add_executable(pmr_movie movie/cli/pmr_movie.cpp)
target_link_libraries(pmr_movie PRIVATE pmr_enh_import)
target_compile_options(pmr_movie PRIVATE ${PMR_ENH_WARNINGS})

if(TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static)
  # The same SDL3 library as the rest of the program (setup.cmake: PMR_ENH_STATIC_SDL3).
  if(NOT PMR_ENH_SDL3_LINK)
    set(PMR_ENH_SDL3_LINK SDL3::SDL3)
  endif()
  add_library(pmr_enh_movie_sdl3 STATIC movie/sdl3/MovieOutputSDL3.cpp)
  target_link_libraries(pmr_enh_movie_sdl3 PUBLIC pmr_enh_movie ${PMR_ENH_SDL3_LINK})
  target_compile_options(pmr_enh_movie_sdl3 PRIVATE ${PMR_ENH_WARNINGS})
  if(TARGET pmr_enh_sdl3)
    # The game runtime plays the intro behind FMVideo (movie-player hook, hooks/16-movie-player.patch).
    target_link_libraries(pmr_enh_sdl3 PUBLIC pmr_enh_movie_sdl3)
  endif()
endif()

if(PMR_ENH_TESTS)
  add_executable(pmr_enh_movie_tests tests/test_movie.cpp)
  target_link_libraries(pmr_enh_movie_tests PRIVATE pmr_enh_movie)
  target_compile_options(pmr_enh_movie_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_movie_tests COMMAND pmr_enh_movie_tests)
  add_executable(pmr_enh_movie_game_tests tests/test_movie_game.cpp)
  target_link_libraries(pmr_enh_movie_game_tests PRIVATE pmr_enh_movie)
  target_compile_options(pmr_enh_movie_game_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_movie_game_tests COMMAND pmr_enh_movie_game_tests)
  add_executable(pmr_enh_movie_convert_tests tests/test_movie_convert.cpp)
  target_link_libraries(pmr_enh_movie_convert_tests PRIVATE pmr_enh_import)
  target_compile_options(pmr_enh_movie_convert_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_movie_convert_tests COMMAND pmr_enh_movie_convert_tests)
  if(TARGET pmr_enh_movie_sdl3)
    add_executable(pmr_enh_movie_sdl3_tests tests/test_movie_sdl3.cpp)
    target_link_libraries(pmr_enh_movie_sdl3_tests PRIVATE pmr_enh_movie_sdl3)
    target_compile_options(pmr_enh_movie_sdl3_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_movie_sdl3_tests COMMAND pmr_enh_movie_sdl3_tests)
    set_tests_properties(pmr_enh_movie_sdl3_tests PROPERTIES
      ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_AUDIO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
  endif()
endif()
