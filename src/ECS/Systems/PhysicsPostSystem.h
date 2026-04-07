// PhysicsPostSystem.h
#pragma once

/**
 * ============================================================================
 * @file PhysicsPostSystem.h
 * @brief Post‑physics adjustments: friction, slope alignment, damping.
 *
 * OVERVIEW
 * --------
 * PhysicsPostSystem runs AFTER PhysicsMovementSystem and AFTER CollisionSystem.
 * It applies:
 *   • Ground friction (tile friction × phys.friction × phys.damping)
 *   • Slope‑aligned velocity adjustments (using TilemapCollision metadata)
 *
 * This system does NOT:
 *   • Integrate velocity (PhysicsMovementSystem)
 *   • Resolve collisions (CollisionSystem)
 *   • Apply gravity (PhysicsMovementSystem)
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "Engine/Physics/TilemapCollision.h"
#include "ECS/ComponentNamespaceGuard.h"

namespace ECS
{
    class PhysicsPostSystem : public System
    {
    public:
        PhysicsPostSystem() : System(SystemPhase::Fixed) {}

        void SetCollisionOracle(const Game::TilemapCollision* oracle)
        {
            m_collision = oracle;
        }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        const Game::TilemapCollision* m_collision = nullptr;

        void ApplyFriction(EntityRegistry& registry,
                           ComponentManager& components,
                           float dt);

        void ApplySlopePhysics(EntityRegistry& registry,
                               ComponentManager& components,
                               float dt);
    };
}

ECS_REQUIRE_NAMESPACE(PhysicsPostSystem);
