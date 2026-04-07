#pragma once

/**
 * ============================================================================
 * @file PhysicsMovementSystem.h
 * @brief Fixed‑step physics movement: acceleration, gravity, velocity, transform.
 *
 * OVERVIEW
 * --------
 * PhysicsMovementSystem performs authoritative movement integration. It applies:
 *   • Horizontal acceleration (walk → run model)
 *   • Air‑control scaling
 *   • Gravity (with terminal velocity)
 *   • Velocity integration
 *   • Transform updates
 *
 * This system does NOT:
 *   • Resolve collisions (CollisionSystem)
 *   • Apply friction (PhysicsPostSystem)
 *   • Apply slope‑aligned movement (PhysicsPostSystem)
 *   • Handle facing or animation (MovementSystem / AnimationSystem)
 *
 * EXECUTION ORDER (recommended)
 * -----------------------------
 *   1. InputSystem
 *   2. NetworkSystem
 *   3. MovementSystem
 *   4. PhysicsMovementSystem   ← authoritative movement
 *   5. CollisionSystem
 *   6. PhysicsPostSystem
 *   7. EntityStateSystem
 *   8. AnimationSystem
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    class PhysicsMovementSystem : public System
    {
    public:
        PhysicsMovementSystem() : System(SystemPhase::Fixed) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        void ApplyHorizontalMovement(EntityRegistry& registry,
                                     ComponentManager& components,
                                     float dt);

        void ApplyGravity(EntityRegistry& registry,
                          ComponentManager& components,
                          float dt);

        void IntegrateVelocity(EntityRegistry& registry,
                               ComponentManager& components,
                               float dt);

        void ApplyMovement(EntityRegistry& registry,
                           ComponentManager& components,
                           float dt);
    };
}
