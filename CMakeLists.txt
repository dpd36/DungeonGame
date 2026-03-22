cmake_minimum_required(VERSION 3.20)

project(dungeongame LANGUAGES CXX)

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
    src/Collision/Collision.cpp
    # Chunk generation system
    src/Generation/TestChunkLoading.cpp
    src/Generation/ChunkTemplate.cpp
    src/Generation/ChunkTemplateLoader.cpp
    src/Generation/ChunkRegistry.cpp
    # Enemy system
    src/Enemy/Enemy.cpp
    src/EnemyHealth/EnemyHealth.cpp
    # Game core
    src/Game/Game.cpp
    # Debug system
    src/DebugSystem/DebugOverlay.cpp
    src/DebugSystem/DebugConfigLoader.cpp


    # Item system
    src/Item/Item.cpp
    src/Item/HealthPotion.cpp
    src/Item/ItemDropSystem.cpp
    src/Item/LootTable.cpp

)

# ------------------------------------------------------------
# Executable
# ------------------------------------------------------------
add_executable(dungeon_game ${GAME_SOURCES})

if(WIN32)
    set_property(TARGET dungeon_game PROPERTY LINK_FLAGS "/SUBSYSTEM:CONSOLE")
endif()

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------
target_include_directories(dungeon_game PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/Player
    ${CMAKE_SOURCE_DIR}/Player/PlayerStates
    ${CMAKE_SOURCE_DIR}/Tilemap
    ${CMAKE_SOURCE_DIR}/Collision
    ${CMAKE_SOURCE_DIR}/Item

    # Third-party libraries
    ${CMAKE_SOURCE_DIR}/Thirdparty/Include

    # Enemy include folder
    ${CMAKE_SOURCE_DIR}/Enemy

)

# ------------------------------------------------------------
# SDL2 (vcpkg CONFIG mode)
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_mixer CONFIG REQUIRED)

target_link_libraries(dungeon_game PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    SDL2_mixer::SDL2_mixer-static
)

if(PKG_CONFIG_FOUND AND SDL2_FOUND)
    target_link_libraries(tests PRIVATE PkgConfig::SDL2)
endif()


# ------------------------------------------------------------
# Post-build: Copy Assets folder to output directory
# ------------------------------------------------------------
add_custom_command(TARGET dungeon_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/Assets
        $<TARGET_FILE_DIR:dungeon_game>/Assets
)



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
