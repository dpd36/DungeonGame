#pragma once

/**
 * ============================================================================
 * @file AIMovementSystem.h
 * @brief Executes AI movement and traversal behavior.
 *
 * OVERVIEW
 * --------
 * AIMovementSystem is responsible for applying movement intent based on
 * AIState decisions.
 *
 * This includes:
 *   • Patrol movement
 *   • Chase movement
 *   • Alerted movement (toward last known position)
 *   • Flee movement
 *   • Gap jumping
 *   • Drop-down navigation
 *   • Airborne trajectory preservation
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • AIStateComponent (current behavior)
 *        • TransformComponent (position)
 *        • PhysicsComponent (velocity, grounded state)
 *        • MovementStatsComponent (speed/acceleration)
 *        • AIJumpComponent (jump rules)
 *        • AIDropDownComponent (drop-down permission)
 *        • AIPatrolComponent (waypoints)
 *
 *   - Writes:
 *        • PhysicsComponent.ax/ay (movement intent)
 *        • PhysicsComponent.vy (jump impulse)
 *
 * NOTES:
 *   - This system does NOT:
 *        • Decide state transitions (AIStateSystem)
 *        • Execute combat (AICombatSystem)
 *
 *   - Movement is applied as *intent* only.
 *   - PhysicsMovementSystem performs actual integration.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "Engine/Physics/TilemapCollision.h"

namespace ECS
{
    class AIMovementSystem : public System
    {
    public:
        AIMovementSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void SetCollisionOracle(const Game::TilemapCollision* oracle)
        {
            m_collision = oracle;
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        bool TryTriggerAIJump(Entity e, ComponentManager& components);
        bool CanPerformForwardOrDownwardJump(Entity e, ComponentManager& components) const;
        bool CanDropFromCurrentLedge(Entity e, ComponentManager& components) const;
        bool IsAtDropDownLedge(Entity e, ComponentManager& components) const;

    private:
        const Game::TilemapCollision* m_collision = nullptr;
    };
}