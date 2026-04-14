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
 * Structure (MACHINE-ONLY):
 *      biomeId (int 0–99) → poolTag → [PMMMXX IDs]
 *
 * Usage:
 *      int biomeId = ChunkRegistry::DecodeBiomeFromChunkId(chunkId);
 *      TileMetadata.randomSpawnPool = "<poolTag>";
 *      BiomeSpawnRules::GetRandomEntityId(biomeId, poolTag);
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Performs ZERO file I/O.
 * • Performs ZERO path resolution.
 * • Only SystemLoader loads JSON and calls LoadFromJson().
 * • Biomes are addressed EXCLUSIVELY by numeric biomeId (0–99).
 * • Biome NAMES MUST NOT appear in this API or internal storage.
 *
 * WARNINGS
 * --------
 * GetRandomEntityId() logs warnings for:
 *   • Unknown biome IDs
 *   • Unknown pool tags
 *   • Empty pools
 *
 * JSON FORMAT
 * -----------
 * {
 *   "1": { "basic": [101001, 101002], "elite": [101010] },
 *   "2": { "basic": [102001] }
 * }
 *
 * Keys are STRINGIFIED biome IDs (0–99), parsed as integers.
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
        // Load biomeId → poolTag → entity list
        static bool LoadFromJson(const nlohmann::json& data);

        // Return a random PMMMXX entity ID from biomeId + poolTag
        static std::optional<int> GetRandomEntityId(
            int biomeId,
            const std::string& poolTag);

    private:
        // biomeId → poolTag → [PMMMXX IDs]
        static std::unordered_map<
            int,
            std::unordered_map<std::string, std::vector<int>>
        > s_overrides;
    };
} // namespace Game
