#include "PotionUseSystem.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>

/**
 * ============================================================================
 * @file PotionUseSystem.cpp
 * @brief Applies healing potion use from player inventory.
 * ============================================================================
 */

namespace ECS
{
    void PotionUseSystem::Update(EntityRegistry& registry,
                                 ComponentManager& components,
                                 float /*dt*/)
    {
        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag& tag)
            {
                if (!tag.isLocal)
                    return;

                if (!registry.IsAlive(e))
                    return;

                if (!components.Has<InputComponent>(e) ||
                    !components.Has<InventoryComponent>(e) ||
                    !components.Has<HealthComponent>(e))
                {
                    return;
                }

                auto& input = components.Get<InputComponent>(e);

                if (!input.usePotionPressed)
                    return;
                
                // Consume the request before validation so this press can only attempt one use.
                input.usePotionPressed = false;
                
                auto& inventory = components.Get<InventoryComponent>(e);
                auto& health    = components.Get<HealthComponent>(e);
                
                if (!health.alive)
                    return;
                
                if (health.current >= health.maxHP)
                    return;
                
                if (TryUsePotion(inventory, health))
                {
                    Log::Info("potion",
                              "Player used potion. HP: %d/%d",
                              health.current,
                              health.maxHP);
                }
            }
        );
    }

    bool PotionUseSystem::TryUsePotion(InventoryComponent& inventory,
                                       HealthComponent& health)
    {
        int healAmount = 0;

        if (inventory.lesserHealingPotions > 0)
        {
            inventory.lesserHealingPotions--;
            healAmount = 25;
        }
        else if (inventory.healingPotions > 0)
        {
            inventory.healingPotions--;
            healAmount = 50;
        }
        else if (inventory.greaterHealingPotions > 0)
        {
            inventory.greaterHealingPotions--;
            healAmount = 100;
        }
        else
        {
            return false;
        }

        health.current = std::min(health.maxHP, health.current + healAmount);
        return true;
    }
}