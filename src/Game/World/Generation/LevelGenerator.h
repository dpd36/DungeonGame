#pragma once

/**
 * ============================================================================
 * @file LevelGenerator.h
 * @brief Procedural level generator using chunk templates and biome-aware spawns.
 *
 * OVERVIEW
 * --------
 * LevelGenerator builds a level by:
 *   1) Initializing a deterministic RNG seed
 *   2) Selecting chunks per grid cell based on biomeId
 *   3) Laying out chunks in a grid
 *   4) Stitching chunk tiles into a single Tilemap
 *   5) Generating entity spawns (direct + biome pool)
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Biomes are addressed EXCLUSIVELY by numeric biomeId (0–99).
 * • BiomeId for a chunk is chosen by BiomeSelector and/or derivable from PBBDDD.
 * • Chunk selection uses ChunkRegistry::GetChunksForBiomeId / GetRandomChunkForBiomeId.
 * • BiomeSpawnRules is called with biomeId, NOT biome name.
 * • LevelGenerator performs ZERO file I/O and ZERO path resolution.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Orchestrate the multi-stage generation pipeline
 * • Select chunk IDs per grid cell
 * • Build a unified Tilemap from chunk templates
 * • Generate SpawnRequest entries from:
 *      – Direct spawns in ChunkTemplate
 *      – BiomeSpawnRules + TileMetadata randomSpawnPool
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * • Does NOT load JSON
 * • Does NOT resolve paths
 * • Does NOT load textures or tilesets
 * • Does NOT own ChunkTemplate or tileset lifetimes
 *
 * ============================================================================
 */

#include <vector>
#include <optional>
#include <random>
#include <string>

#include "Game/World/Tilemap.h"
#include "Game/World/SpawnRequest.h"
#include "Game/World/ChunkRegistry.h"
#include "Game/World/ChunkTemplate.h"
#include "Game/System/BiomeSpawnRules.h"
#include "Game/World/Generation/GeneratedLevel.h"

namespace Game
{
    class LevelGenerator
    {
    public:
        LevelGenerator(int levelWidth,
                       int levelHeight,
                       int chunkWidth,
                       int chunkHeight,
                       int tileSize);

        // Main entry point: generate a level with an optional seed.
        GeneratedLevel Generate(std::optional<int> seed = std::nullopt);

        void SetDebug(bool enabled) { m_debug = enabled; }

    private:
        using ChunkId = ChunkRegistry::ChunkId;

        struct PlacedChunk
        {
            ChunkId id   = 0;
            int     gridX   = 0;
            int     gridY   = 0;
            int     biomeId = -1; // Numeric biomeId (0–99) assigned to this chunk
        };

        // Pipeline stages
        void InitializeSeed(std::optional<int> seed);
        void SelectChunks();
        void LayoutChunks();
        void BuildTilemapFromChunks();
        void GenerateSpawns();

        // Helpers
        int GetChunksPerRow() const;
        int GetChunkRows() const;

        // BiomeId-based chunk selection
        std::optional<ChunkId>
        SelectChunkIdForBiomeId(int biomeId,
                                std::optional<int> requiredTilesetId = std::nullopt);

        std::optional<ChunkId>
        SelectCompatibleFallbackChunkId(std::optional<int> requiredTilesetId) const;

        void AssertPlacedChunksShareTileset(int requiredTilesetId) const;

        bool IsChunkTilesetCompatible(const PlacedChunk& pc,
                                      int requiredTilesetId) const;

        void LogDebug(const std::string& msg) const;

    private:
        int m_levelWidth;
        int m_levelHeight;
        int m_chunkWidth;
        int m_chunkHeight;
        int m_tileSize;

        int m_seed = 0;
        std::mt19937 m_rng;

        // Layout of placed chunks (grid + biomeId)
        std::vector<PlacedChunk> m_layout;

        // Output being built
        Tilemap m_tilemap;
        std::vector<Game::SpawnRequest> m_spawns;

        bool m_debug = false;
    };
} // namespace Game
