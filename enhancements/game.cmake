# The native 64-bit game binary: every game unit of the decomp compiled with the
# platform's own compiler (clang / gcc, PMR_ENHANCED, the hook patches applied), linked against the enhancement
# libraries instead of Win32 / OpenGL / GLU / DirectInput / FMOD / RTIME. Off by default:
#
#   cmake -S enhancements -B build/game -DPMR_GAME=ON -DPMR_DECOMP=<decomp root> -DCMAKE_BUILD_TYPE=RelWithDebInfo
#   (PMR_DECOMP may be this repository's own root: its src/ and include/ are an export of the decomp, and
#   port/game_link_report.py then takes the alias table from the published link data, port/win32/link)
#   cmake --build build/game --target pmr_game_units      # the game objects only
#   cmake --build build/game --target pmr_game            # the program (fails while the link report is not empty)
#   python3 -I enhancements/port/game_link_report.py build/game     # the classified link report
#
# The sources are a shadow copy, never the decomp's own src/: port/game_tree.py writes <build>/game_src/tree from
# `git archive <PMR_DECOMP_REF>` plus hooks/hooks.py apply, at configure time (re-run cmake to pick up new decomp
# commits; unchanged files keep their time stamps). port/game_units_exclude.txt lists the units left out.
#
# Targets
#   pmr_game_units   OBJECT library: the decomp units
#   pmr_game_shims   the game-side definitions the native link needs that no decomp unit gives on this compiler
#                    (port/game/: cl-only globals, platform shims routed to the enhancement layers)
#   pmr_game         the program
option(PMR_GAME "Build the native game binary from the decomp (needs PMR_DECOMP)" OFF)
set(PMR_DECOMP "" CACHE PATH "The decomp repository's root (PMR_GAME)")
set(PMR_DECOMP_REF "HEAD" CACHE STRING "The decomp commit pmr_game is built from (PMR_GAME)")
option(PMR_GAME_HOOKS "Apply the hook patches to the game tree (PMR_GAME)" ON)
set(PMR_GAME_FIXUPS "" CACHE FILEPATH "Optional bring-up edits applied to the game tree last (game_tree.py --fixups)")

