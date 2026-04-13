/**
 * ============================================================================
 * @file LoadChunkRegistry.cpp
 * @brief Loads ChunkRegistry.json and populates ChunkRegistryEntry objects.
 *
 * OVERVIEW
 * --------
 * LoadChunkRegistry is the ONLY subsystem responsible for:
 *   • Opening ChunkRegistry.json
 *   • Parsing raw registry metadata
 *   • Resolving ALL paths to absolute
 *   • Populating ChunkRegistry::registryEntries
 *
 * It does NOT:
 *   • Load chunk JSON files (LoadChunkTemplates does this)
 *   • Load tilesets (TilesetRegistry does this)
 *   • Decode biome strings (biome MUST come from PBBDDD numeric ID)
 *   • Perform any rendering or texture work
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 *   • Chunk IDs MUST follow PBBDDD encoding:
 *         P  = 9 (chunk namespace)
 *         BB = biome ID (00–99)
 *         DDD = chunk index within biome
 *
 *   • The registry MUST NOT contain:
 *         – "biome" (forbidden)
 *         – "name"  (forbidden)
 *
 *     These fields caused drift and are permanently removed.
 *
 *   • Only machine‑relevant fields are allowed:
 *         – id
 *         – difficulty
 *         – description
 *         – chunkPath
 *         – tilesetPath
 *         – tilesetMetadata
 *
 *   • All paths MUST be resolved to absolute before insertion.
 *
 * ============================================================================
 */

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

    // -------------------------------------------------------------------------
    // 1. Open ChunkRegistry.json
    // -------------------------------------------------------------------------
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

    // -------------------------------------------------------------------------
    // 2. Parse entries and populate ChunkRegistry
    // -------------------------------------------------------------------------
    for (auto& [idStr, c] : root["chunks"].items())
    {
        ChunkRegistryEntry entry;

        // Parse numeric PBBDDD ID
        entry.id = std::stoi(idStr);

        // Validate PBBDDD format
        if (entry.id < 900000 || entry.id > 999999)
        {
            Log::Error("LoadChunkRegistry",
                    "Chunk ID %d is not valid PBBDDD format",
                    entry.id);
            continue;
        }

        // Warn about forbidden fields (drift vectors)
        static const std::vector<std::string> forbidden = {
            "biome",
            "name"
        };

        for (const auto& key : forbidden)
        {
            if (c.contains(key))
            {
                Log::Warning("LoadChunkRegistry",
                            "Chunk %d contains forbidden field '%s'. "
                            "Field ignored.",
                            entry.id, key.c_str());
            }
        }

        // Machine‑relevant fields only
        entry.difficulty      = c.value("difficulty", 1);
        entry.description     = c.value("description", "");
        entry.path            = c.value("chunkPath", "");
        entry.tilesetPath     = c.value("tilesetPath", "");
        entry.tilesetMetadata = c.value("tilesetMetadata", "");

        // Required field check
        if (entry.path.empty())
        {
            Log::Error("LoadChunkRegistry",
                    "Chunk %d missing required field 'chunkPath'.",
                    entry.id);
            continue;
        }

        // Resolve all paths to absolute
        entry.path            = GetProjectPath(entry.path);
        entry.tilesetPath     = GetProjectPath(entry.tilesetPath);
        entry.tilesetMetadata = GetProjectPath(entry.tilesetMetadata);

        // Register entry
        ChunkRegistry::AddEntry(entry);
    }

    // -------------------------------------------------------------------------
    // 3. Load chunk templates (tilesets + chunk JSON)
    // -------------------------------------------------------------------------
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
