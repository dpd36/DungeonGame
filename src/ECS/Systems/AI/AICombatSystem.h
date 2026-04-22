#pragma once

/**
 * ============================================================================
 * @file AICombatSystem.h
 * @brief Handles AI combat execution (melee, ranged, block).
 *
 * OVERVIEW
 * --------
 * AICombatSystem is responsible for executing combat behaviors selected
 * by AIStateSystem.
 *
 * This includes:
 *   • Melee attacks
 *   • Ranged attacks (projectile spawning)
 *   • Shield blocking (windup, active, recovery)
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • AIStateComponent (Attack, RangedAttack, Block)
 *        • CombatStatsComponent (attack timers)
 *        • HitboxComponent (melee hit activation)
 *        • AIRangedComponent (projectile data, cooldowns)
 *        • AIBlockComponent (block state + timers)
 *        • TransformComponent (target positioning)
 *
 *   - Writes:
 *        • HitboxComponent.active (melee attack activation)
 *        • AIRangedComponent.cooldownTimer
 *        • AIBlockComponent timers and flags
 *        • Spawns projectiles via Spawner
 *
 * NOTES:
 *   - This system does NOT:
 *        • Decide *when* to attack (AIStateSystem does that)
 *        • Move entities (AIMovementSystem handles movement)
 *
 *   - This system executes combat actions only.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "Game/World/Spawner.h"

namespace ECS
{
    class AICombatSystem : public System
    {
    public:
        AICombatSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void SetSpawner(Game::Spawner* spawner)
        {
            m_spawner = spawner;
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        bool TryFireProjectile(Entity e,
                               Entity target,
                               EntityRegistry& registry,
                               ComponentManager& components);

    private:
        Game::Spawner* m_spawner = nullptr;
    };
}