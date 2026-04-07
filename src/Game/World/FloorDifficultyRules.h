#pragma once
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include "Game/World/Biome.h"

/**
 * ============================================================================
 * @file FloorDifficultyRules.h
 * @brief Unified difficulty scaling for monsters, treasure, bosses, etc.
 *
 * OVERVIEW
 * --------
 * FloorDifficultyRules does NOT load files.
 * SystemLoader loads FloorDifficultyRules.json and passes parsed JSON here.
 *
 * Supports:
 *   • Default floor → level mapping
 *   • Biome-specific floor → level mapping
 *   • poolTag overrides (e.g., "boss", "treasure_rare")
 *
 * ============================================================================
 */
namespace Game
{
    class FloorDifficultyRules
    {
    public:
        /**
         * @brief Populate difficulty rules from parsed JSON.
         *        Called ONLY by SystemLoader.
         *
         * @return true on success, false on validation failure.
         */
        static bool LoadFromJson(const nlohmann::json& data);

        /**
         * @brief Get the difficulty level for a given biome, floor, and poolTag.
         */
        static int GetLevel(const std::string& biomeName,
                        int floor,
                        const std::string& poolTag);


    private:
        struct FloorLevels
        {
            std::unordered_map<int, int> levels; // floor → level
        };

        // biomeName or poolTag → FloorLevels
        static std::unordered_map<std::string, FloorLevels> s_rules;

        // fallback if nothing matches
        static int s_defaultLevel;
    };
} // namespace Game
