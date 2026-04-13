/**
 * ============================================================================
 * @file BiomeSpawnRules.cpp
 * @brief Runtime helper for selecting random PMMMXX entity IDs from biome pools.
 *
 * OVERVIEW
 * --------
 * BiomeSpawnRules is a pure in‑memory registry. It stores:
 *      biomeId (0–99) → poolTag → [PMMMXX IDs]
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - Performs ZERO file I/O.
 * - Performs ZERO path resolution.
 * - SystemLoader is the ONLY subsystem that:
 *      • Loads BiomeSpawnRules.json from disk
 *      • Passes parsed JSON to LoadFromJson()
 *
 * - Biomes are addressed EXCLUSIVELY by numeric biomeId (0–99),
 *   typically derived from PBBDDD via ChunkRegistry::DecodeBiomeFromChunkId().
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store biome‑specific spawn pools (by biomeId)
 * • Provide random PMMMXX selection for LevelGenerator / GameLoader
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • Does NOT load JSON files
 * • Does NOT resolve paths
 * • Does NOT perform spawning itself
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

#include "Game/System/BiomeSpawnRules.h"
#include "Game/World/Random.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    // biomeId → poolTag → [PMMMXX IDs]
    std::unordered_map<
        int,
        std::unordered_map<std::string, std::vector<int>>
    > BiomeSpawnRules::s_overrides{};

    // -----------------------------------------------------------------------------
    // LoadFromJson (SystemLoader calls this)
    // -----------------------------------------------------------------------------
    bool BiomeSpawnRules::LoadFromJson(const nlohmann::json& data)
    {
        s_overrides.clear();

        if (!data.is_object())
        {
            Log::Error("BiomeSpawnRules", "JSON root must be an object.");
            return false;
        }

        // Expected format:
        // {
        //   "1": { "basic": [101001, 101002], "elite": [101010] },
        //   "2": { "basic": [102001] }
        // }
        for (auto& [biomeKey, biomeData] : data.items())
        {
            if (!biomeData.is_object())
                continue;

            // Parse biomeId from key
            int biomeId = -1;
            try
            {
                biomeId = std::stoi(biomeKey);
            }
            catch (...)
            {
                Log::Warning("BiomeSpawnRules",
                             "Ignoring biome key '%s' (not a valid integer).",
                             biomeKey.c_str());
                continue;
            }

            if (biomeId < 0 || biomeId > 99)
            {
                Log::Warning("BiomeSpawnRules",
                             "Ignoring biomeId %d (out of range 0–99).",
                             biomeId);
                continue;
            }

            for (auto& [poolTag, arr] : biomeData.items())
            {
                if (!arr.is_array())
                    continue;

                for (auto& id : arr)
                {
                    if (!id.is_number_integer())
                        continue;

                    int value = id.get<int>(); // PMMMXX
                    s_overrides[biomeId][poolTag].push_back(value);
                }
            }
        }

        Log::Info("BiomeSpawnRules",
                  "Loaded %zu biome spawn rule groups.",
                  s_overrides.size());

        return true;
    }

    // -----------------------------------------------------------------------------
    // GetRandomEntityId
    // -----------------------------------------------------------------------------
    std::optional<int> BiomeSpawnRules::GetRandomEntityId(
        int biomeId,
        const std::string& poolTag)
    {
        // 1. Unknown biome
        auto itBiome = s_overrides.find(biomeId);
        if (itBiome == s_overrides.end())
        {
            Log::Warning("BiomeSpawnRules",
                         "Unknown biomeId '%d' requested for pool '%s'.",
                         biomeId, poolTag.c_str());
            return std::nullopt;
        }

        // 2. Unknown pool tag
        auto itPool = itBiome->second.find(poolTag);
        if (itPool == itBiome->second.end())
        {
            Log::Warning("BiomeSpawnRules",
                         "BiomeId '%d' does not define pool '%s'.",
                         biomeId, poolTag.c_str());
            return std::nullopt;
        }

        const auto& entries = itPool->second;

        // 3. Empty pool
        if (entries.empty())
        {
            Log::Warning("BiomeSpawnRules",
                         "BiomeId '%d' pool '%s' is empty.",
                         biomeId, poolTag.c_str());
            return std::nullopt;
        }

        // 4. Valid pool — choose random PMMMXX
        int idx = Random::Int(0, static_cast<int>(entries.size()) - 1);
        return entries[idx];
    }

} // namespace Game
