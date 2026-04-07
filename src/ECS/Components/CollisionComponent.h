#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file CollisionComponent.h
 * @brief Stores collision-related metadata for an entity.
 *
 * This component does NOT contain collision logic. It simply marks an entity
 * as collidable and provides optional metadata used by the CollisionSystem.
 *
 * Responsibilities:
 *   - Identify whether an entity participates in collision.
 *   - Provide per-entity collision flags (solid, trigger, etc.).
 *   - Provide optional custom bounding-box offsets.
 *
 * This component does NOT:
 *   - Perform collision detection (CollisionSystem handles that).
 *   - Resolve penetration or movement (CollisionSystem + PhysicsSystem).
 *   - Store world position (TransformComponent handles that).
 *
 * Keeping collision metadata isolated ensures clean separation between:
 *   - Transform (position)
 *   - Physics (movement)
 *   - Collision (AABB + flags)
 *   - Rendering (visuals)
 */

namespace ECS
{
    struct CollisionComponent
    {
        /**
         * @brief Whether this entity should block movement.
         *
         * true  → entity is solid (walls, crates, enemies, player)
         * false → entity is non-solid (triggers, sensors, pickups)
         */
        bool isSolid = true;

        /**
         * @brief Whether this entity acts as a trigger volume.
         *
         * Triggers do not block movement but fire events when overlapped.
         * Example: pressure plates, item pickups, hitboxes.
         */
        bool isTrigger = false;

        /**
         * @brief Optional offset applied to the entity's AABB.
         *
         * This allows the collision box to differ from the sprite size.
         * Example: a tall sprite may have a smaller collision footprint.
         */
        float offsetX = 0.0f;

        /**
         * @brief Optional offset applied to the entity's AABB.
         */
        float offsetY = 0.0f;

        /**
         * @brief Optional custom width for the collision box.
         *
         * If set to <= 0, the CollisionSystem will use the default size
         * defined by the entity's TransformComponent or SpriteData.
         */
        float width = 0.0f;

        /**
         * @brief Optional custom height for the collision box.
         */
        float height = 0.0f;

                /**
         * @brief Whether this collider applies knockback on collision.
         *
         * Example:
         *   - Enemies: true  (they knock the player away)
         *   - Player:  false (player does not knock enemies by body alone)
         */
        bool knockbackEnabled = false;

        /**
         * @brief Strength of knockback impulse applied to the other entity.
         *
         * Units: pixels/second (applied to PhysicsComponent velocity).
         */
        float knockbackStrength = 0.0f;

    };
}
ECS_REQUIRE_NAMESPACE(CollisionComponent);