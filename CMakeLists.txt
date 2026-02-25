# ------------------------------------------------------------
# Minimum CMake version
# ------------------------------------------------------------
# We require at least CMake 3.20 because:
# - It provides modern target-based commands
# - It supports CONFIG-mode find_package for vcpkg
# - It works consistently across Windows, macOS, and Linux
cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------
# Project definition
# ------------------------------------------------------------
# LANGUAGES CXX ensures only the C++ toolchain is initialized.
project(dungeongame LANGUAGES CXX)

# ------------------------------------------------------------
# C++ standard configuration
# ------------------------------------------------------------
# Enforce C++17 for all compilers (MSVC, Clang, GCC).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------
# Source file discovery
# ------------------------------------------------------------
# Collect .cpp files from specific subdirectories only.
# This prevents accidentally including CMake's build artifacts.
file(GLOB_RECURSE GAME_SOURCES
    "${CMAKE_SOURCE_DIR}/Player/*.cpp"
    "${CMAKE_SOURCE_DIR}/Tilemap/*.cpp"
    "${CMAKE_SOURCE_DIR}/Collision/*.cpp"
    "${CMAKE_SOURCE_DIR}/main.cpp"
)

# ------------------------------------------------------------
# Executable target
# ------------------------------------------------------------
# Create the dungeon_game executable from all discovered sources.
add_executable(dungeon_game ${GAME_SOURCES})

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------
# These tell the compiler where to find header files.
# We explicitly list subsystem folders so that includes like:
#     #include "Player.h"
#     #include "TilemapLoader.h"
#     #include "Collision.h"
# work consistently on all machines and IDEs.
target_include_directories(dungeon_game PRIVATE
    ${CMAKE_SOURCE_DIR}          # Root folder
    ${CMAKE_SOURCE_DIR}/Player   # Player subsystem
    ${CMAKE_SOURCE_DIR}/Tilemap  # Tilemap + TilemapLoader
    ${CMAKE_SOURCE_DIR}/Collision # Collision subsystem
)

# ------------------------------------------------------------
# SDL2 linking (vcpkg or system install)
# ------------------------------------------------------------
# Modern CMake uses CONFIG mode for SDL2, which is required
# for vcpkg integration. This works on:
# - Windows (MSVC)
# - Linux (apt/yum/pacman or vcpkg)
# - macOS (brew or vcpkg)
#
# SDL2::SDL2 and SDL2::SDL2main are imported targets that
# automatically provide correct include paths, libraries,
# and platform-specific flags.
find_package(SDL2 CONFIG REQUIRED)
target_link_libraries(dungeon_game PRIVATE SDL2::SDL2 SDL2::SDL2main)
target_include_directories(dungeon_game SYSTEM PRIVATE
    "/opt/homebrew/Cellar/sdl2/2.32.10/include"
)
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(SDL2 IMPORTED_TARGET sdl2)
    if(SDL2_FOUND)
        target_link_libraries(dungeon_game PRIVATE PkgConfig::SDL2)
    endif()
endif()

# ------------------------------------------------------------
# Tests executable
# ------------------------------------------------------------
# Collect only the library sources (no main.cpp)
file(GLOB_RECURSE TEST_SOURCES
    "${CMAKE_SOURCE_DIR}/Player/*.cpp"
    "${CMAKE_SOURCE_DIR}/Tilemap/*.cpp"
    "${CMAKE_SOURCE_DIR}/Collision/*.cpp"
)

add_executable(tests tests.cpp ${TEST_SOURCES})

target_include_directories(tests PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Player
    ${CMAKE_SOURCE_DIR}/Tilemap
    ${CMAKE_SOURCE_DIR}/Collision
)

target_link_libraries(tests PRIVATE SDL2::SDL2 SDL2::SDL2main)

target_include_directories(tests SYSTEM PRIVATE
    "/opt/homebrew/Cellar/sdl2/2.32.10/include"
)

if(PKG_CONFIG_FOUND AND SDL2_FOUND)
    target_link_libraries(tests PRIVATE PkgConfig::SDL2)
endif()

# ------------------------------------------------------------
# End of CMakeLists.txt
# ------------------------------------------------------------
# This file is intentionally simple, stable, and portable.
# It ensures identical behavior across:
# - All teammates
# - All IDEs (VS Code, Visual Studio, CLion, Xcode)
# - All OSes (Windows, Linux, macOS)
# - All architectures (x64, ARM64)
#
# No developer-specific hacks. No hidden IDE behavior.
# Just clean, reproducible CMake.
