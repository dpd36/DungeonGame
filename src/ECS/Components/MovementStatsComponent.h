#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * ============================================================================
 * @file MovementStatsComponent.h
 * @brief Tunable movement parameters for PhysicsMovementSystem.
 *
 * OVERVIEW
 * --------
 * MovementStatsComponent defines all tunable parameters that control how an
 * entity accelerates, jumps, and moves. These values are consumed by:
 *
 *   • PhysicsMovementSystem  (acceleration, gravity scaling)
 *   • CollisionSystem        (ground detection)
 *   • PhysicsPostSystem      (friction, slope behavior)
 *
 * This component contains *no* logic — only data.
 *
 * ============================================================================
 */
namespace ECS
{
    struct MovementStatsComponent
    {
        // ---------------------------------------------------------------------
        // Horizontal Movement
        // ---------------------------------------------------------------------
        float walkSpeed      = 160.0f;   ///< Low-speed movement (unused but kept for future)
        float runSpeed       = 350.0f;   ///< Target horizontal speed when holding input
        float acceleration   = 900.0f;  ///< How fast velocity approaches runSpeed
        float deceleration   = 1200.0f;  ///< How fast velocity slows/reverses direction
        float airControl     = 0.85f;    ///< Fraction of acceleration allowed while airborne

        // ---------------------------------------------------------------------
        // Jumping
        // ---------------------------------------------------------------------
        float jumpImpulse    = 300.0f;   ///< Upward velocity applied on jump
        float coyoteTime     = 0.10f;    ///< Grace period after leaving ground
        float jumpBufferTime = 0.10f;    ///< Buffered jump input window

        // ---------------------------------------------------------------------
        // Dashing (future)
        // ---------------------------------------------------------------------
        float dashSpeed      = 600.0f;   ///< Horizontal dash velocity
        float dashDuration   = 0.15f;    ///< Dash time in seconds
    };
}

ECS_REQUIRE_NAMESPACE(MovementStatsComponent);
