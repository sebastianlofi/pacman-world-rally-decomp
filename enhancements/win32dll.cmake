# pmr_enh.dll for the Windows x86 game build of the port (port/win32/EnhDll.cpp): the game's objects are
# clang-cl / MSVC ABI (port/winlink.py), the enhancements are built here with MinGW gcc (i686-w64-mingw32, e.g.
# Fedora's mingw32-cmake) and meet the game at C functions only:
#
#   mingw32-cmake -S enhancements -B build/enh32 -G Ninja -DCMAKE_BUILD_TYPE=Release -DPMR_ENH_TESTS=OFF
#   ninja -C build/enh32 pmr_enh_dll        -> pmr_enh.dll (+ pmr_enh_exports.def for the import library)
#
# The C++ runtime (libstdc++, libgcc, winpthread) is linked statically; SDL3.dll is the only other DLL.
if(WIN32 AND NOT MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4 AND TARGET pmr_enh_sdl3)
  add_library(pmr_enh_dll SHARED port/win32/EnhDll.cpp port/win32/EnhDll.def gfx/GluApi.cpp)
  set_target_properties(pmr_enh_dll PROPERTIES OUTPUT_NAME pmr_enh PREFIX "" IMPORT_PREFIX "lib")
  target_link_libraries(pmr_enh_dll PRIVATE pmr_enh_sdl3 pmr_enh_glu_core)
  target_compile_options(pmr_enh_dll PRIVATE ${PMR_ENH_WARNINGS})
  target_link_options(pmr_enh_dll PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--add-stdcall-alias
                      -Wl,--output-def,${CMAKE_CURRENT_BINARY_DIR}/pmr_enh_exports.def)
  # Release packages ship the DLL stripped (17 MB -> a few MB); developer builds keep the symbols for addr2line.
  if(NOT PMR_ENH_DEVELOPER)
    target_link_options(pmr_enh_dll PRIVATE $<$<CONFIG:Release,MinSizeRel>:-s>)
  endif()
endif()
