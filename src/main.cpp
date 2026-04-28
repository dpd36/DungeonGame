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

    const std::array<int, 5> chainChunkIds = {901031, 901032, 901033, 901034, 901035};
    std::vector<const Game::ChunkTemplate*> chainChunks;
    chainChunks.reserve(chainChunkIds.size());

    for (int chunkId : chainChunkIds)
    {
        const Game::ChunkTemplate* chunk = Game::ChunkRegistry::GetById(chunkId);
        if (!chunk)
        {
            Log::Error("Main", "Chunk ID %d not found in registry", chunkId);
            return -1;
        }
        chainChunks.push_back(chunk);
    }

    constexpr int spawnChunkIndex = 1; // Spawn in second chunk (0-based index)
    Game::LoadedGame loaded = loader.BuildHorizontalChainFromChunks(chainChunks, spawnChunkIndex);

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
        return loader.BuildHorizontalChainFromChunks(chainChunks, spawnChunkIndex);
    });

    // ---------------------------------------------------------
    // ENTER GAME LOOP
    // ---------------------------------------------------------
    Game::DebugOverlay::Get().LogInfo("main", "Starting game loop...");
    game.Run();

    return 0;
}
