#pragma once

#include "ECS/Components/PotionUseRequestComponent.h"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace Game
{
    enum class InventoryDisplaySlotType
    {
        Gold,
        Potion
    };

    struct InventoryDisplaySlot
    {
        std::string key;
        std::string label;

        InventoryDisplaySlotType type = InventoryDisplaySlotType::Gold;

        int entityId = 0;

        ECS::PotionTier potionTier = ECS::PotionTier::Lesser;
        bool hasPotionTier = false;
    };

    class InventoryItemDisplayRegistry
    {
    public:
        static void Clear();

        static bool LoadFromJson(const nlohmann::json& data);

        static const std::vector<InventoryDisplaySlot>& GetSlots();

        static std::vector<InventoryDisplaySlot> GetPotionSlots();

    private:
        static std::vector<InventoryDisplaySlot> s_slots;
    };
}