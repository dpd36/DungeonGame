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

    // ---------------------------------------------------------
    // GAME LOADER (runtime world construction)
    // ---------------------------------------------------------
    Game::GameLoader loader;

    int testChunkId = 901001; // TODO: externalize this later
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

    // ---------------------------------------------------------
    // ENTER GAME LOOP
    // ---------------------------------------------------------
    Game::DebugOverlay::Get().LogInfo("main", "Starting game loop...");
    game.Run();

    return 0;
}

