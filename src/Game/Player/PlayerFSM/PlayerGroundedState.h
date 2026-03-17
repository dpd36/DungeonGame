/**
 * @file PlayerGroundedState.h
 * @brief Player FSM state for grounded movement, sprinting, friction, and jump initiation.
 *
 * This state represents the player's behavior while standing or running on solid ground.
 * It handles horizontal acceleration, sprint detection, friction, and the initiation of
 * jumps. GroundedState is responsible only for grounded locomotion and transitions into
 * airborne or combat states.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Ensured GroundedState participates in attackPressed → Attacking transition.
 *       - Verified consistency with InputSystem and PlayerFSM architecture.
 *
 * @note Architectural Intent
 *       - Maintain strict separation between input, FSM logic, and physics.
 *       - GroundedState should not contain combat logic; it only triggers transitions.
 *       - All attack behavior is delegated to PlayerAttackingState.
 *       - All airborne behavior is delegated to Jumping/Falling states.
 */

#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @class PlayerGroundedState
 * @brief Handles grounded locomotion and transitions to Jumping, Falling, and Attacking states.
 */
class PlayerGroundedState : public PlayerState {
public:
    using PlayerState::PlayerState;

    /**
     * @brief Called when entering the grounded state.
     *        Resets vertical velocity and prepares grounded locomotion.
     */
    void Enter() override;

    /**
     * @brief Per-frame update for grounded movement, sprinting, friction,
     *        jump initiation, and state transitions.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt) override;
};


