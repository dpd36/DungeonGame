/**
 * @file PlayerDashingState.h
 * @brief Player FSM state for high‑speed horizontal movement with fixed duration.
 *
 * This state represents the player's behavior during a dash. It initializes
 * dash velocity, locks movement direction, manages dash duration, and
 * transitions back to Grounded or Falling when the dash ends.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Verified DashingState remains compatible with InputSystem.
 *       - Confirmed DashingState does not initiate attacks; all attack
 *         initiation occurs from grounded states.
 *
 * @note Architectural Intent
 *       - DashingState should contain *only* dash execution logic.
 *       - Dash initiation occurs in GroundedState or other locomotion states.
 *       - Gravity is handled externally by Player::UpdatePhysics.
 *       - DashingState should not contain combat logic or grounded movement.
 */

#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @class PlayerDashingState
 * @brief Handles high-speed horizontal movement with fixed duration.
 */
class PlayerDashingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    /**
     * @brief Called when entering the dashing state.
     *        Initializes dash velocity, direction, and timers.
     */
    void Enter() override;

    /**
     * @brief Per-frame update for dash timing, velocity maintenance,
     *        and transitions back to Grounded or Falling.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt) override;
};
