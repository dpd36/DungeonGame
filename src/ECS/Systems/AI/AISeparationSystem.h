#pragma once

/**
 * ============================================================================
 * @file AISeparationSystem.h
 * @brief Applies soft separation between nearby AI enemies.
 *
 * OVERVIEW
 * --------
 * AISeparationSystem prevents enemies from stacking, pushing, or jittering
 * when multiple AI agents chase or patrol near each other.
 *
 * This system does NOT perform hard collision. Instead, it applies a small
 * horizontal velocity bias before PhysicsMovementSystem runs.
 *
 * PIPELINE ROLE
 * -------------
 * Runs after AIMovementSystem and before PhysicsMovementSystem:
 *
 *   AISense → AIState → AICombat → AIMovement → AISeparation → PhysicsMovement
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • AIStateComponent
 *        • TransformComponent
 *        • PhysicsComponent
 *        • AISeparationComponent optional tuning
 *        • HealthComponent optional alive check
 *        • CombatStatsComponent optional hurt/invulnerability check
 *
 *   - Writes:
 *        • PhysicsComponent.vx
 *
 * NOTES:
 *   - Does not affect terrain collision.
 *   - Does not affect player collision.
 *   - Does not apply during attack/block/death/knockback-style states.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    class AISeparationSystem : public System
    {
    public:
        AISeparationSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        bool ShouldApplySeparation(Entity e,
                                   ComponentManager& components) const;

        float GetRadius(Entity e,
                        ComponentManager& components) const;

        float GetStrength(Entity e,
                          ComponentManager& components) const;

        float GetVerticalTolerance(Entity e,
                                   ComponentManager& components) const;
    };
}