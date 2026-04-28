#include "Game/System/TreasureRegistry.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    std::unordered_map<std::string, std::vector<TreasureDrop>>
        TreasureRegistry::s_tables;

    void TreasureRegistry::Clear()
    {
        s_tables.clear();
    }

    bool TreasureRegistry::LoadFromJson(const nlohmann::json& data)
    {
        Clear();

        if (!data.contains("tables") || !data["tables"].is_object())
        {
            Log::Error("TreasureRegistry",
                       "TreasureRegistry.json must contain a 'tables' object.");
            return false;
        }

        for (const auto& [enemyType, dropsJson] : data["tables"].items())
        {
            if (!dropsJson.is_array())
            {
                Log::Error("TreasureRegistry",
                           "Drop table for '%s' must be an array.",
                           enemyType.c_str());
                return false;
            }

            std::vector<TreasureDrop> drops;

            for (const auto& entry : dropsJson)
            {
                TreasureDrop drop{};

                drop.entityId = entry.value("entityId", 0);
                drop.chance = entry.value("chance", 1.0f);
                drop.minQuantity = entry.value("minQuantity", 1);
                drop.maxQuantity = entry.value("maxQuantity", drop.minQuantity);
                drop.offsetX = entry.value("offsetX", 0.0f);
                drop.offsetY = entry.value("offsetY", 0.0f);

                if (drop.entityId <= 0)
                {
                    Log::Error("TreasureRegistry",
                               "Invalid entityId in drop table '%s'.",
                               enemyType.c_str());
                    return false;
                }

                if (drop.maxQuantity < drop.minQuantity)
                    drop.maxQuantity = drop.minQuantity;

                drops.push_back(drop);
            }

            s_tables[enemyType] = std::move(drops);
        }

        Log::Info("TreasureRegistry",
                  "Loaded %zu treasure drop tables.",
                  s_tables.size());

        return true;
    }

    const std::vector<TreasureDrop>* TreasureRegistry::GetDropsFor(
        const std::string& enemyType
    )
    {
        auto it = s_tables.find(enemyType);
        if (it == s_tables.end())
            return nullptr;

        return &it->second;
    }
}