cmake_minimum_required(VERSION 3.20)

project(dungeongame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------
# Source files (explicit, matches your real src/ tree)
# ------------------------------------------------------------
set(GAME_SOURCES
    # Entry point
    ${PROJECT_SOURCE_DIR}/src/main.cpp

    # Engine/Core
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/SDLWrapper.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/Time.cpp

    # Engine/DebugSystem
    ${PROJECT_SOURCE_DIR}/src/Engine/DebugSystem/DebugOverlay.cpp

    # Engine/Input
    ${PROJECT_SOURCE_DIR}/src/Engine/Input/InputHandler.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Input/InputSystem.cpp

    # Engine/Physics
    ${PROJECT_SOURCE_DIR}/src/Engine/Physics/CollisionSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Physics/TilemapCollision.cpp

    # Engine/Rendering
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Camera.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Renderer.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/TextureManager.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/TileRenderer.cpp

    # Engine/Resources
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/AssetLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/ChunkTemplateLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/DebugConfig.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/DebugConfigLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/Tileset.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/TilesetLoader.cpp
    # NEW: Add DifficultyConfigLoader here
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/DifficultyConfigLoader.cpp

    # Game/Player
    ${PROJECT_SOURCE_DIR}/src/Game/Player/Player.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/AttackHitbox/AttackHitbox.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/CombatComponent/CombatComponent.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/JumpController/JumpController.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerFSM.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerAttackingState.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerDashingState.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerFallingState.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerGroundedState.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Player/PlayerFSM/PlayerJumpingState.cpp

    # Game/Systems/Enemy
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Enemy/Enemy.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Enemy/EnemyHealth.cpp

    # Game/Systems/Item
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Item/HealthPotion.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Item/Item.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Item/ItemDropSystem.cpp

    # Game/Systems/Level
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Level/LevelSystem.cpp

    # Game/Systems/Loot
    ${PROJECT_SOURCE_DIR}/src/Game/Systems/Loot/LootTable.cpp

    # Game/World
    ${PROJECT_SOURCE_DIR}/src/Game/World/Chunk.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ChunkRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ChunkTemplate.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Tilemap.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/TilemapLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/SpawnSafetySystem.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Random.cpp

    # Game/World/Generation
    ${PROJECT_SOURCE_DIR}/src/Game/World/Generation/Levelgenerator.cpp

    # Game States
    ${PROJECT_SOURCE_DIR}/src/States/MainMenuState.cpp
    ${PROJECT_SOURCE_DIR}/src/States/PlayingState.cpp
    ${PROJECT_SOURCE_DIR}/src/States/PauseState.cpp

    # Buttons/UI
    ${PROJECT_SOURCE_DIR}/src/Buttons/Button.cpp
    ${PROJECT_SOURCE_DIR}/src/Buttons/UIButton.cpp

    # Tests
    ${PROJECT_SOURCE_DIR}/src/Tests/TestChunkLoading.cpp
    ${PROJECT_SOURCE_DIR}/src/Tests/tests.cpp

    # Config
    ${PROJECT_SOURCE_DIR}/Config/RendererConfigLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Config/TileConfig.cpp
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
    ${CMAKE_SOURCE_DIR}/Config
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/Engine
    ${PROJECT_SOURCE_DIR}/src/Game
    ${PROJECT_SOURCE_DIR}/src/Tests
    ${PROJECT_SOURCE_DIR}/Thirdparty/Include
)

# ------------------------------------------------------------
# SDL2 + extensions
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_image CONFIG REQUIRED)
find_package(SDL2_mixer CONFIG REQUIRED)
find_package(SDL2_ttf CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(dungeon_game PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    $<IF:$<TARGET_EXISTS:SDL2_image::SDL2_image>,SDL2_image::SDL2_image,SDL2_image::SDL2_image-static>
    $<IF:$<TARGET_EXISTS:SDL2_mixer::SDL2_mixer>,SDL2_mixer::SDL2_mixer,SDL2_mixer::SDL2_mixer-static>
    $<IF:$<TARGET_EXISTS:SDL2_ttf::SDL2_ttf>,SDL2_ttf::SDL2_ttf,SDL2_ttf::SDL2_ttf-static>
    nlohmann_json::nlohmann_json
)

# ------------------------------------------------------------
# Copy Assets
# ------------------------------------------------------------
add_custom_command(TARGET dungeon_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PROJECT_SOURCE_DIR}/src/Assets
        $<TARGET_FILE_DIR:dungeon_game>/Assets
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
# Expose ImGui headers to all targets that link against it (game and editor).
target_include_directories(imgui PUBLIC
    ${CMAKE_SOURCE_DIR}/External/imgui
    ${CMAKE_SOURCE_DIR}/External/imgui/backends
)
# FIX: Ensure SDL.h is found by imgui_impl_sdl2.cpp
target_link_libraries(imgui PUBLIC
    SDL2::SDL2
    SDL2::SDL2main
)

# ------------------------------------------------------------
# Tilemap Editor (SCRUM‑91 / SCRUM‑92)
# ------------------------------------------------------------

# add_subdirectory(Tilemap_editor)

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