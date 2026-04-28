#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

namespace Game
{
    struct TreasureDrop
    {
        int entityId = 0;

        float chance = 1.0f;

        int minQuantity = 1;
        int maxQuantity = 1;

        float offsetX = 0.0f;
        float offsetY = 0.0f;
    };

    class TreasureRegistry
    {
    public:
        static void Clear();

        static bool LoadFromJson(const nlohmann::json& data);

        static const std::vector<TreasureDrop>* GetDropsFor(
            const std::string& enemyType
        );

    private:
        static std::unordered_map<std::string, std::vector<TreasureDrop>> s_tables;
    };
}