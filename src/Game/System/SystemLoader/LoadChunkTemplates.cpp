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
 * LoadChunkTemplates:
 *   • Iterates over ChunkRegistry entries
 *   • Loads chunk JSON (absolute path)
 *   • Parses into ChunkTemplate
 *   • Validates
 *   • Registers with ChunkRegistry
 *   • Ensures tileset metadata is loaded via TilesetRegistry
 *
 * IMPORTANT
 * ---------
 * TilesetRegistry::Load loads **ONLY metadata**, not textures.
 * Texture loading is handled by the texture/spritesheet system.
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

namespace Game
{
    bool LoadChunkTemplates(TextureManager& tm)
    {
        Log::Info("LoadChunkTemplates", "Loading chunk templates...");

        const auto& entries = ChunkRegistry::GetEntries();

        for (const auto& entry : entries)
        {
// debug test code (temporary)
            Log::Info("LoadChunkTemplates",
          "Attempting to load chunk JSON from ABSOLUTE path: %s",
          entry.path.c_str());

          if (!std::filesystem::exists(entry.path))
            {
                Log::Error("LoadChunkTemplates",
                        "Path does NOT exist on disk: %s",
                        entry.path.c_str());
            }

// end debug test code

            // -----------------------------------------------------------------
            // 1. Load chunk JSON (absolute path already resolved)
            // -----------------------------------------------------------------
            json j = LoadJsonFile(entry.path);
            if (j.is_null())
            {
                Log::Error("LoadChunkTemplates",
                           "Failed to parse chunk template: %s",
                           entry.path.c_str());
                continue;
            }

            // -----------------------------------------------------------------
            // 2. Parse into ChunkTemplate
            // -----------------------------------------------------------------
            ChunkTemplate ct = ChunkTemplate::FromJson(j);

            // -----------------------------------------------------------------
            // 3. Validate
            // -----------------------------------------------------------------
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

            // -----------------------------------------------------------------
            // 4. Register template
            // -----------------------------------------------------------------
            if (!ChunkRegistry::Register(entry.id, ct))
            {
                Log::Error("LoadChunkTemplates",
                           "Failed to register chunk ID %d from %s",
                           entry.id,
                           entry.path.c_str());
                continue;
            }

            // -----------------------------------------------------------------
            // 5. Ensure tileset metadata is loaded
            // -----------------------------------------------------------------
            if (!TilesetRegistry::Has(ct.tilesetId))
            {
                if (!TilesetRegistry::Load(ct.tilesetId,
                                           entry.tilesetPath,
                                           entry.tilesetMetadata,
                                           tm))
                {
                    Log::Error("LoadChunkTemplates",
                               "Failed to load tileset for chunk %d (%s)",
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
