#pragma once

/**
 * ============================================================================
 * @file GameLoader.h
 * @brief Runtime constructor for static maps and chunk‑based worlds.
 *
 * OVERVIEW
 * --------
 * GameLoader builds a fully initialized game world from data that has already
 * been loaded by SystemLoader. It performs:
 *
 *   • Tilemap construction
 *   • WorldGrid initialization
 *   • Collision oracle creation
 *   • Direct PMMMXX spawn requests
 *   • Biome pool PMMMXX spawn requests
 *
 * GameLoader performs **no file I/O**. SystemLoader is the ONLY system allowed
 * to read JSON files.
 *
 * SPAWN SYSTEM (PMMMXX — Unified ID Format)
 * -----------------------------------------
 * GameLoader produces SpawnRequest entries using the unified 6‑digit ID format:
 *
 *      P  MMM  XX
 *      |  |    |
 *      |  |    └── Level (00–99)
 *      |  └────── Monster/Item family (000–999)
 *      └───────── Category (1 = monster, 2 = item, etc.)
 *
 * Two spawn mechanisms exist:
 *
 *   1. Direct Spawns (explicit PMMMXX from ChunkTemplate)
 *   2. Biome Pool Spawns (PMMMXX chosen from BiomeSpawnRules)
 *
 * Both produce identical SpawnRequest structures.
 *
 * ============================================================================
 */

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

#include "Game/World/Tilemap.h"
#include "Game/World/WorldGrid.h"
#include "Engine/Physics/TilemapCollision.h"
#include "Game/World/SpawnRequest.h"
#include "Game/System/NewGameOptions.h"
#include "Game/World/RoomGraph.h"

namespace Game
{

class ChunkTemplate;

/**
 * @brief Aggregated result of building a static game world.
 */
struct LoadedGame
{
    Tilemap tilemap;
    WorldGrid worldGrid;
    RoomGraph roomGraph;
    std::unique_ptr<TilemapCollision> collisionOracle;

    // Scene / biome backdrop
    int globalBackdropId = 0;

    // Typed spawn requests (PMMMXX)
    std::vector<SpawnRequest> pendingSpawns;

    LoadedGame(Tilemap&& map, WorldGrid&& grid)
        : tilemap(std::move(map)),
          worldGrid(std::move(grid)) {}
};

class GameLoader
{
public:
    /**
     * ----------------------------------------------------------------------
     * @brief Build a fully initialized static map from a ChunkTemplate.
     *
     * SystemLoader loads the JSON and constructs the ChunkTemplate.
     * GameLoader consumes that data and builds:
     *
     *   • Tilemap
     *   • WorldGrid
     *   • Collision oracle
     *   • Direct PMMMXX spawn requests
     *   • Biome pool PMMMXX spawn requests
     *
     * No file I/O occurs here.
     * ----------------------------------------------------------------------
     */
    LoadedGame BuildFromChunk(const ChunkTemplate& chunk);

    /**
     * @brief Build a minimal 2x1 test world using the same chunk twice.
     *
     * The left chunk carries the authored direct spawns, including the player.
     * The right chunk is geometry-only so the test does not spawn a second player.
     */
    LoadedGame BuildHorizontalPairFromChunk(const ChunkTemplate& chunk);

    /**
     * @brief Build a deterministic 1xN world from an ordered chunk list.
     *
     * Chunks are placed left-to-right in the same order as the input vector.
     * Direct spawns are taken from the first chunk only to avoid duplicate player
     * entities during startup testing.
     */
    LoadedGame BuildHorizontalChainFromChunks(const std::vector<const ChunkTemplate*>& chunks,
                                              int spawnChunkIndex = 0);

    /**
     * @brief Build a deterministic branching test world from an ordered chunk list.
     *
     * Layout pattern:
     *   0: center start
     *   1: right of start
     *   2: right branch continuation
     *   3: lower branch from node 2
     *   4: upper branch from node 2
     *
     * Logical coordinates are normalized into non-negative WorldGrid coordinates.
     */
    LoadedGame BuildBranchingLayoutFromChunks(const std::vector<const ChunkTemplate*>& chunks,
                                            int spawnChunkIndex = 0);

       /**
     * Builds a new game world using validated Create New World options.
     * No JSON I/O happens here; SystemLoader owns loading/saving.
     */
    LoadedGame LoadNewGame(const NewGameOptions& opts);                                           
};


    /**
     * @brief Build a seeded procedural world from all loaded chunks in ChunkRegistry.
     *
     * Selects chunks by biome, shuffles them deterministically using the provided
     * seed, then delegates placement to the connector-aware branching layout builder.
     */
    LoadedGame BuildProceduralWorldFromRegistry(int biomeId,
                                                int roomCount,
                                                unsigned int seed,
                                                int spawnChunkIndex = 0);

    /**
     * @brief Build a seeded procedural world from multiple allowed biomes.
     *
     * The generator may mix chunks from any biome in biomeIds.
     * If biomeIds is empty, biome 1 (Dungeon) is used.
     */
    LoadedGame BuildProceduralWorldFromRegistry(const std::vector<int>& biomeIds,
                                                int roomCount,
                                                unsigned int seed,
                                                int spawnChunkIndex = 0);

    /**
     * @brief Build a seeded procedural world from multiple allowed biomes using weighted biome picks.
     *
     * Each room after the mandatory Dungeon start is selected by weighted biome draw:
     * probability(biome) = biomeWeight / totalWeight.
     * Biomes with weight <= 0 are ignored.
     */
    LoadedGame BuildProceduralWorldFromRegistry(const std::vector<int>& biomeIds,
                                                int roomCount,
                                                unsigned int seed,
                                                int spawnChunkIndex,
                                                const std::unordered_map<int, int>& biomeWeights);
    };

} // namespace Game
