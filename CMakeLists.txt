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

    Tilemap/Tilemap.cpp
    Tilemap/TilemapLoader.cpp

    Collision/Collision.cpp
)

# ------------------------------------------------------------
# Executable
# ------------------------------------------------------------
add_executable(dungeon_game ${GAME_SOURCES})

# Always use console subsystem so stdout/stderr show
set_property(TARGET dungeon_game PROPERTY LINK_FLAGS "/SUBSYSTEM:CONSOLE")

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------
target_include_directories(dungeon_game PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/Player
    ${CMAKE_SOURCE_DIR}/Tilemap
    ${CMAKE_SOURCE_DIR}/Collision
)

# ------------------------------------------------------------
# SDL2 (vcpkg CONFIG mode)
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)

target_link_libraries(dungeon_game PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
)

