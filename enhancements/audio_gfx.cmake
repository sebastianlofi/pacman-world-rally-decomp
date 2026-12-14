# Audio (FMOD 3 replacement) and GLU replacement of the enhanced build; included by CMakeLists.txt.
#
#   pmr_enh_audio  the FSOUND API the game calls (audio/Fsound.h) on our software mixer, Ogg Vorbis
#                  and PCM / WAV decoders; no SDL (the device is IPlatform::OpenAudio)
#   pmr_enh_glu_core  GLU math (gfx/Glu.h): perspective, mipmap box filters, sphere tessellation,
#                  drawing through a table of GL entry points
#   pmr_enh_glu    the GLU entry points under their GLU names (gluPerspective, gluBuild2DMipmaps,
#                  gluNewQuadric, gluDeleteQuadric, gluSphere), linked into the game instead of GLU
#                  when it draws through a real GL context (not together with a GL shim that exports
#                  the same names itself)
#   pmr_enh_audio_tests  decode / mix / pitch / pan / FSOUND / mipmap / sphere tests
#   pmr_enh_glu_apple_tests  (macOS) our GLU against OpenGL.framework's GLU on an offscreen context

add_library(pmr_enh_audio STATIC
  audio/Fsound.cpp
  audio/Mixer.cpp
  audio/Pcm.cpp
  audio/Vorbis.cpp
)
target_link_libraries(pmr_enh_audio PUBLIC pmr_enh_core)
target_compile_options(pmr_enh_audio PRIVATE ${PMR_ENH_WARNINGS})

add_library(pmr_enh_glu_core STATIC gfx/Glu.cpp)
target_include_directories(pmr_enh_glu_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(pmr_enh_glu_core PUBLIC PMR_ENHANCED=1)
target_compile_options(pmr_enh_glu_core PRIVATE ${PMR_ENH_WARNINGS})

add_library(pmr_enh_glu STATIC gfx/GluApi.cpp)
target_link_libraries(pmr_enh_glu PUBLIC pmr_enh_glu_core)
target_compile_options(pmr_enh_glu PRIVATE ${PMR_ENH_WARNINGS})

if(TARGET pmr_enh_sdl3)
  # RuntimeSDL3.cpp registers the audio output and loads the GLU GL table.
  target_link_libraries(pmr_enh_sdl3 PUBLIC pmr_enh_audio pmr_enh_glu_core)
endif()

if(PMR_ENH_TESTS)
  add_executable(pmr_enh_audio_tests tests/test_audio.cpp)
  target_link_libraries(pmr_enh_audio_tests PRIVATE pmr_enh_audio pmr_enh_glu_core)
  target_compile_options(pmr_enh_audio_tests PRIVATE ${PMR_ENH_WARNINGS})
  target_compile_definitions(pmr_enh_audio_tests PRIVATE
    PMR_ENH_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
  add_test(NAME pmr_enh_audio_tests COMMAND pmr_enh_audio_tests)
  if(APPLE)
    # Equivalence with Apple's GLU (SGI-derived): needs an OpenGL context, so it is skipped
    # (exit code 77) where none can be created.
    find_library(PMR_ENH_OPENGL_FRAMEWORK OpenGL)
    if(PMR_ENH_OPENGL_FRAMEWORK)
      add_executable(pmr_enh_glu_apple_tests tests/test_glu_apple.cpp)
      target_link_libraries(pmr_enh_glu_apple_tests PRIVATE pmr_enh_glu_core ${PMR_ENH_OPENGL_FRAMEWORK})
      target_compile_definitions(pmr_enh_glu_apple_tests PRIVATE GL_SILENCE_DEPRECATION)
      add_test(NAME pmr_enh_glu_apple_tests COMMAND pmr_enh_glu_apple_tests)
      set_tests_properties(pmr_enh_glu_apple_tests PROPERTIES SKIP_RETURN_CODE 77)
    endif()
  endif()
endif()
