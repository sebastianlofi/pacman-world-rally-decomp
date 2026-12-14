# Packaging of the PMR program (packaging/README.md). Included from setup.cmake.
#   macOS    "Pac-Man World Rally Enhanced Port.app" (Info.plist, our placeholder icon, ad-hoc signed by the
#            script; universal when SDL3 is universal or static universal)
#   Windows  PMR.exe with the icon and version resource; static SDL3 + static CRT with
#            -DPMR_ENH_STATIC_SDL3=ON (one file)
#   Linux    install tree for linuxdeploy / appimagetool (bin/PMR, .desktop, icon)
# No game data is packaged: the setup screen imports the player's copy on first launch.

set(PMR_APP_NAME "Pac-Man World Rally Enhanced Port" CACHE STRING "Display name of the packaged program")
set(PMR_BUNDLE_ID "org.pmwr-decomp.pmr" CACHE STRING "macOS bundle identifier / app id")
set(PMR_APP_VERSION "0.1.0" CACHE STRING "Version shown in the package metadata")

target_compile_definitions(PMR PRIVATE PMR_APP_ID="${PMR_BUNDLE_ID}")

# Our own placeholder icon, drawn at build time (packaging/make_icon.cpp).
add_executable(pmr_make_icon ${CMAKE_CURRENT_LIST_DIR}/make_icon.cpp)
target_include_directories(pmr_make_icon PRIVATE ${CMAKE_CURRENT_LIST_DIR}/..)   # setup/BubbleFont.h
set(PMR_ICON_DIR ${CMAKE_CURRENT_BINARY_DIR}/pmr_icon)
set(PMR_ICON_OUTPUTS ${PMR_ICON_DIR}/icon_256.png ${PMR_ICON_DIR}/PMR.ico)
if(APPLE)
  find_program(PMR_ICONUTIL iconutil)
  if(PMR_ICONUTIL)
    list(APPEND PMR_ICON_OUTPUTS ${PMR_ICON_DIR}/PMR.icns)
  endif()
endif()
set(PMR_ICON_COMMANDS
  COMMAND ${CMAKE_COMMAND} -E make_directory ${PMR_ICON_DIR}/PMR.iconset
  COMMAND pmr_make_icon ${PMR_ICON_DIR})
if(APPLE AND PMR_ICONUTIL)
  list(APPEND PMR_ICON_COMMANDS COMMAND ${PMR_ICONUTIL} -c icns ${PMR_ICON_DIR}/PMR.iconset -o ${PMR_ICON_DIR}/PMR.icns)
endif()
add_custom_command(OUTPUT ${PMR_ICON_OUTPUTS} ${PMR_ICON_COMMANDS}
  DEPENDS pmr_make_icon COMMENT "Drawing the PMR placeholder icon" VERBATIM)
add_custom_target(pmr_icon DEPENDS ${PMR_ICON_OUTPUTS})
add_dependencies(PMR pmr_icon)

if(APPLE)
  set(MACOSX_BUNDLE_BUNDLE_NAME "${PMR_APP_NAME}")
  set_target_properties(PMR PROPERTIES
    OUTPUT_NAME "${PMR_APP_NAME}"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_LIST_DIR}/macos/Info.plist.in
    MACOSX_BUNDLE_GUI_IDENTIFIER "${PMR_BUNDLE_ID}"
    MACOSX_BUNDLE_BUNDLE_NAME "${PMR_APP_NAME}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PMR_APP_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PMR_APP_VERSION}"
    MACOSX_BUNDLE_ICON_FILE "PMR.icns"
    INSTALL_RPATH "@executable_path/../Frameworks"
    BUILD_WITH_INSTALL_RPATH ON)
  if(PMR_ICONUTIL)
    target_sources(PMR PRIVATE ${PMR_ICON_DIR}/PMR.icns)
    set_source_files_properties(${PMR_ICON_DIR}/PMR.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources GENERATED ON)
  endif()
  install(TARGETS PMR BUNDLE DESTINATION .)
elseif(WIN32)
  configure_file(${CMAKE_CURRENT_LIST_DIR}/windows/PMR.rc.in ${CMAKE_CURRENT_BINARY_DIR}/PMR.rc @ONLY)
  target_sources(PMR PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/PMR.rc ${CMAKE_CURRENT_LIST_DIR}/windows/PMR.manifest)
  if(MSVC AND PMR_ENH_STATIC_SDL3)
    # One self-contained PMR.exe: static SDL3 and the static C/C++ runtime.
    set_property(TARGET PMR pmr_enh_setup pmr_enh_import pmr_enh_content pmr_enh_core PROPERTY
                 MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  elseif(MINGW AND PMR_ENH_STATIC_SDL3)
    target_link_options(PMR PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  install(TARGETS PMR RUNTIME DESTINATION .)
else()
  include(GNUInstallDirs)
  set_target_properties(PMR PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
  install(TARGETS PMR RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  configure_file(${CMAKE_CURRENT_LIST_DIR}/linux/pmr.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/pmr.desktop @ONLY)
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/pmr.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES ${PMR_ICON_DIR}/icon_256.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME pmr.png)
endif()

# CPack: convenience archives of the install tree (the release files themselves come from the
# packaging/*/ scripts: .app zip, PMR.exe, AppImage).
set(CPACK_PACKAGE_NAME "PMR")
set(CPACK_PACKAGE_VENDOR "Pac-Man World Rally decompilation project (unofficial)")
set(CPACK_PACKAGE_VERSION "${PMR_APP_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Unofficial port.")
set(CPACK_PACKAGE_FILE_NAME "PMR-${PMR_APP_VERSION}-${CMAKE_SYSTEM_NAME}")
if(APPLE)
  set(CPACK_GENERATOR "ZIP")
elseif(WIN32)
  set(CPACK_GENERATOR "ZIP")
else()
  set(CPACK_GENERATOR "TGZ")
endif()
include(CPack)
