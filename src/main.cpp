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

#define _CRT_SECURE_NO_WARNINGS
#include <crtdbg.h>


int main(int argc, char* argv[])
{

    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);


    // ---------------------------------------------------------
    // ENGINE Renderer (creates SDL, window, renderer)
    // ---------------------------------------------------------
    Engine::Renderer engineRenderer;
    if (!engineRenderer.Init("Dungeon Game", 800, 600))
    {
        std::cerr << "Renderer initialization failed\n";
        return 1;
    }

    // ---------------------------------------------------------
    // SYSTEM LOADER (loads all game data before anything else)
    // NOW REQUIRES TextureManager FROM Renderer
    // ---------------------------------------------------------
    Game::SystemLoader systemLoader(engineRenderer.GetTextureManager());

    std::cout << "Initializing SystemLoader...\n";
    std::string metadataFileRoot = GetProjectPath("src/Assets");
    if (!systemLoader.Initialize(metadataFileRoot))
    {
        std::cerr << "SystemLoader initialization failed\n";
        return 1;
    }
    using nlohmann::json;

    // ---------------------------------------------------------
    // GAME LOADER (runtime world construction)
    // ---------------------------------------------------------
    Game::GameLoader loader;
    std::cout << "GameLoader initialized\n";

    // Pick a chunk ID that SystemLoader already loaded
    int testChunkId = 901001; // or whichever chunk you want to spawn

    const Game::ChunkTemplate* chunkPtr = Game::ChunkRegistry::GetById(testChunkId);
    if (!chunkPtr)
    {
        std::cerr << "Chunk ID not found in registry\n";
        return -1;
    }

    // Build the game world from the preloaded chunk template
    Game::LoadedGame loaded = loader.BuildFromChunk(*chunkPtr);

    // ---------------------------------------------------------
    // GameControlLoop (runtime logic only)
    // ---------------------------------------------------------
    std::cout << "[Main] Entering game loop...\n";

    Game::GameControlLoop game(&engineRenderer);

    std::cout << "MAIN : MARK 1\n";

    if (!game.Init(std::move(loaded), &systemLoader))
    {
        std::cerr << "Game initialization failed\n";
        return 1;
    }


    std::cout << "MAIN : MARK 2\n";

    Game::DebugOverlay::Get().LogInfo("main", "main - calling game.Run()");
    game.Run();


    return 0;
}