if(PMR_GAME)
  if(NOT PMR_DECOMP OR NOT EXISTS "${PMR_DECOMP}/include/pmr/port.h")
    message(FATAL_ERROR "PMR_GAME=ON needs -DPMR_DECOMP=<the decomp's root> (with include/pmr/port.h)")
  endif()
  if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(WARNING "pmr_game: this is a ${CMAKE_SIZEOF_VOID_P}-byte-pointer target; pmr_game is the 64-bit build")
  endif()
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  set(PMR_GAME_SRC ${CMAKE_BINARY_DIR}/game_src)
  set(_hooks_arg)
  if(NOT PMR_GAME_HOOKS)
    set(_hooks_arg --no-hooks)
  endif()
  if(MINGW)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$"
       OR NOT CMAKE_GENERATOR STREQUAL "Unix Makefiles")
      message(FATAL_ERROR "Windows pmr_game requires LLVM MinGW x86_64 and Unix Makefiles")
    endif()
    list(APPEND _hooks_arg --mingw)
  endif()
  if(PMR_GAME_FIXUPS)
    list(APPEND _hooks_arg --fixups ${PMR_GAME_FIXUPS})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PMR_GAME_FIXUPS})
  endif()
  execute_process(
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/port/game_tree.py ${PMR_DECOMP} ${PMR_GAME_SRC}
            --ref ${PMR_DECOMP_REF} ${_hooks_arg}
    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "pmr_game: port/game_tree.py failed:\n${_out}${_err}")
  endif()
  string(STRIP "${_out}" _out)
  message(STATUS "${_out}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/port/game_units_exclude.txt ${CMAKE_CURRENT_SOURCE_DIR}/port/game_tree.py
    ${CMAKE_CURRENT_SOURCE_DIR}/hooks/hooks.py)

  file(STRINGS ${PMR_GAME_SRC}/units.txt _units)
  if(MINGW)
    # This unit only repeats the destructor emitted by unit_00490000.cpp on COFF.
    list(REMOVE_ITEM _units src/auto/auto_00490000.cpp)
  endif()
  list(TRANSFORM _units PREPEND ${PMR_GAME_SRC}/tree/)
  add_library(pmr_game_units OBJECT ${_units})
  # The decomp's units are C++ throughout (a few .c files hold C++ too, as for cl's /TP).
  set_source_files_properties(${_units} PROPERTIES LANGUAGE CXX)
  target_include_directories(pmr_game_units PRIVATE
    ${PMR_GAME_SRC}/tree/include ${PMR_GAME_SRC}/tree/src ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(pmr_game_units PRIVATE PMR_ENHANCED=1)
  if(PMR_ENH_DEVELOPER)
    # The developer hooks in the units (hooks/20-dev-probe.patch: PMR_ENH_PROBE, the fixed seed) test it as well.
    target_compile_definitions(pmr_game_units PRIVATE PMR_ENH_DEVELOPER=1)
  endif()
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # -fms-extensions: anonymous struct members, MSVC spellings port.h leaves to the compiler. The game's code
    # type-puns through views, so no strict aliasing; signed overflow wraps as on x86 with cl. No RTTI: the game
    # has no dynamic_cast / typeid and cl built it without /GR (and every local view of a class would emit its own
    # typeinfo).
    # -ffp-contract=off: every float operation rounds on its own, as the game's x86 code does. Without it clang on
    # arm64 fuses a * b + c into one rounded operation, and the game then takes other branches than the x86-64 builds.
    target_compile_options(pmr_game_units PRIVATE -x c++ -fms-extensions -fno-rtti -fno-strict-aliasing -fwrapv -ffp-contract=off -w)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(pmr_game_units PRIVATE -x c++ -fpermissive -fms-extensions -fno-rtti -fno-strict-aliasing -fwrapv -ffp-contract=off -w)
  endif()

  add_library(pmr_game_shims STATIC
    port/game/GameGlobals.cpp
    port/game/PlatformShims.cpp
    port/game/GameTrap.cpp
    port/game/BringUpCmdLine.cpp
  )
  target_include_directories(pmr_game_shims PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PMR_GAME_SRC}/tree/include)
  target_compile_definitions(pmr_game_shims PRIVATE PMR_ENHANCED=1)
  target_link_libraries(pmr_game_shims PUBLIC pmr_enh_core)
  if(TARGET pmr_enh_sdl3)
    target_link_libraries(pmr_game_shims PUBLIC pmr_enh_sdl3)   # hooks::TicksNs / SaveRoot (RuntimeSDL3)
  endif()
  target_compile_options(pmr_game_shims PRIVATE ${PMR_ENH_WARNINGS})

  add_executable(pmr_game $<TARGET_OBJECTS:pmr_game_units>)
  if(MINGW)
    # Keep game window stubs private. SDL and the CRT need the real Windows imports.
    foreach(sym IN ITEMS MessageBoxA IsIconic GetDC ClientToScreen DestroyWindow RegisterClassExA
            CreateWindowExA CoUninitialize ReleaseDC GetDesktopWindow GetDeviceCaps SetPixelFormat
            ShowWindow ChoosePixelFormat GetActiveWindow PeekMessageA LoadIconA LoadCursorA
            GetStockObject GetModuleHandleA DefWindowProcA PostQuitMessage ShowCursor
            ChangeDisplaySettingsA SHGetSpecialFolderPathA)
      target_compile_definitions(pmr_game_units PRIVATE ${sym}=pmr_shim_${sym})
      target_compile_definitions(pmr_game_shims PRIVATE ${sym}=pmr_shim_${sym})
    endforeach()
    target_link_libraries(pmr_game PRIVATE ws2_32 winmm)
    target_link_options(pmr_game PRIVATE -static)
    set(PMR_GAME_RESOURCE "" CACHE FILEPATH "Optional Windows x64 icon and version COFF object")
    if(PMR_GAME_RESOURCE)
      target_sources(pmr_game PRIVATE "${PMR_GAME_RESOURCE}")
    endif()
    if(NOT PMR_ENH_DEVELOPER AND PMR_ENH_STATIC_SDL3 AND PMR_GAME_BRIDGE
       AND EXISTS "${CMAKE_BINARY_DIR}/game_bridge/bridge.cmake")
      set_target_properties(pmr_game PROPERTIES WIN32_EXECUTABLE TRUE
        OUTPUT_NAME "PacManWorldRally-${PMR_APP_VERSION}-Windows-x64")
      target_link_options(pmr_game PRIVATE -s)
    endif()
  endif()
  set(_libs pmr_game_shims pmr_enh_net_stub pmr_enh_glu)
  foreach(_t pmr_enh_sdl3 pmr_enh_ffgl_shim pmr_enh_ffgl_sdlgpu pmr_enh_audio pmr_enh_movie_sdl3)
    if(TARGET ${_t})
      list(APPEND _libs ${_t})
    else()
      message(WARNING "pmr_game: ${_t} is not built here (SDL3 missing?); the link will miss what it gives")
    endif()
  endforeach()
  # port.cmake (included after this file) defines the 64-bit pack loader targets.
  target_sources(pmr_game PRIVATE $<$<TARGET_EXISTS:pmr_enh_port_game64>:$<TARGET_OBJECTS:pmr_enh_port_game64>>)
  target_link_libraries(pmr_game PRIVATE ${_libs} $<$<TARGET_EXISTS:pmr_enh_port_packs>:pmr_enh_port_packs>)
  # The renderer (GL shim + SDL_GPU backend), as an object of the program: its static initialiser installs the
  # GL context before the game's caps probe and registers it with the SDL3 runtime (port/game/GameRenderer.cpp).
  if(TARGET pmr_enh_ffgl_sdlgpu AND TARGET pmr_enh_sdl3)
    target_sources(pmr_game PRIVATE port/game/GameRenderer.cpp)
    set_source_files_properties(port/game/GameRenderer.cpp PROPERTIES COMPILE_OPTIONS "${PMR_ENH_WARNINGS}")
  endif()

  # The bring-up bridge (port/game_link_report.py --bridge writes <build>/game_bridge/): aliases where the registers
  # agree, traps for the rest, duplicate definitions weakened. Target pmr_game_report builds the objects and runs
  # the report with --bridge; a later build of pmr_game re-configures and links with it.
  option(PMR_GAME_BRIDGE "Link pmr_game with the generated bring-up bridge (PMR_GAME)" ON)
  set(PMR_GAME_PORT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/port)
  find_program(PMR_OBJCOPY NAMES llvm-objcopy objcopy HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin)
  if(PMR_GAME_BRIDGE AND EXISTS ${CMAKE_BINARY_DIR}/game_bridge/bridge.cmake)
    if(NOT PMR_OBJCOPY AND NOT MINGW)
      message(FATAL_ERROR "pmr_game bridge: needs llvm-objcopy or objcopy (duplicate definitions are weakened)")
    endif()
    include(${CMAKE_BINARY_DIR}/game_bridge/bridge.cmake)
  endif()
  add_custom_target(pmr_game_report
    COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/port/game_link_report.py ${CMAKE_BINARY_DIR} --bridge
    VERBATIM)
  add_dependencies(pmr_game_report ${_libs} pmr_enh_port_packs pmr_enh_port_game64)   # port.cmake defines the last two   # the units: build pmr_game_units first (-k: the report lists what failed)

  if(MINGW)
    add_dependencies(pmr_game_report pmr_game_units)
  endif()
  # What game_link_report.py reads: the objects and libraries of the link, in link order.
  file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/pmr_game_link.txt CONTENT
"objects\t$<JOIN:$<TARGET_OBJECTS:pmr_game_units>,\t>
extra_objects\t$<$<TARGET_EXISTS:pmr_enh_port_game64>:$<JOIN:$<TARGET_OBJECTS:pmr_enh_port_game64>,\t>>
decomp\t${PMR_DECOMP}
game_src\t${PMR_GAME_SRC}
compiler\t${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}
system\t${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR}
")
endif()
