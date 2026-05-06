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

    # Engine
    ${PROJECT_SOURCE_DIR}/src/Engine/Paths.cpp

    # Engine/Audio
    ${PROJECT_SOURCE_DIR}/src/Engine/Audio/AudioManager.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Audio/AudioPlayback.cpp

    # Engine/Core
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Init.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Loop.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Input.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.WorldRuntime.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.WorldBuild.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Save.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Load.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/GameControlLoop/GameControlLoop.Lifecycle.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/SDLWrapper.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/Time.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Core/FileSystem.cpp

    # Engine/DebugSystem
    ${PROJECT_SOURCE_DIR}/src/Engine/DebugSystem/DebugOverlay.cpp

    # Engine/Input
    ${PROJECT_SOURCE_DIR}/src/Engine/Input/InputHandler.cpp

    # Engine/Physics
    ${PROJECT_SOURCE_DIR}/src/Engine/Physics/TilemapCollision.cpp

    # Engine/Rendering
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Camera.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Camera3D.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/FontSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Renderer.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/OpenGLFunctions.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/Render3DBackend.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/TextureManager.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/TileRenderer.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/SpriteSheet.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/SpriteSheetCache.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Rendering/BackDropRenderer.cpp

    # Engine/Resources
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/SpriteDataLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/DebugConfig.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/DebugConfigLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/Tileset.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/TilesetRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/AudioRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Engine/Resources/BackdropRegistry.cpp

    # ECS Core
    ${PROJECT_SOURCE_DIR}/src/ECS/EntityRegistry.cpp

    
    # ------------------------------------------------------------
    # ECS Systems (FULL LIST — matches your filesystem)
    # ------------------------------------------------------------
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AICommon.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AISenseSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AISeparationSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AIStateSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AICombatSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AI/AIMovementSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AnimationSelectionSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AnimationSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/CameraSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/CollisionSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/CombatSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/DamageSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/EntityStateSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/DashInputSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/DropSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/ChestSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/FacingSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/HUDSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/InputSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/LightingSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/MovementSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/NetworkSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/PhysicsMovementSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/PhysicsPostSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/PickupSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/PotionUseSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/CheckpointSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/RespawnSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/RendererSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/SoftSeparationSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/CorpseSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/UIInputSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/AudioSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/UIMouseInput.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/RoomTransitionSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/ECS/Systems/Render3DSystem.cpp
    

    #Debug 
    ${PROJECT_SOURCE_DIR}/src/Game/Debug/DebugCommandExecutor.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Debug/DebugContext.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Debug/DebugSpawnService.cpp

    # Game/Factories
    ${PROJECT_SOURCE_DIR}/src/Game/Factories/MonsterFactory.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Factories/PlayerFactory.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/Factories/ProjectileFactory.cpp

    # Game/World
    ${PROJECT_SOURCE_DIR}/src/Game/World/Chunk.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ChunkRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ChunkTemplate.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ChunkConnectorValidator.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Lightmap.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Tilemap.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/TilemapLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/SpawnSafetySystem.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Random.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Spawner.cpp 
    ${PROJECT_SOURCE_DIR}/src/Game/World/EntityLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/EntityClassification.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/FloorDifficultyRules.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/BiomeSystem.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/BiomeSelector.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/GameLoader.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/SpawnConductor.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/WorldGrid.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/TilemapRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/TileMetadataRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/RoomGraph.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/ExpansionFrontier.cpp

    # Game/UI
    ${PROJECT_SOURCE_DIR}/src/Game/UI/UIManager.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/UIButtonMouseHandler.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/MainMenuScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/MenuUIButton.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/PauseMenuScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/UIScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/UITextCache.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/ConfirmationDialogScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/SettingsMenuScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/ScreenNewGameWorld.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/SaveLoadScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/DeathPopupScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/CreditsMenu.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/DebugConsoleUI.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/UI/InventoryScreen.cpp

    # Game/System
    ${PROJECT_SOURCE_DIR}/src/Game/System/BiomeSpawnRules.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/TreasureRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/InventoryItemDisplayRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/RendererSystem/RenderMainMenuScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/RendererSystem/RenderPauseMenuScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/RendererSystem/RenderSaveLoadScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/RendererSystem/RenderConfirmationDialogScreen.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/RendererSystem/RenderDeathPopupScreen.cpp

    # Game/System/SystemLoader
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadBackdrops.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadAudioResources.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadBiomeSpawnRules.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadChunkRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadTileset.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadTileMetadata.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadEntityDataIndex.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadEntityTemplates.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadChunkTemplates.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadDebugConfig.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoaderHelpers.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadSceneLayers.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadSystemFonts.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadSpriteData.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadModelAsset.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadInventoryItemDisplayRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadTreasureRegistry.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/SaveWorldSnapshot.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/LoadWorldSnapshot.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/SaveEntityData.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/System/SystemLoader/SystemLoader.cpp

    # Game/World/Generation
    ${PROJECT_SOURCE_DIR}/src/Game/World/Generation/LevelGenerator.cpp
    ${PROJECT_SOURCE_DIR}/src/Game/World/Generation/MultiLayerBFSValidator.cpp

)

# ------------------------------------------------------------
# Executable
# ------------------------------------------------------------
add_executable(dungeon_game ${GAME_SOURCES}
    src/Engine/Rendering/BackdropRenderer.cpp)

if(WIN32)
    set_property(TARGET dungeon_game PROPERTY LINK_FLAGS "/SUBSYSTEM:CONSOLE")
endif()

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------
target_include_directories(dungeon_game PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/Engine
    ${PROJECT_SOURCE_DIR}/src/Game
    ${PROJECT_SOURCE_DIR}/src/ECS
    ${PROJECT_SOURCE_DIR}/src/Tests
    ${PROJECT_SOURCE_DIR}/Config
    ${PROJECT_SOURCE_DIR}/Thirdparty/Include
)

# ------------------------------------------------------------
# SDL2 + extensions
# ------------------------------------------------------------
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_image CONFIG REQUIRED)
find_package(SDL2_mixer CONFIG REQUIRED)
find_package(SDL2_ttf CONFIG REQUIRED)
find_path(TINYGLTF_INCLUDE_DIR NAMES tiny_gltf.h REQUIRED)

target_include_directories(dungeon_game PRIVATE ${TINYGLTF_INCLUDE_DIR})

target_link_libraries(dungeon_game PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    $<IF:$<TARGET_EXISTS:SDL2_image::SDL2_image>,SDL2_image::SDL2_image,SDL2_image::SDL2_image-static>
    $<IF:$<TARGET_EXISTS:SDL2_mixer::SDL2_mixer>,SDL2_mixer::SDL2_mixer,SDL2_mixer::SDL2_mixer-static>
    $<IF:$<TARGET_EXISTS:SDL2_ttf::SDL2_ttf>,SDL2_ttf::SDL2_ttf,SDL2_ttf::SDL2_ttf-static>
    opengl32
)

# ------------------------------------------------------------
# Copy Assets
# ------------------------------------------------------------
add_custom_command(TARGET dungeon_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PROJECT_SOURCE_DIR}/src/Assets
        $<TARGET_FILE_DIR:dungeon_game>/assets
)

#------------------------------------------------------------
# Define PROJECT_ROOT for use in code (e.g., for loading config files)
#------------------------------------------------------------
add_definitions(-DPROJECT_ROOT="${CMAKE_SOURCE_DIR}")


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
