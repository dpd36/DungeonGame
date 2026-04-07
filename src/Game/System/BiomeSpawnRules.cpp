/**
 * ============================================================================
 * @file BiomeSpawnRules.cpp
 * @brief Runtime helper for selecting random PMMMXX entity IDs from biome pools.
 *
 * OVERVIEW
 * --------
 * BiomeSpawnRules is a pure in‑memory registry. It stores:
 *      biomeName → poolTag → [PMMMXX IDs]
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - Performs ZERO file I/O.
 * - Performs ZERO path resolution.
 * - SystemLoader is the ONLY subsystem that:
 *      • Loads BiomeSpawnRules.json from disk
 *      • Passes parsed JSON to LoadFromJson()
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store biome‑specific spawn pools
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
 *   • Unknown biome names
 *   • Unknown pool tags
 *   • Empty pools
 *
 * ============================================================================
 */

#include "Game/System/BiomeSpawnRules.h"
#include "Game/World/Random.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    // biomeName → poolTag → [PMMMXX IDs]
    std::unordered_map<
        std::string,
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
        //     "Dungeon": { "basic": [101001, 101002], "elite": [101010] },
        //     "Crypt":   { "basic": [102001] }
        // }
        for (auto& [biomeName, biomeData] : data.items())
        {
            if (!biomeData.is_object())
                continue;

            for (auto& [poolTag, arr] : biomeData.items())
            {
                if (!arr.is_array())
                    continue;

                for (auto& id : arr)
                {
                    if (!id.is_number_integer())
                        continue;

                    int value = id.get<int>(); // PMMMXX
                    s_overrides[biomeName][poolTag].push_back(value);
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
        const std::string& biomeName,
        const std::string& poolTag)
    {
        // 1. Unknown biome
        auto itBiome = s_overrides.find(biomeName);
        if (itBiome == s_overrides.end())
        {
            Log::Warning("BiomeSpawnRules",
                         "Unknown biome '%s' requested for pool '%s'.",
                         biomeName.c_str(), poolTag.c_str());
            return std::nullopt;
        }

        // 2. Unknown pool tag
        auto itPool = itBiome->second.find(poolTag);
        if (itPool == itBiome->second.end())
        {
            Log::Warning("BiomeSpawnRules",
                         "Biome '%s' does not define pool '%s'.",
                         biomeName.c_str(), poolTag.c_str());
            return std::nullopt;
        }

        const auto& entries = itPool->second;

        // 3. Empty pool
        if (entries.empty())
        {
            Log::Warning("BiomeSpawnRules",
                         "Biome '%s' pool '%s' is empty.",
                         biomeName.c_str(), poolTag.c_str());
            return std::nullopt;
        }

        // 4. Valid pool — choose random PMMMXX
        int idx = Random::Int(0, static_cast<int>(entries.size()) - 1);
        return entries[idx];
    }

} // namespace Game
