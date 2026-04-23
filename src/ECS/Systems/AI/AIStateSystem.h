#pragma once

/**
 * ============================================================================
 * @file AIStateSystem.h
 * @brief Determines AI state transitions (behavior selection).
 *
 * OVERVIEW
 * --------
 * AIStateSystem is responsible for selecting *what* an AI entity should do.
 * It evaluates sensory input and internal state to transition between:
 *
 *   Idle → Patrol → Alerted → Chase → Attack → Block → Flee
 *
 * This system defines the AI decision layer.
 *
 * RESPONSIBILITIES:
 *   - Reads:
 *        • AIStateComponent (current state + timers)
 *        • AIVisionComponent (player visibility)
 *        • AIMemoryComponent (last known position)
 *        • AIPatrolComponent (patrol availability)
 *        • CombatStatsComponent (attack cooldowns)
 *        • HitboxComponent (attack reach)
 *        • AIRangedComponent (ranged attack capability)
 *        • TransformComponent (position comparisons)
 *
 *   - Writes:
 *        • AIStateComponent.state (behavior transitions)
 *        • AIStateComponent.stateTimer (reset on transition)
 *
 * NOTES:
 *   - This system does NOT:
 *        • Move entities
 *        • Apply physics
 *        • Execute attacks or blocks
 *
 *   - Combat execution is handled by AICombatSystem.
 *   - Movement execution is handled by AIMovementSystem.
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    class AIStateSystem : public System
    {
    public:
        AIStateSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}