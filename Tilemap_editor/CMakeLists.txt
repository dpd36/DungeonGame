cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------------------------
# Tilemap Editor Executable
# ------------------------------------------------------------------------------
add_executable(TilemapEditor
    src/EditorMain.cpp

    # Core editor application
    src/Editor/EditorApp.cpp
    src/Editor/EditorApp.h

    # Settings subsystem
    src/Editor/Settings/EditorSettings.cpp
    src/Editor/Settings/EditorSettings.h

    # Grid rendering subsystem
    src/Editor/Grid/GridRenderer.cpp
    src/Editor/Grid/GridRenderer.h

    # Panels
    src/Editor/Panels/MenuBarPanel.cpp
    src/Editor/Panels/MenuBarPanel.h
    src/Editor/Panels/ToolsPanel.cpp
    src/Editor/Panels/ToolsPanel.h
    src/Editor/Panels/TilemapViewportPanel.cpp
    src/Editor/Panels/TilemapViewportPanel.h
    src/Editor/Panels/TileRegistryPanel.cpp
    src/Editor/Panels/TileRegistryPanel.h
    src/Editor/Panels/LayoutManagerPanel.cpp
    src/Editor/Panels/LayoutManagerPanel.h

    # Shared editor interfaces
    src/EditorPanel.h
    src/Editor/LayoutManager.cpp
    src/Editor/LayoutManager.h

    # Tile registry (shared with engine/editor)
    src/TileRegistry.cpp
    src/TileRegistry.h
    src/TileDefinition.h
    src/CollisionType.h
)

# ------------------------------------------------------------------------------
# Include paths
# ------------------------------------------------------------------------------
target_include_directories(TilemapEditor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/json
)

# ------------------------------------------------------------------------------
# Dependencies
# ------------------------------------------------------------------------------
# find_package(OpenGL REQUIRED) -- moved to root CMakeLists.txt to be shared
# with game executable. Inherited by editor from root scope.

target_link_libraries(TilemapEditor PRIVATE
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
    OpenGL::GL
    imgui
)

# ------------------------------------------------------------------------------
# C++ Standard
# ------------------------------------------------------------------------------
target_compile_features(TilemapEditor PRIVATE cxx_std_20)

# ------------------------------------------------------------------------------
# Windows-specific linker settings
# ------------------------------------------------------------------------------
if (WIN32 AND MSVC)
    set_target_properties(TilemapEditor PROPERTIES
        LINK_FLAGS "/SUBSYSTEM:CONSOLE"
    )
endif()
