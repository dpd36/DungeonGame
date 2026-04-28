#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file PickupComponent.h
 * @brief Marks an entity as collectible by the player.
 *
 * PickupComponent is data-only. PickupSystem reads it when the player overlaps
 * this entity and transfers the value into InventoryComponent.
 */

namespace ECS
{
    enum class PickupType
    {
        Gold,
        LesserHealingPotion,
        HealingPotion,
        GreaterHealingPotion
    };

    struct PickupComponent
    {
        PickupType type = PickupType::Gold;
        int quantity = 1;
    };
}

ECS_REQUIRE_NAMESPACE(PickupComponent);