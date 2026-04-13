#pragma once

/**
 * @file LevelGenerator.h
 * @brief Hybrid biome + chunk + grid layout level generator.
 *
 * Responsibilities:
 *  - Given a biome + seed, generate a tilemap and spawn requests.
 *  - Use ChunkRegistry for structural layout (chunks).
 *  - Use BiomeSpawnRules to decide what spawns where.
 *
 * Non-responsibilities:
 *  - ECS entity creation (SpawnConductor + MonsterFactory).
 *  - World loading / saving (GameLoader / SystemLoader).
 */

#include <string>
#include <vector>
#include <optional>
#include <random>

// Tilemap + Tile
#include "Game/World/Tilemap.h"

// SpawnRequest
#include "Game/World/SpawnRequest.h"

// ChunkRegistry + ChunkTemplate
#include "Game/World/ChunkRegistry.h"
#include "Game/World/ChunkTemplate.h"

// Biome spawn rules
#include "Game/System/BiomeSpawnRules.h"

// Output struct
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
        // Each chunk gets its biome from deterministic biome-selection logic.
        GeneratedLevel Generate(std::optional<int> seed = std::nullopt);

        void SetDebug(bool enabled) { m_debug = enabled; }

           private:
        using ChunkId = ChunkRegistry::ChunkId;

        struct PlacedChunk
        {
            ChunkId id = 0;
            int gridX = 0;
            int gridY = 0;
            std::string biome;
            // Stores the biome chosen for this chunk so later systems use the same value.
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
        std::optional<ChunkRegistry::ChunkId> SelectChunkIdForBiome(const std::string& biome);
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


       // std::vector<ChunkId>     m_selectedChunks; // structural choice
        std::vector<PlacedChunk> m_layout;         // where chunks go

        // Output being built
        Tilemap m_tilemap;
        std::vector<Game::SpawnRequest> m_spawns;

        bool m_debug = false;
    };
} // namespace Game