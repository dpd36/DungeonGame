#pragma once

/**
 * ============================================================================
 * @file LevelGenerator.h
 * @brief Hybrid biomeId + chunk + grid layout level generator.
 *
 * OVERVIEW
 * --------
 * LevelGenerator builds a level by:
 *   • Initializing a deterministic RNG seed
 *   • Selecting chunks per grid cell based on biomeId
 *   • Laying out chunks in a grid
 *   • Stitching chunk tiles into a single Tilemap
 *   • Generating entity spawns (direct + biome pool)
 *
 * RESPONSIBILITIES
 * ----------------
 * • Given a seed, generate a tilemap and spawn requests.
 * • Use ChunkRegistry for structural layout (chunks).
 * • Use BiomeSelector to assign biomeId per chunk.
 * • Use BiomeSpawnRules to decide what spawns where.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * • ECS entity creation (SpawnConductor + MonsterFactory).
 * • World loading / saving (GameLoader / SystemLoader).
 * • File I/O, path resolution, or tileset loading.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Biomes are addressed EXCLUSIVELY by numeric biomeId (0–99).
 * • BiomeSpawnRules is called with biomeId, NOT biome name.
 * • LevelGenerator performs ZERO file I/O.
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
            int gridX    = 0;
            int gridY    = 0;
            int biomeId  = -1; // Numeric biomeId (0–99) assigned to this chunk
        };

        // Pipeline stages
        void InitializeSeed(std::optional<int> seed);
        void SelectChunks();
        void LayoutChunks();
        void BuildTilemapFromChunks();
        void GenerateSpawns();

        // Helpers
        int  GetChunksPerRow() const;
        int GetChunkRows() const;
        std::optional<ChunkRegistry::ChunkId> SelectChunkIdForBiome(const std::string& biome, std::optional<int> requiredTilesetId = std::nullopt);
        // Selects a biome chunk, and optionally filters by tileset.
        // This keeps chunk choice flexible while guaranteeing tileset-safe placement.

        std::optional<ChunkRegistry::ChunkId> SelectCompatibleFallbackChunkId(
            std::optional<int> requiredTilesetId) const;
        // Finds a fallback chunk from the "Any" biome pool that matches the locked level tileset.
        // This prevents fallback chunks from being inserted and then skipped later.

        void AssertPlacedChunksShareTileset(int requiredTilesetId) const;
        // Debug-only safety check that verifies all placed chunks use one tileset.
        // This supports the task by catching bad placements before tilemap build. 




       bool IsChunkTilesetCompatible(const PlacedChunk& pc, int requiredTilesetId) const;    
        void LogDebug(const std::string& msg) const;

    private:
        // Config
        int m_levelWidth;
        int m_levelHeight;
        int m_chunkWidth;
        int m_chunkHeight;
        int m_tileSize;

        // RNG
        int m_seed = 0;
        std::mt19937 m_rng;

        // Layout
        std::vector<PlacedChunk> m_layout;

        // Output being built
        Tilemap m_tilemap;
        std::vector<Game::SpawnRequest> m_spawns;

        bool m_debug = false;
    };
} // namespace Game
