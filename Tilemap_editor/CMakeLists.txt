cmake_minimum_required(VERSION 3.20)

add_executable(Tilemap_editor
    src/EditorMain.cpp
    src/TileRegistry.cpp
)

target_include_directories(Tilemap_editor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Use the same SDL2 config mode as the main game
find_package(SDL2 CONFIG REQUIRED)

target_link_libraries(Tilemap_editor PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
)