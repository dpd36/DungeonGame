#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace Game
{
    struct BiomeDifficulty
    {
        std::unordered_map<int, int> floorLevels;            // floor → level
        std::unordered_map<std::string, int> categoryLevels; // category → level
    };

    struct BiomeDefinition
    {
        std::string tilesheet;  // path to tilesheet PNG

        // poolTag → list of typed entity IDs (PMMMXX)
        std::unordered_map<std::string, std::vector<int>> spawnPools;

        BiomeDifficulty difficulty;
    };
} // namespace Game
