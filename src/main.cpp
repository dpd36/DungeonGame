#include <iostream>

#include "Engine/Core/GameControlLoop.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/FileSystem.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "Game/World/ChunkRegistry.h"
#include "Game/World/GameLoader.h"
#include "Game/World/EntityLoader.h"
#include "Engine/Paths.h"

#include "Game/World/Generation/LevelGenerator.h"

/* static void RunLevelGeneratorDeterminismTest()
{
    const std::string biome = "Dungeon";
    const int seed = 1; // fixed seed for testing

    Game::LevelGenerator gen(
        46, // levelWidth in pixels? adjust if your ctor expects your current config
        16, // levelHeight
        46,  // chunkWidth in tiles? verify these args
        16,  // chunkHeight in tiles? verify these args
        32   // tileSize
    );

    gen.SetDebug(false);

    for (int run = 1; run <= 3; ++run)
    {
        auto out = gen.Generate(biome, seed);

        std::cout << "=== Determinism Run " << run << " ===\n";
        std::cout << "seed=" << out.seed << "\n";
        std::cout << "biome=" << out.biome << "\n";
        std::cout << "tilemap=" << out.tilemap.GetWidth()
                  << "x" << out.tilemap.GetHeight() << "\n";
        std::cout << "spawn_count=" << out.spawns.size() << "\n";

        for (const auto& s : out.spawns)
        {
            std::cout << "spawn " << s.entityId
                      << " @ (" << s.gridX << "," << s.gridY << ")\n";
        }

        std::cout << "\n";
    }
} */

int main(int argc, char* argv[])
{
    // ---------------------------------------------------------
    // ENGINE RENDERER (SDL window + renderer)
    // ---------------------------------------------------------
    Engine::Renderer engineRenderer;
    if (!engineRenderer.Init("Dungeon Game", 800, 600))
    {
        std::cerr << "Renderer initialization failed\n";
        return 1;
    }

    // ---------------------------------------------------------
    // SYSTEM LOADER (loads all metadata: tilesets, entities, chunks)
    // ---------------------------------------------------------
    Game::SystemLoader systemLoader(engineRenderer.GetTextureManager());

    std::cout << "Initializing SystemLoader...\n";
    std::string metadataRoot = GetProjectPath("src/Assets");

    if (!systemLoader.Initialize(metadataRoot))
    {
        std::cerr << "SystemLoader initialization failed\n";
        return 1;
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

    int testChunkId = 903001; // TODO: externalize this later
    const Game::ChunkTemplate* chunkPtr = Game::ChunkRegistry::GetById(testChunkId);

    if (!chunkPtr)
    {
        std::cerr << "Chunk ID not found in registry\n";
        return -1;
    }

    Game::LoadedGame loaded = loader.BuildFromChunk(*chunkPtr);

    // ---------------------------------------------------------
    // GAME CONTROL LOOP
    // ---------------------------------------------------------
    Game::GameControlLoop game(&engineRenderer);

    if (!game.Init(std::move(loaded), &systemLoader))
    {
        std::cerr << "Game initialization failed\n";
        return 1;
    }

    // Provide a factory so GameControlLoop can rebuild the world when the
    // player starts a new game after returning to the main menu.
    game.SetWorldFactory([&]() -> Game::LoadedGame
    {
        return loader.BuildFromChunk(*chunkPtr);
    });

    // ---------------------------------------------------------
    // ENTER GAME LOOP
    // ---------------------------------------------------------
    Game::DebugOverlay::Get().LogInfo("main", "Starting game loop...");
    game.Run();

    return 0;
}

