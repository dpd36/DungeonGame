#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file InventoryComponent.h
 * @brief Stores player-owned inventory and currency counts.
 *
 * This component is data-only. PickupSystem adds to it, PotionUseSystem
 * consumes from it, and HUDSystem/Inventory UI read from it.
 */

namespace ECS
{
    struct InventoryComponent
    {
        int gold = 0;

        int lesserHealingPotions  = 0;
        int healingPotions        = 0;
        int greaterHealingPotions = 0;
    };
}

ECS_REQUIRE_NAMESPACE(InventoryComponent);