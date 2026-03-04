cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------------------------
# Define the Tilemap Editor executable.
# The target name "TilemapEditor" must be used consistently everywhere.
# ------------------------------------------------------------------------------
add_executable(TilemapEditor
    src/EditorMain.cpp
    src/TileRegistry.cpp
    src/TileRegistry.h

    # Planned editor modules (not created yet)
    # src/EditorApp.cpp
    # src/EditorApp.h
    # src/TilePalette.cpp
    # src/TilePalette.h
    # src/TilePropertiesPanel.cpp
    # src/TilePropertiesPanel.h
    # src/TilemapViewport.cpp
    # src/TilemapViewport.h
)

# ------------------------------------------------------------------------------
# Include the editor's src/ directory so headers can be included cleanly.
# ------------------------------------------------------------------------------
target_include_directories(TilemapEditor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ------------------------------------------------------------------------------
# Dependency discovery.
# If your ROOT CMakeLists already calls find_package(SDL2 ...),
# then REMOVE the SDL2 line below to avoid duplicate config loads.
# ------------------------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

# ------------------------------------------------------------------------------
# Link against SDL2, OpenGL, and the shared ImGui target.
# "imgui" must be defined in the root CMakeLists.
# ------------------------------------------------------------------------------
target_link_libraries(TilemapEditor PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    OpenGL::GL
    imgui
)

# ------------------------------------------------------------------------------
# Require C++20 for this target.
# ------------------------------------------------------------------------------
target_compile_features(TilemapEditor PRIVATE cxx_std_20)

# ------------------------------------------------------------------------------
# Windows-specific linker settings.
# /SUBSYSTEM:CONSOLE ensures a console window appears for logging.
# This block is skipped on macOS and Linux.
# ------------------------------------------------------------------------------
if (WIN32 AND MSVC)
    set_target_properties(TilemapEditor PROPERTIES
        LINK_FLAGS "/SUBSYSTEM:CONSOLE"
    )
endif()

