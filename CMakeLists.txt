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
    main.cpp

    Player/Player.cpp
    Player/InputHandler.cpp
    Player/JumpController.cpp
    Player/PlayerFSM.cpp
    Player/CombatComponent.cpp
    Player/AttackHitbox.cpp
    Player/PlayerStates/PlayerState.h
    Player/PlayerStates/PlayerDashingState.cpp
    Player/PlayerStates/PlayerFallingState.cpp
    Player/PlayerStates/PlayerGroundedState.cpp
    Player/PlayerStates/PlayerJumpingState.cpp
    Player/PlayerStates/PlayerAttackingState.cpp

    Tilemap/Tilemap.cpp
    Tilemap/TilemapLoader.cpp

    Collision/Collision.cpp

    # Enemy system
    Enemy/Enemy.cpp
    EnemyHealth/EnemyHealth.cpp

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

if(WIN32)
    set_property(TARGET dungeon_game PROPERTY LINK_FLAGS "/SUBSYSTEM:CONSOLE")
endif()

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------
target_include_directories(dungeon_game PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Player
    ${CMAKE_SOURCE_DIR}/Player/PlayerStates
    ${CMAKE_SOURCE_DIR}/Tilemap
    ${CMAKE_SOURCE_DIR}/Collision
    ${CMAKE_SOURCE_DIR}/Item
    ${CMAKE_SOURCE_DIR}/Enemy
)

# ------------------------------------------------------------
# SDL2 (vcpkg CONFIG mode)
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)

target_link_libraries(dungeon_game PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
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
