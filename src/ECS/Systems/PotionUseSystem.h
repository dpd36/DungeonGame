#pragma once

/**
 * ============================================================================
 * @file PotionUseSystem.h
 * @brief Consumes healing potions from inventory and restores player HP.
 *
 * PotionUseSystem reads player input intent and applies potion healing.
 * Inventory UI/HUD should request or display potion state only; they should not
 * directly mutate HealthComponent.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/InventoryComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/PotionUseRequestComponent.h"

namespace ECS
{
    class PotionUseSystem : public System
    {
    public:
        PotionUseSystem()
            : System(SystemPhase::Logic)
        {
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        static bool TryUsePotion(InventoryComponent& inventory,
                    HealthComponent& health);

        static bool TryUsePotionTier(InventoryComponent& inventory,
                    HealthComponent& health,
                    PotionTier tier);
    };
}