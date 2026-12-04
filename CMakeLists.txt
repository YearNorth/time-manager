# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 YearNorth
# Same build as EasyMatrix and QuickOverlay: no Xcode, no plugin template. macOS arm64 links to the
# OBS.app installed on this Mac; Windows x64/ARM64 is cross-compiled with clang-cl (cmake/*-clang-cl.cmake).
cmake_minimum_required(VERSION 3.24)
project(time-manager VERSION 1.2.0 LANGUAGES CXX)
# The OBS release this plugin is built and verified against (same as EasyMatrix).
set(TIMEMANAGER_TESTED_OBS "33.0.1")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Export only the module entry points.
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()

set(OBS_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.deps/obs-src" CACHE PATH "OBS headers (libobs, frontend/api)")
set(OBS_APP_PATH "/Applications/OBS.app" CACHE PATH "Installed OBS application on macOS")
set(OBS_INSTALL_PATH "C:/Program Files/obs-studio" CACHE PATH "Installed OBS directory on Windows")
set(OBS_IMPORT_LIBS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/obs-libs" CACHE PATH "obs.lib and obs-frontend-api.lib on Windows")
set(SIMDE_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.deps/simde-0.8.2" CACHE PATH "SIMDe headers required by libobs")

# In a cross build .deps/qt6 is the host Qt (QT_HOST_PATH); the toolchain points at the target Qt.
if(NOT CMAKE_CROSSCOMPILING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.deps/qt6/lib/cmake/Qt6/Qt6Config.cmake")
  list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.deps/qt6")
endif()
# OBS 33.0.1 ships Qt 6.11.1.
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Widgets)

if(NOT EXISTS "${OBS_SOURCE_DIR}/libobs/obs.h")
  message(FATAL_ERROR "OBS headers missing: run scripts/bootstrap-macos.py (and scripts/bootstrap-windows-cross.sh for Windows).")
endif()
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/obs-config")
file(WRITE "${CMAKE_BINARY_DIR}/obs-config/obsconfig.h" "#pragma once\n#define OBS_RELEASE_CANDIDATE 0\n#define OBS_BETA 0\n")
add_library(OBS::libobs SHARED IMPORTED)
add_library(OBS::obs-frontend-api SHARED IMPORTED)
set_target_properties(OBS::libobs PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES "${OBS_SOURCE_DIR}/libobs;${CMAKE_BINARY_DIR}/obs-config;${SIMDE_INCLUDE_DIR}")
set_target_properties(OBS::obs-frontend-api PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES "${OBS_SOURCE_DIR}/frontend/api")
if(APPLE)
  set_target_properties(OBS::libobs PROPERTIES
    IMPORTED_LOCATION "${OBS_APP_PATH}/Contents/Frameworks/libobs.framework/libobs")
  set_target_properties(OBS::obs-frontend-api PROPERTIES
    IMPORTED_LOCATION "${OBS_APP_PATH}/Contents/Frameworks/libobs-frontend-api.1.dylib")
elseif(WIN32)
  set_target_properties(OBS::libobs PROPERTIES
    IMPORTED_IMPLIB "${OBS_IMPORT_LIBS}/obs.lib"
    IMPORTED_LOCATION "${OBS_INSTALL_PATH}/bin/64bit/obs.dll")
  set_target_properties(OBS::obs-frontend-api PROPERTIES
    IMPORTED_IMPLIB "${OBS_IMPORT_LIBS}/obs-frontend-api.lib"
    IMPORTED_LOCATION "${OBS_INSTALL_PATH}/bin/64bit/obs-frontend-api.dll")
else()
  message(FATAL_ERROR "TimeManager targets macOS and Windows.")
endif()

file(GLOB TIMEMANAGER_LOCALES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/locale/*.ini")

# Timers, message and their saved format: QtCore only, no OBS, with tests of their own.
add_library(tm-model STATIC
  src/model/timer.cpp src/model/timer.hpp
  src/model/integration.cpp src/model/integration.hpp
  src/model/locale-text.cpp src/model/locale-text.hpp)
target_include_directories(tm-model PUBLIC src)
target_link_libraries(tm-model PUBLIC Qt6::Core)

add_library(time-manager MODULE
  src/plugin-main.cpp
  src/controller/timer-controller.cpp src/controller/timer-controller.hpp
  src/obs/board.cpp src/obs/board.hpp
  src/obs/timer-source.cpp src/obs/timer-source.hpp
  src/obs/element-source.cpp src/obs/element-source.hpp
  src/obs/element-scene.cpp src/obs/element-scene.hpp
  src/obs/channel-hub.cpp src/obs/channel-hub.hpp
  src/obs/channel-renderer.cpp src/obs/channel-renderer.hpp
  src/obs/integration.cpp src/obs/integration.hpp
  src/obs/remote.cpp src/obs/remote.hpp lib/obs-websocket-api.h
  src/obs/locale.cpp
  src/ui/about.cpp src/ui/about.hpp
  src/ui/look.cpp src/ui/look.hpp
  src/surface/render-surface.cpp src/surface/render-surface.hpp
  src/ui/style-editor.cpp src/ui/style-editor.hpp
  src/ui/style-preview.cpp src/ui/style-preview.hpp
  src/ui/timer-dialog.cpp src/ui/timer-dialog.hpp
  src/ui/timer-table.cpp src/ui/timer-table.hpp
  src/ui/timer-dock.cpp src/ui/timer-dock.hpp)
target_include_directories(time-manager PRIVATE src lib)
# The words the user reads, built into the plugin (src/obs/locale.cpp): right whatever folder OBS
# loads it from. data/locale is still installed beside it, as before.
qt_add_resources(time-manager time-manager-locale PREFIX "/time-manager/locale"
  BASE "${CMAKE_CURRENT_SOURCE_DIR}/data/locale" FILES ${TIMEMANAGER_LOCALES})
target_link_libraries(time-manager PRIVATE tm-model OBS::libobs OBS::obs-frontend-api Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_definitions(time-manager PRIVATE QT_NO_KEYWORDS
  TIMEMANAGER_VERSION="${PROJECT_VERSION}" TIMEMANAGER_TESTED_OBS="${TIMEMANAGER_TESTED_OBS}")
set_target_properties(time-manager PROPERTIES PREFIX "")

if(APPLE)
  # OBS reads the module's data (locale/) from the bundle's Resources folder.
  target_sources(time-manager PRIVATE ${TIMEMANAGER_LOCALES})
  set_source_files_properties(${TIMEMANAGER_LOCALES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/locale)
  set_target_properties(time-manager PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION plugin
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
    BUILD_RPATH "${OBS_APP_PATH}/Contents/Frameworks"
    INSTALL_RPATH "@executable_path/../Frameworks")
  # Ad hoc signature of the whole bundle, resources included: a target of its own, run on every
  # build, so a changed locale file never leaves the signature stale.
  add_custom_target(time-manager-sign ALL
    COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:time-manager>"
    DEPENDS time-manager
    VERBATIM)
  install(TARGETS time-manager LIBRARY DESTINATION . BUNDLE DESTINATION .)
else()
  enable_language(RC)
  configure_file(cmake/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/version.rc" @ONLY)
  target_sources(time-manager PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
  # OBS plugins folder layout: time-manager/bin/64bit/time-manager.dll + time-manager/data/.
  # Both the x64 and the ARM64 OBS packages use bin/64bit.
  install(TARGETS time-manager RUNTIME DESTINATION time-manager/bin/64bit LIBRARY DESTINATION time-manager/bin/64bit)
  install(FILES ${TIMEMANAGER_LOCALES} DESTINATION time-manager/data/locale)
endif()

foreach(_target tm-model time-manager)
  if(MSVC)
    target_compile_options(${_target} PRIVATE /W4)
  else()
    target_compile_options(${_target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()

# Tests run on the build machine only: not in a cross build.
option(TIMEMANAGER_BUILD_TESTS "Build the tests" ON)
if(TIMEMANAGER_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  foreach(_test timer integration locale)
    add_executable(tm-${_test}-tests tests/${_test}-tests.cpp)
    target_link_libraries(tm-${_test}-tests PRIVATE tm-model)
    target_compile_definitions(tm-${_test}-tests PRIVATE TIMEMANAGER_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME ${_test} COMMAND tm-${_test}-tests)
  endforeach()
endif()
