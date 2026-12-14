# Modern renderer of the enhanced build: the game's OpenGL 1.x fixed-function calls emulated on SDL_GPU
# (Vulkan / Metal / Direct3D 12). Included by CMakeLists.txt. Design and inventory: gfx/README.md.
#
#   pmr_enh_ffgl         GL 1.x state tracker + recorder (gfx/GlContext), pipeline keys and uniform
#                        blocks (gfx/FFPipeline), the shader sources (gfx/ShaderSource) and the software
#                        GL 1.x reference (gfx/RefRaster); no SDL
#   pmr_enh_ffgl_shim    the opengl32 entry points under their GL names on top of a GlContext (linked
#                        into the game instead of opengl32; GLU comes from pmr_enh_glu)
#   pmr_enh_ffgl_sdlgpu  the SDL_GPU backend (needs SDL3): the embedded SPIR-V (Vulkan), DXIL (Direct3D 12)
#                        or MSL (Metal) of gfx/ShaderBlobs.inc
#   pmr_enh_ffgl_shaders (not built by default; needs SDL_shadercross, PMR_SHADERCROSS) recompiles
#                        HlslSource() into gfx/ShaderBlobs.inc (committed build output; gfx/README.md 2.5)
#   pmr_enh_ffgl_tests   tracker semantics, GLU math, pipeline keys, the reference on the test scenes
#   pmr_enh_ffgl_gpu_tests  SDL_GPU output against the reference, pixel by pixel (skipped, exit code 77,
#                        where no device can run this build's shaders)

add_library(pmr_enh_ffgl STATIC
  gfx/GlContext.cpp
  gfx/GlMath.cpp
  gfx/FFPipeline.cpp
  gfx/ShaderSource.cpp
  gfx/ShaderBlobs.cpp
  gfx/RefRaster.cpp
)
target_include_directories(pmr_enh_ffgl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(pmr_enh_ffgl PUBLIC PMR_ENHANCED=1)
target_compile_options(pmr_enh_ffgl PRIVATE ${PMR_ENH_WARNINGS})

add_library(pmr_enh_ffgl_shim STATIC gfx/glshim/GlShim.cpp)
target_link_libraries(pmr_enh_ffgl_shim PUBLIC pmr_enh_ffgl)
target_compile_options(pmr_enh_ffgl_shim PRIVATE ${PMR_ENH_WARNINGS})

# Offline shader build: SDL_shadercross (DXC + SPIRV-Cross) compiles HlslSource() into SPIR-V, DXIL and MSL;
# make_shaders packs them into gfx/ShaderBlobs.inc in the source tree, which is committed (the game and its
# tests need no shader compiler). Run after every change to gfx/ShaderSource.cpp:
#   cmake -DPMR_SHADERCROSS=<path to shadercross> <build> && cmake --build <build> --target pmr_enh_ffgl_shaders
add_executable(pmr_make_shaders EXCLUDE_FROM_ALL gfx/sdlgpu/make_shaders.cpp gfx/ShaderSource.cpp)
target_include_directories(pmr_make_shaders PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(pmr_make_shaders PRIVATE ${PMR_ENH_WARNINGS})
find_program(PMR_SHADERCROSS shadercross DOC "SDL_shadercross command-line tool (regenerates gfx/ShaderBlobs.inc)")
set(PMR_SHADERCROSS_DESC "SDL_shadercross" CACHE STRING
    "Compiler versions recorded in gfx/ShaderBlobs.inc (e.g. shadercross / DXC / SPIRV-Cross commits)")
if(PMR_SHADERCROSS)
  set(_ffsh_dir ${CMAKE_CURRENT_BINARY_DIR}/ffgl_shaders)
  set(_ffsh_cmds)
  foreach(_e ff_vs:vertex ff_fs:fragment ff_fs_exact:fragment)
    string(REPLACE ":" ";" _ep ${_e})
    list(GET _ep 0 _entry)
    list(GET _ep 1 _stage)
    foreach(_f SPIRV:spv DXIL:dxil MSL:msl)
      string(REPLACE ":" ";" _fp ${_f})
      list(GET _fp 0 _fmt)
      list(GET _fp 1 _ext)
      list(APPEND _ffsh_cmds COMMAND ${PMR_SHADERCROSS} ${_ffsh_dir}/ff.hlsl -s HLSL -d ${_fmt} -t ${_stage}
           -e ${_entry} -o ${_ffsh_dir}/${_entry}.${_ext})
    endforeach()
  endforeach()
  add_custom_target(pmr_enh_ffgl_shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory ${_ffsh_dir}
    COMMAND pmr_make_shaders hlsl ${_ffsh_dir}/ff.hlsl
    ${_ffsh_cmds}
    COMMAND pmr_make_shaders inc ${CMAKE_CURRENT_SOURCE_DIR}/gfx/ShaderBlobs.inc ${_ffsh_dir} ${PMR_SHADERCROSS_DESC}
    DEPENDS pmr_make_shaders
    COMMENT "SDL_shadercross: HlslSource() -> SPIR-V / DXIL / MSL -> gfx/ShaderBlobs.inc"
    VERBATIM)
endif()

if(PMR_ENH_SDL3_LINK)
  add_library(pmr_enh_ffgl_sdlgpu STATIC gfx/sdlgpu/GpuBackend.cpp)
  target_link_libraries(pmr_enh_ffgl_sdlgpu PUBLIC pmr_enh_ffgl ${PMR_ENH_SDL3_LINK})
  target_compile_options(pmr_enh_ffgl_sdlgpu PRIVATE ${PMR_ENH_WARNINGS})
endif()

if(PMR_ENH_TESTS)
  add_executable(pmr_enh_ffgl_tests tests/test_gfx.cpp)
  target_link_libraries(pmr_enh_ffgl_tests PRIVATE pmr_enh_ffgl)
  target_compile_options(pmr_enh_ffgl_tests PRIVATE ${PMR_ENH_WARNINGS})
  add_test(NAME pmr_enh_ffgl_tests COMMAND pmr_enh_ffgl_tests)
  if(TARGET pmr_enh_ffgl_sdlgpu)
    add_executable(pmr_enh_ffgl_gpu_tests tests/test_gfx_gpu.cpp)
    target_link_libraries(pmr_enh_ffgl_gpu_tests PRIVATE pmr_enh_ffgl_sdlgpu pmr_enh_ffgl_shim)
    target_compile_options(pmr_enh_ffgl_gpu_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_ffgl_gpu_tests COMMAND pmr_enh_ffgl_gpu_tests)
    # A real video driver: SDL_GPU needs one (the dummy driver has no GPU backend).
    set_tests_properties(pmr_enh_ffgl_gpu_tests PROPERTIES SKIP_RETURN_CODE 77)
    if(UNIX AND NOT APPLE)
      # No window is needed: SDL's offscreen video driver loads Vulkan without X11 / Wayland (CI, ssh).
      set_tests_properties(pmr_enh_ffgl_gpu_tests PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=offscreen")
    endif()
  endif()
endif()
