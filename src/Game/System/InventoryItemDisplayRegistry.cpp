#include "InventoryItemDisplayRegistry.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    std::vector<InventoryDisplaySlot> InventoryItemDisplayRegistry::s_slots;

    namespace
    {
        InventoryDisplaySlotType ParseSlotType(const std::string& value)
        {
            if (value == "Potion")
                return InventoryDisplaySlotType::Potion;

            return InventoryDisplaySlotType::Gold;
        }

        ECS::PotionTier ParsePotionTier(const std::string& value)
        {
            if (value == "Moderate")
                return ECS::PotionTier::Moderate;

            if (value == "Greater")
                return ECS::PotionTier::Greater;

            return ECS::PotionTier::Lesser;
        }
    }

    void InventoryItemDisplayRegistry::Clear()
    {
        s_slots.clear();
    }

    bool InventoryItemDisplayRegistry::LoadFromJson(const nlohmann::json& data)
    {
        Clear();

        if (!data.contains("slots") || !data["slots"].is_array())
        {
            Log::Error("InventoryItemDisplayRegistry",
                       "InventoryItemDisplayRegistry.json must contain a 'slots' array.");
            return false;
        }

        for (const auto& entry : data["slots"])
        {
            InventoryDisplaySlot slot{};

            slot.key = entry.value("key", "");
            slot.label = entry.value("label", "");
            slot.entityId = entry.value("entityId", 0);

            const std::string type = entry.value("type", "Gold");
            slot.type = ParseSlotType(type);

            if (slot.key.empty() || slot.label.empty() || slot.entityId <= 0)
            {
                Log::Error("InventoryItemDisplayRegistry",
                           "Invalid inventory display slot entry.");
                return false;
            }

            if (slot.type == InventoryDisplaySlotType::Potion)
            {
                slot.hasPotionTier = true;
                slot.potionTier = ParsePotionTier(entry.value("tier", "Lesser"));
            }

            s_slots.push_back(slot);
        }

        Log::Info("InventoryItemDisplayRegistry",
                  "Loaded %zu inventory display slots.",
                  s_slots.size());

        return true;
    }

    const std::vector<InventoryDisplaySlot>& InventoryItemDisplayRegistry::GetSlots()
    {
        return s_slots;
    }

    std::vector<InventoryDisplaySlot> InventoryItemDisplayRegistry::GetPotionSlots()
    {
        std::vector<InventoryDisplaySlot> out;

        for (const auto& slot : s_slots)
        {
            if (slot.type == InventoryDisplaySlotType::Potion)
                out.push_back(slot);
        }

        return out;
    }
}