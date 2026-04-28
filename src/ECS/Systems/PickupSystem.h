#pragma once

/**
 * ============================================================================
 * @file PickupSystem.h
 * @brief Transfers collectible pickup entities into the player's inventory.
 *
 * OVERVIEW
 * --------
 * PickupSystem handles player overlap with world pickup entities such as gold
 * and health potions.
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Find the local player.
 *   - Detect overlap with PickupComponent entities.
 *   - Transfer pickup values into InventoryComponent.
 *   - Destroy collected pickup entities.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   - Rendering pickup sprites.
 *   - Spawning drops.
 *   - Using potions.
 *   - Inventory menu UI.
 *   - Audio polish.
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/InventoryComponent.h"
#include "ECS/Components/PickupComponent.h"
#include "ECS/Components/PlayerTag.h"

namespace ECS
{
    class PickupSystem : public System
    {
    public:
        PickupSystem()
            : System(SystemPhase::Logic)
        {
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        static void ComputeAABB(const TransformComponent& tr,
                                const CollisionComponent& col,
                                float& left,
                                float& top,
                                float& right,
                                float& bottom);

        static bool Overlaps(float leftA, float topA, float rightA, float bottomA,
                             float leftB, float topB, float rightB, float bottomB);

        static void ApplyPickup(InventoryComponent& inventory,
                                const PickupComponent& pickup);
    };
}