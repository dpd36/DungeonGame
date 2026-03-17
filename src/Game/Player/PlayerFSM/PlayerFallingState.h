/**
 * @file PlayerFallingState.h
 * @brief Player FSM state for downward airborne movement, limited air control,
 *        and transitions back to Grounded upon landing.
 *
 * This state represents the player's behavior while descending in the air.
 * It handles horizontal air control, relies on Player::UpdatePhysics for
 * gravity application, and transitions into Grounded when the player lands.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Verified FallingState remains compatible with InputSystem.
 *       - Confirmed FallingState does not initiate attacks; all attack
 *         initiation occurs from grounded states.
 *
 * @note Architectural Intent
 *       - FallingState should contain *only* downward airborne movement logic.
 *       - Gravity is handled externally by Player::UpdatePhysics.
 *       - All upward movement is handled by JumpingState.
 *       - FallingState should not contain combat logic or grounded locomotion.
 */

#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @class PlayerFallingState
 * @brief Handles downward movement, air control, and landing detection.
 */
class PlayerFallingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    /**
     * @brief Entering FallingState requires no initialization.
     *        Gravity and airborne physics are handled externally.
     */
    void Enter() override {}

    /**
     * @brief Per-frame update for air control and transition to Grounded
     *        when landing.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt) override;
};
