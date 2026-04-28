#pragma once

/**
 * @file ChestSystem.h
 * @brief Handles chest damage interaction and loot drop sequencing.
 *
 * Execution order: 505 (between CombatSystem=500 and DamageSystem=510)
 *
 * Responsibilities:
 *   Pass 1 – Consume DamageEventComponent on Closed chests; start Opening.
 *   Pass 2 – Detect when the "chest_opening" animation finishes; drop loot
 *             and transition to Opened state.
 *
 * Loot dropped on open:
 *   • 3 × small gold pile  (entityId 2010000)
 *   • 2 × small potion     (entityId 2010001)
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace Game { class Spawner; }

namespace ECS
{
    class ChestSystem : public System
    {
    public:
        ChestSystem() : System(SystemPhase::Logic) {}

        void SetSpawner(Game::Spawner* spawner) { m_spawner = spawner; }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        void DropLoot(float x, float y) const;

        Game::Spawner* m_spawner = nullptr;
    };
}
