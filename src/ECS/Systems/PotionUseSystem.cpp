#include "PotionUseSystem.h"

#include "Engine/Core/Logging/Log.h"
#include "ECS/Components/PotionUseRequestComponent.h"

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

                auto& input     = components.Get<InputComponent>(e);
                auto& inventory = components.Get<InventoryComponent>(e);
                auto& health    = components.Get<HealthComponent>(e);

                // ------------------------------------------------------------
                // Targeted inventory use request
                // ------------------------------------------------------------
                if (components.Has<PotionUseRequestComponent>(e))
                {
                    auto request = components.Get<PotionUseRequestComponent>(e);
                    components.Remove<PotionUseRequestComponent>(e);

                    if (!health.alive)
                        return;

                    if (health.current >= health.maxHP)
                        return;

                    if (TryUsePotionTier(inventory, health, request.tier))
                    {
                        Log::Info("potion",
                                  "Player used targeted potion. HP: %d/%d",
                                  health.current,
                                  health.maxHP);
                    }

                    return;
                }

                // ------------------------------------------------------------
                // Quick-use potion input
                // ------------------------------------------------------------
                if (!input.usePotionPressed)
                    return;

                // Consume the request before validation so this press can only
                // attempt one use.
                input.usePotionPressed = false;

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

    bool PotionUseSystem::TryUsePotionTier(InventoryComponent& inventory,
                                           HealthComponent& health,
                                           PotionTier tier)
    {
        int healAmount = 0;

        switch (tier)
        {
            case PotionTier::Lesser:
                if (inventory.lesserHealingPotions <= 0)
                    return false;

                inventory.lesserHealingPotions--;
                healAmount = 25;
                break;

            case PotionTier::Moderate:
                if (inventory.healingPotions <= 0)
                    return false;

                inventory.healingPotions--;
                healAmount = 50;
                break;

            case PotionTier::Greater:
                if (inventory.greaterHealingPotions <= 0)
                    return false;

                inventory.greaterHealingPotions--;
                healAmount = 100;
                break;
        }

        health.current = std::min(health.maxHP, health.current + healAmount);
        return true;
    }
}