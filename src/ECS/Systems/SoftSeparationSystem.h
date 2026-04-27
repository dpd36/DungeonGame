#pragma once

/**
 * ============================================================================
 * @file SoftSeparationSystem.h
 * @brief Soft horizontal spacing between player and enemy bodies.
 *
 * OVERVIEW
 * --------
 * SoftSeparationSystem prevents the player and enemies from occupying the same
 * body space without treating them as hard-solid AABB colliders.
 *
 * This system exists because hard player/enemy body collision can create
 * wedge-lock scenarios:
 *
 *   • Enemy pushes player into tile geometry
 *   • CollisionSystem pushes player back
 *   • Enemy AI pushes again next frame
 *   • Player becomes stuck or jittering between enemy and tiles
 *
 * Instead of resolving player/enemy contact inside CollisionSystem, this system
 * applies a small horizontal separation force before tile collision runs.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Detect player/enemy AABB overlap
 *   • Apply horizontal-only soft separation
 *   • Move the enemy more than the player
 *   • Stop horizontal velocity driving entities further into overlap
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   • Tile collision
 *   • Ground detection
 *   • Damage / combat
 *   • Hitbox / hurtbox resolution
 *   • Enemy-vs-enemy separation
 *
 * SYSTEM ORDER
 * ------------
 * Recommended fixed-step order:
 *
 *   AIMovementSystem
 *   AISeparationSystem
 *   SoftSeparationSystem
 *   PhysicsMovementSystem
 *   CollisionSystem
 *   PhysicsPostSystem
 *
 * ============================================================================
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"

namespace ECS
{
    class SoftSeparationSystem : public System
    {
    public:
        SoftSeparationSystem()
            : System(SystemPhase::Fixed)
        {
        }

        /**
         * @brief Applies soft horizontal player/enemy separation.
         *
         * This runs during the fixed-step pipeline before hard tile collision.
         * It intentionally avoids vertical correction so enemies cannot become
         * floors, ceilings, or wedge the player into platform geometry.
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        /**
         * @brief Computes an entity body AABB from transform + collision data.
         *
         * Matches the pivot-at-feet convention used by CollisionSystem:
         *
         *   left   = transform.x + collision.offsetX
         *   bottom = transform.y + collision.offsetY
         *
         * @param tr      Entity transform.
         * @param col     Entity collision component.
         * @param left    Output left edge.
         * @param top     Output top edge.
         * @param right   Output right edge.
         * @param bottom  Output bottom edge.
         */
        void ComputeAABB(const TransformComponent& tr,
                         const CollisionComponent& col,
                         float& left,
                         float& top,
                         float& right,
                         float& bottom) const;
    };
}