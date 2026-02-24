cmake_minimum_required(VERSION 3.10)
project(DungeonGame)

set(CMAKE_CXX_STANDARD 17)

find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

add_executable(dungeon_game main.cpp
    Player/Player.cpp
    Player/JumpController.cpp
    Player/Player.h
    Player/JumpController.h
    Player/InputHandler.cpp
    Player/InputHandler.h
    Player/CombatComponent.cpp
    Player/CombatComponent.h
    )
target_link_libraries(dungeon_game ${SDL2_LIBRARIES})