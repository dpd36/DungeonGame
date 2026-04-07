#include "BiomeSystem.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    std::unordered_map<std::string, BiomeDefinition> BiomeSystem::biomes;

    // -----------------------------------------------------------------------------
    // RegisterBiome (SystemLoader calls this)
    // -----------------------------------------------------------------------------
    void BiomeSystem::RegisterBiome(const std::string& name,
                                    const BiomeDefinition& def)
    {
        biomes[name] = def;
        Log::Debug("BiomeSystem::RegisterBiome - Registered biome: " + name);
    }

    // -----------------------------------------------------------------------------
    // Lookups
    // -----------------------------------------------------------------------------
    const BiomeDefinition* BiomeSystem::GetBiome(const std::string& biomeName)
    {
        auto it = biomes.find(biomeName);
        if (it == biomes.end())
            return nullptr;
        return &it->second;
    }

    const std::string& BiomeSystem::GetTilesheet(const std::string& biomeName)
    {
        return biomes.at(biomeName).tilesheet;
    }

    const std::vector<int>& BiomeSystem::GetSpawnPool(const std::string& biomeName,
                                                    const std::string& poolTag)
    {
        return biomes.at(biomeName).spawnPools.at(poolTag);
    }

    int BiomeSystem::GetFloorLevel(const std::string& biomeName, int floor)
    {
        const auto& map = biomes.at(biomeName).difficulty.floorLevels;
        if (map.count(floor))
            return map.at(floor);
        return 1;
    }

    int BiomeSystem::GetCategoryLevel(const std::string& biomeName,
                                    const std::string& category)
    {
        const auto& map = biomes.at(biomeName).difficulty.categoryLevels;
        if (map.count(category))
            return map.at(category);
        return 1;
    }
} // namespace Game