/**
 * @file PlayerJumpingState.h
 * @brief Player FSM state for upward jump movement, air control, and
 *        transitions into Falling or Grounded states.
 *
 * This state represents the player's behavior during the ascending phase
 * of a jump. It handles horizontal air control, variable jump height
 * (via jumpHeld), and transitions into Falling when upward velocity ends
 * or Grounded if the player lands early.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Verified JumpingState remains compatible with InputSystem.
 *       - Confirmed JumpingState does not initiate attacks; all attack
 *         initiation occurs from grounded states.
 *
 * @note Architectural Intent
 *       - JumpingState should contain *only* airborne movement and jump physics.
 *       - All grounded locomotion is handled by GroundedState.
 *       - All falling behavior is delegated to FallingState.
 *       - JumpingState should not contain combat logic or input branching
 *         unrelated to jump physics.
 */

#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @class PlayerJumpingState
 * @brief Handles upward movement, air control, and transition to Falling.
 */
class PlayerJumpingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    /**
     * @brief Entering JumpingState does not require initialization.
     *        Jump physics are handled entirely in Update().
     */
    void Enter() override {}

    /**
     * @brief Per-frame update for air control, jump physics, and transitions
     *        to Falling or Grounded.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt) override;
};
