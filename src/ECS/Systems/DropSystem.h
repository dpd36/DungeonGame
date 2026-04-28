#pragma once

/**
 * ============================================================================
 * @file DropSystem.h
 * @brief Spawns loot pickups when enemies die.
 *
 * OVERVIEW
 * --------
 * DropSystem watches for enemies whose HealthComponent was marked justDied by
 * DamageSystem. It rolls simple loot rewards and queues pickup spawn requests.
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Detect one-time enemy death events.
 *   - Roll loot drops.
 *   - Queue item SpawnRequests through Game::Spawner.
 *   - Offset loot horizontally so it does not overlap the corpse.
 *   - Clear HealthComponent::justDied after processing.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   - Applying damage.
 *   - Creating ECS entities directly.
 *   - Collecting pickups.
 *   - Updating inventory.
 *   - Rendering loot.
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/TransformComponent.h"

namespace Game
{
    class Spawner;
}

namespace ECS
{
    class DropSystem : public System
    {
    public:
        DropSystem()
            : System(SystemPhase::Logic)
        {
        }

        void SetSpawner(Game::Spawner* spawner)
        {
            m_spawner = spawner;
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        void QueueGoldDrop(float x, float y, int quantity) const;
        void QueuePotionDrop(float x, float y) const;

    private:
        Game::Spawner* m_spawner = nullptr;
    };
}