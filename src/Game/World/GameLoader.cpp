/**
 * ============================================================================
 * @file GameLoader.cpp
 * @brief Runtime constructor for static maps and chunk‑based worlds.
 *
 * OVERVIEW
 * --------
 * GameLoader performs ZERO file I/O and ZERO path resolution.
 *
 * SystemLoader is the ONLY subsystem that:
 *   • Loads JSON files
 *   • Resolves project-relative paths to absolute paths
 *   • Loads tilesets, textures, and metadata
 *   • Constructs ChunkTemplate objects
 *
 * GameLoader consumes fully-loaded ChunkTemplate objects and produces:
 *   • Tilemap
 *   • WorldGrid
 *   • TilemapCollision oracle
 *   • Direct and biome-based spawn requests
 *
 * GameLoader must NEVER:
 *   • Read files
 *   • Write files
 *   • Resolve paths
 *   • Call GetProjectPath()
 *   • Perform any I/O
 * ============================================================================
 */

#include "GameLoader.h"
#include "Game/World/ChunkTemplate.h"
#include "Game/System/BiomeSpawnRules.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/Physics/TilemapCollision.h"

namespace Game
{
    namespace
    {
        static int GetGlobalBackdropIdForBiome(int biomeId)
        {
            switch (biomeId)
            {
                case 1:  return 101001; // Dungeon
                case 2:  return 102001; // Forest
                case 3:  return 103001; // Desert
                case 4:  return 104001; // Cave
                default: return 100001; // Fallback
            }
        }
    }

    // ============================================================================
    // BuildFromChunk — the ONLY entry point for constructing a static map
    // ============================================================================
    LoadedGame GameLoader::BuildFromChunk(const ChunkTemplate& chunk)
    {
        const int biomeId = chunk.biomeId;

        // ----------------------------------------------------------------------
        // 1. Retrieve tileset metadata (ID-based)
        // ----------------------------------------------------------------------
        const int tilesetId = chunk.tilesetId;

        if (!TilesetRegistry::Has(tilesetId))
        {
            Log::Error("GameLoader",
                    "BuildFromChunk: Missing tileset metadata for ID %d.",
                    tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const Tileset& tileset = TilesetRegistry::GetMetadata(tilesetId);

        if (!tileset.IsValid())
        {
            Log::Error("GameLoader",
                    "BuildFromChunk: Invalid tileset metadata for ID %d.",
                    tilesetId);
            return LoadedGame(Tilemap(1, 1, 1, 1), WorldGrid{});
        }

        const int tileW = tileset.tileWidth;
        const int tileH = tileset.tileHeight;

        // ----------------------------------------------------------------------
        // 2. Build Tilemap
        // ----------------------------------------------------------------------
        Tilemap map = chunk.BuildTilemap(tileW, tileH);
        map.tilesetId = tilesetId;

        // ----------------------------------------------------------------------
        // 3. Initialize WorldGrid (single-chunk world)
        // ----------------------------------------------------------------------
        const int chunkWidthPx  = map.GetWidth()  * tileW;
        const int chunkHeightPx = map.GetHeight() * tileH;

        WorldGrid grid;
        grid.Initialize(1, 1, chunkWidthPx, chunkHeightPx);

        {
            Tilemap copy = map;
            grid.SetChunk(0, 0, std::move(copy));
        }

        // ----------------------------------------------------------------------
        // 4. Construct LoadedGame
        // ----------------------------------------------------------------------
        LoadedGame result(std::move(map), std::move(grid));
        result.globalBackdropId = GetGlobalBackdropIdForBiome(biomeId);

        // ----------------------------------------------------------------------
        // 5. Build TilemapCollision oracle - moved to GameControlLoop::Init
        // ----------------------------------------------------------------------
        // result.collisionOracle =
        //     std::make_unique<TilemapCollision>(&result.worldGrid);

        // ----------------------------------------------------------------------
        // 6. Direct spawns (explicit PMMMXX)
        // ----------------------------------------------------------------------
        for (const auto& s : chunk.directSpawns)
        {
            SpawnRequest req;
            req.entityId = s.entityId;        // PMMMXX
            req.level    = s.entityId % 100;  // XX
            req.source   = SpawnSource::Direct;
            req.gridX    = s.x;
            req.gridY    = s.y;

            result.pendingSpawns.push_back(req);
        }

        // ----------------------------------------------------------------------
        // 7. Biome-based random spawns (PMMMXX)
        // ----------------------------------------------------------------------
        const int width  = result.tilemap.GetWidth();
        const int height = result.tilemap.GetHeight();

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                int tileId = result.tilemap.GetTileID(0, x, y);

                // Direct metadata lookup
                const TileMetadata& meta = tileset.GetMetadata(tileId);

                if (meta.randomSpawnPool.empty())
                    continue;

                const std::string& poolTag = meta.randomSpawnPool;

                auto idOpt = BiomeSpawnRules::GetRandomEntityId(biomeId, poolTag);
                if (!idOpt)
                    continue;

                int entityId = *idOpt; // PMMMXX

                SpawnRequest req;
                req.entityId = entityId;
                req.level    = entityId % 100; // XX
                req.source   = SpawnSource::BiomePool;
                req.gridX    = x;
                req.gridY    = y;

                result.pendingSpawns.push_back(req);
            }
        }

        return result;
    }

} // namespace Game