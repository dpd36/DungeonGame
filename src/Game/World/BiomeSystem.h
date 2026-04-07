#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "Game/World/Biome.h"   // Contains BiomeDefinition

/**
 * ============================================================================
 * @file BiomeSystem.h
 * @brief Central registry for biome definitions loaded by SystemLoader.
 *
 * OVERVIEW
 * --------
 * BiomeSystem does NOT load files.
 * SystemLoader loads BiomeData.json and calls RegisterBiome().
 *
 * Stores:
 *   • Tilesheet path
 *   • Spawn pools (poolTag → [entityIds])
 *   • Difficulty data (floorLevels, categoryLevels)
 *
 * Used by:
 *   • GameLoader
 *   • BiomeSpawnRules
 *   • LevelGenerator
 *   • SpawnConductor
 *
 * ============================================================================
 */

namespace Game
{
    class BiomeSystem
    {
    public:
        /// Called by SystemLoader
        static void RegisterBiome(const std::string& name,
                                const BiomeDefinition& def);

        /// Lookup API
        static const BiomeDefinition* GetBiome(const std::string& biomeName);

        static const std::string& GetTilesheet(const std::string& biomeName);

        static const std::vector<int>& GetSpawnPool(const std::string& biomeName,
                                                    const std::string& poolTag);

        static int GetFloorLevel(const std::string& biomeName, int floor);
        static int GetCategoryLevel(const std::string& biomeName,
                                    const std::string& category);

    private:
        static std::unordered_map<std::string, BiomeDefinition> biomes;
    };
} // namespace Game