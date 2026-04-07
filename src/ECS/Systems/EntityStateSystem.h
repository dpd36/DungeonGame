#pragma once

#include "ECS/System.h"
#include "ECS/ComponentNamespaceGuard.h"

/**
 * ============================================================================
 * @file EntityStateSystem.h
 * @brief High‑level gameplay finite‑state machine (FSM) for controllable entities.
 *
 * OVERVIEW
 * --------
 * EntityStateSystem selects the *gameplay state* (Idle, Walk, Run, Jump, Fall,
 * Attack, Dash, Hurt) based on physics, input, cooldowns, and movement stats.
 *
 * This system is responsible ONLY for gameplay logic. It does NOT select
 * animations. AnimationSelectionSystem is the sole authority for choosing
 * animation names based on PlayerStateComponent + FacingComponent.
 *
 * WRITES
 * ------
 * • PlayerStateComponent.state
 * • PlayerStateComponent.previousState
 * • PlayerStateComponent.stateTimer
 * • PlayerStateComponent.jumpBufferTimer
 * • PlayerStateComponent.coyoteTimer
 * • PlayerStateComponent.attackCooldown
 * • PlayerStateComponent.dashCooldown
 * • PlayerStateComponent.invulnTimer
 * • PhysicsComponent.vx / vy (dash impulse only)
 *
 * READS
 * -----
 * • InputComponent (movement, jump, dash, attack)
 * • PhysicsComponent (grounded, velocity)
 * • FacingComponent (dash direction)
 * • MovementStatsComponent (jump impulse, dash speed, timings)
 *
 * RESPONSIBILITIES
 * ----------------
 * • Implements the gameplay FSM (state transitions only)
 * • Handles jump buffering + coyote time
 * • Handles attack/dash cooldowns
 * • Handles hurt lockout + invulnerability
 * • Applies dash impulse to PhysicsComponent
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Does NOT select animations (AnimationSelectionSystem)
 * • Does NOT advance animation frames (AnimationSystem)
 * • Does NOT apply gravity or movement (PhysicsMovementSystem)
 * • Does NOT resolve collisions (CollisionSystem)
 * • Does NOT activate hitboxes (CombatSystem)
 *
 * NOTES
 * -----
 * • Remote players may not have InputComponent; system handles this safely.
 * • Movement tuning (jump impulse, move speed, dash speed, etc.) is fully
 *   data‑driven via MovementStatsComponent.
 *
 * ============================================================================
 */

namespace ECS
{
    class EntityStateSystem : public System
    {
    public:
        EntityStateSystem()
            : System(SystemPhase::Logic) {}

        /**
         * @brief Updates gameplay state for all tagged entities.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;
    };
}

ECS_REQUIRE_NAMESPACE(EntityStateSystem);
