#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include "Engine/Rendering/Direction.h"

/**
 * @file PlayerStateComponent.h
 * @brief Stores high-level gameplay state + all FSM timers for controllable entities.
 *
 * CHANGE LOG (SCRUM‑164 / SCRUM‑165 / SCRUM‑170):
 *  - Migrated legacy Player FSM state into ECS component.
 *  - Added PlayerState enum (Idle, Walk, Run, Jump, Fall, Dash, Attack, Hurt, Climb, Dead).
 *  - Added previousState for clean state transitions.
 *  - Added stateTimer for per-state timing logic.
 *  - Added coyoteTimer (grace period after leaving ground).
 *  - Added jumpBufferTimer (buffered jump input window).
 *  - Added dashCooldown + attackCooldown (spam prevention).
 *  - Added dashDuration + dashTimer (dash state timing).
 *  - Added invulnTimer (FSM-level invulnerability after Hurt).
 *  - Removed grounded flag (PhysicsComponent::isGrounded is authoritative).
 *
 * Purpose:
 *   - Decouples gameplay state from animation, physics, and input.
 *   - Allows EntityStateSystem to implement a clean, data-driven FSM.
 *   - Allows AnimationSystem to select animations based on state + facing.
 *   - Allows DamageSystem to trigger Hurt state + temporary invulnerability.
 *
 * Notes:
 *   - stateTimer is reset by EntityStateSystem when state changes.
 *   - Cooldowns are decremented by EntityStateSystem.
 *   - invulnTimer is decremented by EntityStateSystem and prevents Hurt re-entry.
 *   - CombatStatsComponent.invincibilityTimer is still used for combat gating.
 */

namespace ECS
{
    // -------------------------------------------------------------------------
    // High-level gameplay states used by EntityStateSystem
    // -------------------------------------------------------------------------
    enum class PlayerState
    {
        Idle,
        Walk,
        Run,
        Jump,
        Fall,
        Dash,
        Attack,
        Hurt,
        Climb,
        Dead,
        DeadFinished  // NEW: Marks completion of death animation
    };

    // -------------------------------------------------------------------------
    // Component storing FSM state + timers
    // -------------------------------------------------------------------------
    struct PlayerStateComponent
    {
        PlayerState state         = PlayerState::Idle;  ///< Current state
        PlayerState previousState = PlayerState::Idle;  ///< Last frame's state

        bool jumpCutApplied = false;  ///< Whether variable jump height has been applied this jump
        
        float stateTimer      = 0.0f;  ///< Time spent in current state
        float coyoteTimer     = 0.0f;  ///< Grace period after leaving ground
        float jumpBufferTimer = 0.0f;  ///< Buffered jump input window

        float dashCooldown    = 0.0f;  ///< Prevents dash spam
        float attackCooldown  = 0.0f;  ///< Prevents attack spam

        float dashDuration    = 0.15f; ///< Total duration of dash
        float dashTimer       = 0.0f;  ///< Remaining dash time

        float invulnTimer     = 0.0f;  ///< FSM-level invulnerability (Hurt → recovery)

        Game::Direction::Type deathFacing = Game::Direction::East;
    };
}

ECS_REQUIRE_NAMESPACE(PlayerStateComponent);