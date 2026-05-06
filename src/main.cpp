#include "Engine/Core/GameControlLoop.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "Game/World/ChunkRegistry.h"
#include "Game/World/GameLoader.h"
#include "Game/World/EntityLoader.h"
#include "Engine/Paths.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Resources/ModelAsset.h"

#include "Game/World/Generation/LevelGenerator.h"

#include <array>
#include <vector>

int main(int argc, char* argv[])
{
    // ---------------------------------------------------------
    // ENGINE RENDERER (SDL window + renderer)
    // ---------------------------------------------------------
    Engine::Renderer engineRenderer;
    if (!engineRenderer.Init("Dungeon Game", 800, 600))
    {
        Log::Error("Main", "Renderer initialization failed");
        return 1;
    }

    // ---------------------------------------------------------
    // AUDIO MANAGER (open device before any audio loading)
    // ---------------------------------------------------------
    Game::AudioManager audioManager;
    if (!audioManager.Init())
    {
        Log::Error("Main", "Audio device initialization failed");
        return 1;
    }

    // ---------------------------------------------------------
    // SYSTEM LOADER (loads all metadata: tilesets, entities, chunks, audio)
    // ---------------------------------------------------------
    Game::SystemLoader systemLoader(engineRenderer.GetTextureManager());

    Log::Info("Main", "Initializing SystemLoader...");
    std::string metadataRoot = GetProjectPath("src/Assets");

    if (!systemLoader.Initialize(metadataRoot, audioManager))
    {
        Log::Error("Main", "SystemLoader initialization failed");
        return 1;
    }

    {
        Game::ModelAsset modelAsset;
        const std::string barbarianModelPath =
            "src/Assets/Data/3d_assets/players/Barbarian_rigged.glb";

        if (!systemLoader.LoadModelAsset(barbarianModelPath, modelAsset))
        {
            Log::Error("Main",
                       "GLB smoke load failed for '%s'",
                       barbarianModelPath.c_str());
            return 1;
        }

        Log::Info("Main",
                  "GLB smoke load succeeded: %zu nodes, %zu meshes.",
                  modelAsset.nodes.size(),
                  modelAsset.meshes.size());
    }

    // ------------------------------------------------------------
    // 3. Load all engine/game fonts (SystemLoader resolves absolute paths)
    // ------------------------------------------------------------
    if (!systemLoader.LoadFonts(engineRenderer.GetFontSystem()))
    {
        std::cerr << "Failed to load fonts.\n";
        return 1;
    }

    /* // TEMP: run determinism test only after registries are loaded
    RunLevelGeneratorDeterminismTest();
    return 0; */

    // ---------------------------------------------------------
    // GAME LOADER (runtime world construction)
    // ---------------------------------------------------------
    Game::GameLoader loader;

    constexpr int biomeId = 1;          // Dungeon
    constexpr int roomCount = 5;
    constexpr unsigned int worldSeed = 1337;
    constexpr int spawnChunkIndex = 0;
    
    Game::LoadedGame loaded =
        loader.BuildProceduralWorldFromRegistry(
            biomeId,
            roomCount,
            worldSeed,
            spawnChunkIndex
        );

    // ---------------------------------------------------------
    // GAME CONTROL LOOP
    // ---------------------------------------------------------
    Game::GameControlLoop game(&engineRenderer);

    if (!game.Init(std::move(loaded), &systemLoader, &audioManager))
    {
        Log::Error("Main", "Game initialization failed");
        return 1;
    }

    // Provide a factory so GameControlLoop can rebuild the world when the
    // player starts a new game after returning to the main menu.
    game.SetWorldFactory([&]() -> Game::LoadedGame
    {
        return loader.BuildProceduralWorldFromRegistry(
            biomeId,
            roomCount,
            worldSeed,
            spawnChunkIndex
        );
    });

    // ---------------------------------------------------------
    // ENTER GAME LOOP
    // ---------------------------------------------------------
    Game::DebugOverlay::Get().LogInfo("main", "Starting game loop...");
    game.Run();

    return 0;
}
