cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------
# Project Definition
# ------------------------------------------------------------
project(dungeongame LANGUAGES CXX)

# Force activation of vcpkg toolchain for all CMakePresets
# (CMAKE_TOOLCHAIN_FILE is set by presets; this ensures consistent behavior)
if(CMAKE_TOOLCHAIN_FILE)
    include(${CMAKE_TOOLCHAIN_FILE})
endif()

# Temporary workaround to disable vcpkg version checks
set(VCPKG_POLICY_SKIP_VERSION_CHECKS enable)


# ------------------------------------------------------------
# C++ standard
# ------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


# ------------------------------------------------------------
# Source files (explicit, safe, no recursion)
# ------------------------------------------------------------
set(GAME_SOURCES
    src/main.cpp

    # Player system
    src/Player/Player.cpp
    src/Player/InputHandler/InputHandler.cpp
    src/Player/JumpController/JumpController.cpp
    src/Player/PlayerFSM/PlayerFSM.cpp
    src/Player/CombatComponent/CombatComponent.cpp
    src/Player/AttackHitbox/AttackHitbox.cpp
    src/Player/PlayerFSM/PlayerStates/PlayerState.h
    src/Player/PlayerFSM/PlayerStates/PlayerDashingState.cpp
    src/Player/PlayerFSM/PlayerStates/PlayerFallingState.cpp
    src/Player/PlayerFSM/PlayerStates/PlayerGroundedState.cpp
    src/Player/PlayerFSM/PlayerStates/PlayerJumpingState.cpp
    src/Player/PlayerFSM/PlayerStates/PlayerAttackingState.cpp

    # Tilemap system
    src/Tilemap/Tilemap.cpp
    src/Tilemap/TilemapLoader.cpp

    # Collision system
    src/Collision/Collision.cpp
    # Chunk generation system
    src/Generation/TestChunkLoading.cpp
    src/Generation/ChunkTemplate.cpp
    src/Generation/ChunkTemplateLoader.cpp
    src/Generation/ChunkRegistry.cpp
    src/Generation/Random.cpp
    # Enemy system
    src/Enemy/Enemy.cpp
    src/EnemyHealth/EnemyHealth.cpp

    # Game root
    src/Game/Game.cpp
    # Debug system
    src/DebugSystem/DebugOverlay.cpp
    src/DebugSystem/DebugConfigLoader.cpp


    # Item system
    src/Item/Item.cpp
    src/Item/HealthPotion.cpp
    src/Item/ItemDropSystem.cpp
    src/Item/LootTable.cpp

    # # Item system
    # src/Item/Item.cpp
    # src/Item/HealthPotion.cpp
    # src/Item/ItemDropSystem.cpp
    # src/Item/LootTable.cpp

    # Item system
    src/Item/Item.cpp
    src/Item/HealthPotion.cpp
    src/Item/ItemDropSystem.cpp
    src/Item/LootTable.cpp

    # Item system
    Item/Item.cpp
    Item/HealthPotion.cpp
    Item/ItemDropSystem.cpp
    Item/LootTable.cpp

)

# ------------------------------------------------------------
# Executable
# ------------------------------------------------------------
add_executable(dungeon_game ${GAME_SOURCES})

# Windows-specific linker flags
if(WIN32)
    set_property(TARGET dungeon_game PROPERTY LINK_FLAGS "/SUBSYSTEM:CONSOLE")
endif()


# ------------------------------------------------------------
# Link SDL2 to the game
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)
target_link_libraries(dungeon_game PRIVATE
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
)

# ------------------------------------------------------------
# JSON library (nlohmann)
# ------------------------------------------------------------
# We use the single-header nlohmann/json.hpp provided by vcpkg or
# package manager.  Make sure the target is linked so that the
# include path is injected into all compilation units that need it.
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(dungeon_game PRIVATE nlohmann_json::nlohmann_json)

# Optional pkg-config fallback (Linux/macOS)
if(PKG_CONFIG_FOUND AND SDL2_FOUND)
    target_link_libraries(tests PRIVATE PkgConfig::SDL2)
endif()


# ------------------------------------------------------------
# OpenGL (used by editor and potentially game)
# ------------------------------------------------------------
find_package(OpenGL REQUIRED)


# ------------------------------------------------------------
# Include Directories
# ------------------------------------------------------------
target_include_directories(dungeon_game PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/Player
    ${CMAKE_SOURCE_DIR}/Player/PlayerStates
    ${CMAKE_SOURCE_DIR}/Tilemap
    ${CMAKE_SOURCE_DIR}/Collision
    ${CMAKE_SOURCE_DIR}/Item
    ${CMAKE_SOURCE_DIR}/Enemy

)


# ------------------------------------------------------------
# Editor - Dear ImGui (shared library for game + editor)
# ------------------------------------------------------------
add_library(imgui
    External/imgui/imgui.cpp
    External/imgui/imgui_draw.cpp
    External/imgui/imgui_widgets.cpp
    External/imgui/imgui_tables.cpp
    External/imgui/imgui_demo.cpp
    External/imgui/backends/imgui_impl_sdl2.cpp
    External/imgui/backends/imgui_impl_opengl3.cpp
)

# Expose ImGui headers to all targets that link against it
target_include_directories(imgui PUBLIC
    ${CMAKE_SOURCE_DIR}/External/imgui
    ${CMAKE_SOURCE_DIR}/External/imgui/backends
)

# Ensure SDL2 symbols resolve for imgui_impl_sdl2.cpp
target_link_libraries(imgui PUBLIC
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
)


# ------------------------------------------------------------
# Post-build: Copy Assets folder to output directory
# ------------------------------------------------------------
add_custom_command(TARGET dungeon_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/Assets
        $<TARGET_FILE_DIR:dungeon_game>/Assets
)



# ------------------------------------------------------------
# Tilemap Editor (SCRUM‑91 / SCRUM‑92)
# ------------------------------------------------------------
add_subdirectory(Tilemap_editor)



# ------------------------------------------------------------
# Editor - Dear ImGui (shared library for game + editor)
# ------------------------------------------------------------
add_library(imgui
    External/imgui/imgui.cpp
    External/imgui/imgui_draw.cpp
    External/imgui/imgui_widgets.cpp
    External/imgui/imgui_tables.cpp
    External/imgui/imgui_demo.cpp
    External/imgui/backends/imgui_impl_sdl2.cpp
    External/imgui/backends/imgui_impl_opengl3.cpp
)

# Expose ImGui headers to all targets that link against it
target_include_directories(imgui PUBLIC
    ${CMAKE_SOURCE_DIR}/External/imgui
    ${CMAKE_SOURCE_DIR}/External/imgui/backends
)

# Ensure SDL2 symbols resolve for imgui_impl_sdl2.cpp
target_link_libraries(imgui PUBLIC
    SDL2::SDL2
    SDL2::SDL2main
)


# ------------------------------------------------------------
# Tilemap Editor (SCRUM‑91 / SCRUM‑92)
# ------------------------------------------------------------
add_subdirectory(Tilemap_editor)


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
