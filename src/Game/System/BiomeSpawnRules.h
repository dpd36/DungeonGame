#pragma once

/**
 * ============================================================================
 * @file BiomeSpawnRules.h
 * @brief Runtime helper for selecting random PMMMXX entity IDs from biome pools.
 *
 * OVERVIEW
 * --------
 * SystemLoader loads BiomeSpawnRules.json and populates this registry.
 *
 * Structure:
 *      biomeName → poolTag → [PMMMXX IDs]
 *
 * Usage:
 *      TileMetadata.randomSpawnPool = "<poolTag>"
 *      BiomeSpawnRules::GetRandomEntityId(biome, poolTag)
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Performs ZERO file I/O.
 * • Performs ZERO path resolution.
 * • Only SystemLoader loads JSON and calls LoadFromJson().
 *
 * WARNINGS
 * --------
 * GetRandomEntityId() logs warnings for:
 *   • Unknown biome names
 *   • Unknown pool tags
 *   • Empty pools
 *
 * ============================================================================
 */

#include <string>
#include <vector>
#include <optional>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace Game
{
    class BiomeSpawnRules
    {
    public:
        // Load biome → poolTag → entity list
        static bool LoadFromJson(const nlohmann::json& data);

        // Return a random PMMMXX entity ID from biome + poolTag
        static std::optional<int> GetRandomEntityId(
            const std::string& biomeName,
            const std::string& poolTag);

    private:
        // biomeName → poolTag → [PMMMXX IDs]
        static std::unordered_map<
            std::string,
            std::unordered_map<std::string, std::vector<int>>
        > s_overrides;
    };
} // namespace Game
