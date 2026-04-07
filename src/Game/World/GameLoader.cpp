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

#include "Game/World/GameLoader.h"
#include "Game/World/ChunkTemplate.h"
#include "Game/System/BiomeSpawnRules.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Engine/Physics/TilemapCollision.h"

namespace Game
{

// ============================================================================
// BuildFromChunk — the ONLY entry point for constructing a static map
// ============================================================================
LoadedGame GameLoader::BuildFromChunk(const ChunkTemplate& chunk)
{
    const std::string biomeName = chunk.biome;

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
    // 3. Initialize WorldGrid
    // ----------------------------------------------------------------------
    const int worldWidthPx  = map.GetWidth()  * tileW;
    const int worldHeightPx = map.GetHeight() * tileH;

    WorldGrid grid;
    grid.Initialize(1, 1, worldWidthPx, worldHeightPx);



    // temp debug code
    Log::Info("GameLoader",
    "Tilemap size: %d x %d tiles (%d x %d px)",
    map.GetWidth(), map.GetHeight(),
    worldWidthPx, worldHeightPx);
    
    // end temp debug code


    {
        Tilemap copy = map;
        grid.SetChunk(0, 0, std::move(copy));
    }

    // ----------------------------------------------------------------------
    // 4. Construct LoadedGame
    // ----------------------------------------------------------------------
    LoadedGame result(std::move(map), std::move(grid));

    // ----------------------------------------------------------------------
    // 5. Build TilemapCollision oracle - moved to GameControlLoop::Init
    // ----------------------------------------------------------------------
    //result.collisionOracle =
    //    std::make_unique<TilemapCollision>(&result.worldGrid);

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


// temporary debug delete
    std::cout << "GameLoader: pendingSpawns = "
              << result.pendingSpawns.size() << "\n";

    for (auto& req : result.pendingSpawns)
    {
        std::cout << "  SpawnRequest: entityId=" << req.entityId
                << " grid=(" << req.gridX << "," << req.gridY << ")\n";
    }







    // ----------------------------------------------------------------------
    // 7. Biome-based random spawns (PMMMXX)
    // ----------------------------------------------------------------------
    const int width  = result.tilemap.GetWidth();
    const int height = result.tilemap.GetHeight();

    // tileset already retrieved above — DO NOT redeclare it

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

            auto idOpt = BiomeSpawnRules::GetRandomEntityId(biomeName, poolTag);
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
