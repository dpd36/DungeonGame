#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * ============================================================================
 * @file PhysicsComponent.h
 * @brief Authoritative physics state for an entity.
 *
 * OVERVIEW
 * --------
 * PhysicsComponent stores all low-level physics state used by the fixed-step
 * physics pipeline. It contains *no* movement logic, *no* collision logic, and
 * *no* gameplay logic. It is a pure data container.
 *
 * This component is consumed by:
 *   • PhysicsMovementSystem  → acceleration, gravity, velocity integration
 *   • CollisionSystem        → grounded state + velocity zeroing
 *   • PhysicsPostSystem      → friction, damping, slope adjustments
 *
 * TransformComponent remains pure spatial data (x, y only).
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store velocity (vx, vy)
 * • Store optional acceleration (ax, ay)
 * • Store gravity parameters (gravityEnabled, gravityScale)
 * • Store grounded state (set ONLY by CollisionSystem)
 * • Store friction/damping modifiers
 * • Store mass for impulses/knockback
 * • Store temporary speed boosts (dash, powerups)
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Movement logic (MovementSystem / PhysicsMovementSystem)
 * • Collision detection (CollisionSystem)
 * • Rendering (RendererSystem)
 * • Animation (AnimationSystem)
 *
 * ============================================================================
 */
namespace ECS
{
    struct PhysicsComponent
    {
        // ---------------------------------------------------------------------
        // Velocity (pixels per second)
        // ---------------------------------------------------------------------
        float vx = 0.0f;
        float vy = 0.0f;

        // Temporary speed boosts (dash, powerups)
        float speedBoost = 0.0f;

        // ---------------------------------------------------------------------
        // Acceleration (pixels per second squared)
        //
        // NOTE:
        //   Most engines compute acceleration inside PhysicsMovementSystem.
        //   These fields remain for gameplay forces (knockback, impulses, etc.)
        // ---------------------------------------------------------------------
        float ax = 0.0f;
        float ay = 0.0f;

        // ---------------------------------------------------------------------
        // Gravity
        // ---------------------------------------------------------------------
        bool  gravityEnabled = true;
        float gravityScale   = 20.0f;   ///< Multiplier for global gravity constant

        // ---------------------------------------------------------------------
        // Damping + friction
        //
        // Applied by PhysicsPostSystem when grounded:
        //   effective = damping * friction * tileFriction
        // ---------------------------------------------------------------------
        float damping  = 0.95f;  ///< General slowdown factor
        float friction = 0.98f;  ///< Entity-specific friction modifier
        float feetOffsetX = 0.0f;

        // ---------------------------------------------------------------------
        // Grounded flag (set ONLY by CollisionSystem)
        // ---------------------------------------------------------------------
        bool isGrounded = false;
        bool ignoreTileGroundingThisFrame = false;

        // ---------------------------------------------------------------------
        // Mass (used for knockback, impulses, physics interactions)
        // ---------------------------------------------------------------------
        float mass = 1.0f;
    };
}

ECS_REQUIRE_NAMESPACE(PhysicsComponent);