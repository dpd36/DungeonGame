#include "Game/System/SystemLoader/LoadChunkRegistry.h"

#include "Game/System/SystemLoader/LoadChunkTemplates.h"
#include "Game/World/ChunkRegistry.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Game
{

bool LoadChunkRegistry(const std::string& registryRoot,
                       TextureManager& textureManager)
{
    const std::string chunkRegistryPath =
        JoinPath(registryRoot, "ChunkRegistry.json");

    Log::Info("LoadChunkRegistry",
              "Loading chunk registry from '%s'",
              chunkRegistryPath.c_str());

    // ---------------------------------------------------------------------
    // 1. Open ChunkRegistry.json
    // ---------------------------------------------------------------------
    std::ifstream f(chunkRegistryPath);
    if (!f.is_open())
    {
        Log::Error("LoadChunkRegistry",
                   "Failed to open ChunkRegistry.json from '%s'",
                   chunkRegistryPath.c_str());
        return false;
    }

    json root;
    try
    {
        f >> root;
    }
    catch (const std::exception& e)
    {
        Log::Error("LoadChunkRegistry",
                   "Failed to parse ChunkRegistry.json: %s",
                   e.what());
        return false;
    }

    if (!root.contains("chunks") || !root["chunks"].is_object())
    {
        Log::Error("LoadChunkRegistry",
                   "ChunkRegistry.json missing 'chunks' object");
        return false;
    }

    // ---------------------------------------------------------------------
    // 2. Parse entries and populate ChunkRegistry
    // ---------------------------------------------------------------------
    for (auto& [idStr, c] : root["chunks"].items())
    {
        ChunkRegistryEntry entry;
        entry.id              = std::stoi(idStr);
        entry.name            = c.value("name", "");
        entry.biome           = c.value("biome", "");
        entry.difficulty      = c.value("difficulty", 1);
        entry.path            = c.value("chunkPath", "");
        entry.description     = c.value("description", "");
        entry.tilesetPath     = c.value("tilesetPath", "");
        entry.tilesetMetadata = c.value("tilesetMetadata", "");

        if (entry.path.empty())
        {
            Log::Warning("LoadChunkRegistry",
                         "Chunk ID %d has empty path in ChunkRegistry.json",
                         entry.id);
            continue;
        }

        // Resolve all paths to absolute
        entry.path            = GetProjectPath(entry.path);
        entry.tilesetPath     = GetProjectPath(entry.tilesetPath);
        entry.tilesetMetadata = GetProjectPath(entry.tilesetMetadata);

        ChunkRegistry::AddEntry(entry);
    }

    // ---------------------------------------------------------------------
    // 3. Load chunk templates (tilesets + chunk JSON)
    // ---------------------------------------------------------------------
    if (!LoadChunkTemplates(textureManager))
    {
        Log::Error("LoadChunkRegistry",
                   "Failed to load chunk templates");
        return false;
    }

    Log::Info("LoadChunkRegistry",
              "Chunk registry and templates loaded successfully.");
    return true;
}

} // namespace Game
