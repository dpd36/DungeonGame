#include "Tests/TestChunkLoading.h"
#include "Engine/Resources/ChunkTemplateLoader.h"
#include "Game/World/ChunkRegistry.h"

#include <iostream>


/*

void TestChunkLoading()
{
    try
    {
        std::cout << "=== SCRUM-29 Chunk Loading Test ===\n";

        // 1. Load a single chunk
        auto single = ChunkTemplateLoader::LoadFromFile("Assets/Chunks/chunk_start.json");
        std::cout << "Loaded single chunk: " << single.id << "\n";

        // 2. Load all chunks into registry
        ChunkRegistry registry;
        registry.LoadAll("Assets/Chunks/");

        std::cout << "Loaded " << registry.GetAll().size() << " chunks.\n";

        // 3. Test ID lookup
        auto* boss = registry.GetById("chunk_boss_room");
        if (boss)
            std::cout << "Found boss room: " << boss->id << "\n";
        else
            std::cout << "Boss room NOT found.\n";

        // 4. Print one chunk for sanity
        if (!registry.GetAll().empty())
        {
            std::cout << "\n=== First Chunk Debug Print ===\n";
            registry.GetAll()[0]->PrintDebug();
        }

        std::cout << "\nSCRUM-29 test completed successfully.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "ERROR: " << e.what() << "\n";
    }
}

*/