#include "PickupSystem.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <vector>

/**
 * ============================================================================
 * @file PickupSystem.cpp
 * @brief Implements pickup collection into InventoryComponent.
 * ============================================================================
 */

namespace ECS
{
    void PickupSystem::Update(EntityRegistry& registry,
                              ComponentManager& components,
                              float /*dt*/)
    {
        Entity player{};
        bool foundPlayer = false;

        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag& tag)
            {
                if (foundPlayer)
                    return;

                if (!tag.isLocal)
                    return;

                if (!registry.IsAlive(e))
                    return;

                if (!components.Has<TransformComponent>(e) ||
                    !components.Has<CollisionComponent>(e) ||
                    !components.Has<InventoryComponent>(e))
                {
                    return;
                }

                player = e;
                foundPlayer = true;
            }
        );

        if (!foundPlayer)
            return;

        auto& playerTr  = components.Get<TransformComponent>(player);
        auto& playerCol = components.Get<CollisionComponent>(player);
        auto& inventory = components.Get<InventoryComponent>(player);

        float pL, pT, pR, pB;
        ComputeAABB(playerTr, playerCol, pL, pT, pR, pB);

        std::vector<Entity> collected;

        components.ForEach<PickupComponent>(
            [&](Entity pickupEntity, PickupComponent& pickup)
            {
                if (!registry.IsAlive(pickupEntity))
                    return;

                if (!components.Has<TransformComponent>(pickupEntity) ||
                    !components.Has<CollisionComponent>(pickupEntity))
                {
                    return;
                }

                auto& pickupTr  = components.Get<TransformComponent>(pickupEntity);
                auto& pickupCol = components.Get<CollisionComponent>(pickupEntity);

                float iL, iT, iR, iB;
                ComputeAABB(pickupTr, pickupCol, iL, iT, iR, iB);

                if (!Overlaps(pL, pT, pR, pB, iL, iT, iR, iB))
                    return;

                ApplyPickup(inventory, pickup);
                collected.push_back(pickupEntity);

                Log::Info("pickup",
                          "Collected pickup entity %d quantity=%d",
                          pickupEntity.id,
                          pickup.quantity);
            }
        );

        for (Entity e : collected)
        {
            registry.Destroy(e);
        }
    }

    void PickupSystem::ComputeAABB(const TransformComponent& tr,
                                   const CollisionComponent& col,
                                   float& left,
                                   float& top,
                                   float& right,
                                   float& bottom)
    {
        const float boxLeft   = tr.x + col.offsetX;
        const float boxBottom = tr.y + col.offsetY;

        left   = boxLeft;
        right  = boxLeft + col.width;
        bottom = boxBottom;
        top    = boxBottom - col.height;
    }

    bool PickupSystem::Overlaps(float leftA, float topA, float rightA, float bottomA,
                                float leftB, float topB, float rightB, float bottomB)
    {
        return leftA < rightB &&
               rightA > leftB &&
               topA < bottomB &&
               bottomA > topB;
    }

    void PickupSystem::ApplyPickup(InventoryComponent& inventory,
                                   const PickupComponent& pickup)
    {
        const int amount = std::max(pickup.quantity, 0);

        switch (pickup.type)
        {
            case PickupType::Gold:
                inventory.gold += amount;
                break;

            case PickupType::LesserHealingPotion:
                inventory.lesserHealingPotions += amount;
                break;

            case PickupType::HealingPotion:
                inventory.healingPotions += amount;
                break;

            case PickupType::GreaterHealingPotion:
                inventory.greaterHealingPotions += amount;
                break;
        }
    }
}