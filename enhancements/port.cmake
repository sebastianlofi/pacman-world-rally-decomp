# 64-bit pack loading: the record schema, the relocation census and the
# translator from 32-bit pack records to native structs. The record definitions are the decomp's
# (include/pmr/DataPack.h, include/pmr/PackRecords.h):
#
#   cmake -S enhancements -B build/enh -DPMR_DECOMP_INCLUDE=<decomp>/include
#
# Targets (only with PMR_DECOMP_INCLUDE)
#   pmr_enh_port_packs  PackSchema / PackCensus / PackTranslate
#   pmr_pack_census     census / translation check on the player's own PC packs
#   pmr_pack_load       every PC pack through the 64-bit loader (PackLoader), checked
#   pmr_enh_port_game64 (64-bit only) DataPackLoad64.cpp: the loader functions for the 64-bit game link
#   pmr_enh_port_tests  synthetic-pack tests (no game data; also pmr_enh_port_loader_tests, pmr_enh_port_script_tests)
set(PMR_DECOMP_INCLUDE "" CACHE PATH "The decomp's include/ folder (pmr/DataPack.h, pmr/PackRecords.h)")

if(PMR_DECOMP_INCLUDE AND EXISTS "${PMR_DECOMP_INCLUDE}/pmr/PackRecords.h")
  add_library(pmr_enh_port_packs STATIC
    port/PackSchema.cpp
    port/PackSchema_Course.cpp
    port/PackSchema_Thing.cpp
    port/PackSchema_Script.cpp
    port/PackCensus.cpp
    port/PackTranslate.cpp
    port/PackRoots.cpp
    port/PackLoader.cpp
  )
  target_include_directories(pmr_enh_port_packs PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_include_directories(pmr_enh_port_packs PRIVATE ${PMR_DECOMP_INCLUDE})
  target_link_libraries(pmr_enh_port_packs PUBLIC pmr_enh_content)
  target_compile_options(pmr_enh_port_packs PRIVATE ${PMR_ENH_WARNINGS})

  add_executable(pmr_pack_census port/pmr_pack_census.cpp)
  target_link_libraries(pmr_pack_census PRIVATE pmr_enh_port_packs)
  target_compile_options(pmr_pack_census PRIVATE ${PMR_ENH_WARNINGS})

  add_executable(pmr_pack_load port/pmr_pack_load.cpp)
  target_include_directories(pmr_pack_load PRIVATE ${PMR_DECOMP_INCLUDE})
  target_link_libraries(pmr_pack_load PRIVATE pmr_enh_port_packs)
  target_compile_options(pmr_pack_load PRIVATE ${PMR_ENH_WARNINGS})

  # The 64-bit definitions of the decomp's x86-32-only loader functions (DataPack_Base, UpdatePointers): an object
  # library for the 64-bit game link; built here so that it keeps compiling against the decomp's headers.
  if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT (MSVC AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
    add_library(pmr_enh_port_game64 OBJECT port/DataPackLoad64.cpp)
    target_include_directories(pmr_enh_port_game64 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PMR_DECOMP_INCLUDE})
    target_compile_definitions(pmr_enh_port_game64 PRIVATE PMR_ENHANCED=1)
    target_compile_options(pmr_enh_port_game64 PRIVATE ${PMR_ENH_WARNINGS})
  endif()

  if(PMR_ENH_TESTS)
    add_executable(pmr_enh_port_tests tests/test_port_packs.cpp)
    target_include_directories(pmr_enh_port_tests PRIVATE ${PMR_DECOMP_INCLUDE})
    target_link_libraries(pmr_enh_port_tests PRIVATE pmr_enh_port_packs)
    target_compile_options(pmr_enh_port_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_port_tests COMMAND pmr_enh_port_tests)
    add_executable(pmr_enh_port_loader_tests tests/test_port_loader.cpp)
    target_include_directories(pmr_enh_port_loader_tests PRIVATE ${PMR_DECOMP_INCLUDE})
    target_link_libraries(pmr_enh_port_loader_tests PRIVATE pmr_enh_port_packs)
    target_compile_options(pmr_enh_port_loader_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_port_loader_tests COMMAND pmr_enh_port_loader_tests)
    add_executable(pmr_enh_port_script_tests tests/test_port_script.cpp)
    target_include_directories(pmr_enh_port_script_tests PRIVATE ${PMR_DECOMP_INCLUDE})
    target_link_libraries(pmr_enh_port_script_tests PRIVATE pmr_enh_port_packs)
    target_compile_options(pmr_enh_port_script_tests PRIVATE ${PMR_ENH_WARNINGS})
    add_test(NAME pmr_enh_port_script_tests COMMAND pmr_enh_port_script_tests)
  endif()
else()
  message(STATUS "pmr port packs: PMR_DECOMP_INCLUDE not set (or no pmr/PackRecords.h there); skipped")
endif()
