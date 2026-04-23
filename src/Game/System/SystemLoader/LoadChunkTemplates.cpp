/**
 * ============================================================================
 * @file LoadChunkTemplates.cpp
 * @brief Loads chunk template JSON files and registers them with ChunkRegistry.
 *
 * OVERVIEW
 * --------
 * LoadChunkRegistry has already:
 *   • Loaded ChunkRegistry.json
 *   • Parsed all ChunkRegistryEntry objects
 *   • Resolved ALL paths to absolute
 *   • Populated ChunkRegistry::registryEntries
 *
 * LoadChunkTemplates is responsible for:
 *   • Iterating over ChunkRegistry entries
 *   • Loading chunk JSON (absolute path)
 *   • Parsing JSON → ChunkTemplate
 *   • Validating ChunkTemplate structure
 *   • Registering ChunkTemplate with ChunkRegistry
 *   • Ensuring tileset metadata is loaded via TilesetRegistry
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 *   • ChunkTemplate MUST NOT read biome from JSON.
 *     Biome MUST be derived from PBBDDD numeric ID.
 *
 *   • Layer IDs MUST be canonical:
 *         1 = background
 *         2 = collidable
 *         3 = entities (direct spawns)
 *
 *   • TilesetRegistry::Load loads ONLY metadata, not textures.
 *     TextureManager handles actual texture loading elsewhere.
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • Does NOT perform path resolution (already done by LoadChunkRegistry)
 *   • Does NOT perform texture loading
 *   • Does NOT perform procedural generation
 *   • Does NOT validate biome strings (they no longer exist)
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadChunkTemplates.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"

#include "Game/World/ChunkTemplate.h"
#include "Game/World/ChunkRegistry.h"

#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"

#include <filesystem>

namespace Game
{

bool LoadChunkTemplates(TextureManager& tm)
{
    Log::Info("LoadChunkTemplates", "Loading chunk templates...");

    const auto& entries = ChunkRegistry::GetEntries();

    for (const auto& entry : entries)
    {
        // ---------------------------------------------------------------------
        // Debug: confirm absolute path exists
        // ---------------------------------------------------------------------
        if (!std::filesystem::exists(entry.path))
        {
            Log::Error("LoadChunkTemplates",
                       "Chunk JSON path does NOT exist: %s",
                       entry.path.c_str());
            continue;
        }

        // ---------------------------------------------------------------------
        // 1. Load chunk JSON (absolute path already resolved)
        // ---------------------------------------------------------------------
        json j = LoadJsonFile(entry.path);
        if (j.is_null())
        {
            Log::Error("LoadChunkTemplates",
                       "Failed to parse chunk template JSON: %s",
                       entry.path.c_str());
            continue;
        }

        // ---------------------------------------------------------------------
        // 2. Parse into ChunkTemplate
        // ---------------------------------------------------------------------
        ChunkTemplate ct = ChunkTemplate::FromJson(j);

        // ---------------------------------------------------------------------
        // 3. Validate
        // ---------------------------------------------------------------------
        std::string err = ct.Validate();
        if (!err.empty())
        {
            Log::Error("LoadChunkTemplates",
                       "Invalid chunk '%d' in %s: %s",
                       entry.id,
                       entry.path.c_str(),
                       err.c_str());
            continue;
        }

        // ---------------------------------------------------------------------
        // 3.5. Preload optional chunk background texture
        // ---------------------------------------------------------------------
        if (!ct.backgroundId.empty())
        {
            const std::filesystem::path chunkPath(entry.path);
            const std::filesystem::path chunkDir  = chunkPath.parent_path();
            const std::filesystem::path bgPath =
                chunkDir.parent_path().parent_path() / "Sprites" / "Backgrounds" / (ct.backgroundId + ".png");

            const std::string bgPathStr = bgPath.lexically_normal().string();

            if (!tm.HasTexture(ct.backgroundId))
            {
                if (!tm.LoadTexture(ct.backgroundId, bgPathStr))
                {
                    Log::Error("LoadChunkTemplates",
                               "Failed to load background '%s' for chunk %d from %s",
                               ct.backgroundId.c_str(),
                               entry.id,
                               bgPathStr.c_str());
                    continue;
                }
            }
        }

        // ---------------------------------------------------------------------
        // 4. Register template
        // ---------------------------------------------------------------------
        if (!ChunkRegistry::Register(entry.id, ct))
        {
            Log::Error("LoadChunkTemplates",
                       "Failed to register chunk ID %d from %s",
                       entry.id,
                       entry.path.c_str());
            continue;
        }

        // ---------------------------------------------------------------------
        // 5. Ensure tileset metadata is loaded
        // ---------------------------------------------------------------------
        if (!TilesetRegistry::Has(ct.tilesetId))
        {
            if (!TilesetRegistry::Load(ct.tilesetId,
                                       entry.tilesetPath,
                                       entry.tilesetMetadata,
                                       tm))
            {
                Log::Error("LoadChunkTemplates",
                           "Failed to load tileset metadata for chunk %d (%s)",
                           entry.id,
                           entry.tilesetPath.c_str());
                continue;
            }
        }

        Log::Info("LoadChunkTemplates",
                  "Registered chunk template '%d' (tileset %d) from %s",
                  entry.id,
                  ct.tilesetId,
                  entry.path.c_str());
    }

    return true;
}

} // namespace Game
