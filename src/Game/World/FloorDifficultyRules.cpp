#include "Game/World/FloorDifficultyRules.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    // Static storage definitions
    std::unordered_map<std::string, FloorDifficultyRules::FloorLevels>
        FloorDifficultyRules::s_rules{};

    int FloorDifficultyRules::s_defaultLevel = 1;

    bool FloorDifficultyRules::LoadFromJson(const nlohmann::json& j)
    {
        if (!j.is_object())
        {
            Log::Error("FloorDifficultyRules", "JSON root must be an object.");
            return false;
        }

        s_rules.clear();

        for (auto it = j.begin(); it != j.end(); ++it)
        {
            const std::string key = it.key();   // biome name OR poolTag
            FloorLevels fl{};
            const auto& jsonEntry = it.value();

            // floorLevels: { "1": 1, "2": 2, ... }
            if (jsonEntry.contains("floorLevels"))
            {
                for (auto f = jsonEntry["floorLevels"].begin();
                    f != jsonEntry["floorLevels"].end(); ++f)
                {
                    int floor = std::stoi(f.key());
                    int level = f.value();
                    fl.levels[floor] = level;
                }
            }

            // Special override: "level": X (boss, treasure_rare, etc.)
            if (jsonEntry.contains("level"))
            {
                fl.levels[-1] = jsonEntry["level"]; // -1 = special override
            }

            s_rules[key] = fl;
        }

        // Default fallback
        if (s_rules.count("default") &&
            s_rules["default"].levels.count(1))
        {
            s_defaultLevel = s_rules["default"].levels.at(1);
        }

        return true;
    }

    int FloorDifficultyRules::GetLevel(const std::string& biomeName,
                                    int floor,
                                    const std::string& poolTag)
    {
        // 1. poolTag override (boss, treasure_rare, etc.)
        auto itPool = s_rules.find(poolTag);
        if (itPool != s_rules.end())
        {
            auto itSpecial = itPool->second.levels.find(-1);
            if (itSpecial != itPool->second.levels.end())
                return itSpecial->second;

            auto itFloor = itPool->second.levels.find(floor);
            if (itFloor != itPool->second.levels.end())
                return itFloor->second;
        }

        // 2. Biome-specific rules
        auto itBiome = s_rules.find(biomeName);
        if (itBiome != s_rules.end())
        {
            auto itFloor = itBiome->second.levels.find(floor);
            if (itFloor != itBiome->second.levels.end())
                return itFloor->second;
        }

        // 3. Default rules
        auto itDefault = s_rules.find("default");
        if (itDefault != s_rules.end())
        {
            auto itFloor = itDefault->second.levels.find(floor);
            if (itFloor != itDefault->second.levels.end())
                return itFloor->second;
        }

        // 4. Final fallback
        return s_defaultLevel;
    }
} // namespace Game