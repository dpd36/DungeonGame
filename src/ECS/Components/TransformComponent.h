#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * ============================================================================
 * @file TransformComponent.h
 * @brief World‑space position for an entity.
 *
 * OVERVIEW
 * --------
 * TransformComponent stores ONLY the world‑space position of an entity.
 * It contains no rotation, no scale, and no physics data. It is the anchor
 * used by physics, collision, animation, and rendering systems.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store world‑space position (x, y)
 * • Provide the canonical location for physics + rendering
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Velocity (PhysicsComponent)
 * • Collision bounds (CollisionComponent)
 * • Sprite scale/flip/tint (SpriteComponent)
 * • Rotation or visual transforms (SpriteComponent / AnimationComponent)
 * • Camera zoom (Camera)
 *
 * WHY NO ROTATION/SCALE?
 * -----------------------
 * The engine is pixel‑perfect and sprite‑sheet‑driven. Rotation and scale
 * belong in SpriteComponent or AnimationComponent, not in TransformComponent.
 * Keeping TransformComponent minimal ensures:
 *
 *   • deterministic physics
 *   • deterministic collision
 *   • clean separation of concerns
 *   • zero ambiguity between visual scale vs physics scale
 *
 * ============================================================================
 */

namespace ECS
{
    struct TransformComponent
    {
        float x = 0.0f;   ///< World‑space X position (pixels)
        float y = 0.0f;   ///< World‑space Y position (pixels)
    };
}

ECS_REQUIRE_NAMESPACE(TransformComponent);
