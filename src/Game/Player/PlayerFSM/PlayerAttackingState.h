/**
 * @file PlayerAttackingState.h
 * @brief Player FSM state for executing attacks, handling attack timing,
 *        movement locking, and transitions back to locomotion states.
 *
 * This state represents the player's behavior during an attack animation.
 * It manages attack duration, cooldown initialization, optional movement
 * locking (for heavy attacks), and transitions back to Grounded or Falling
 * depending on the player's physics state when the attack ends.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Verified that GroundedState correctly transitions into AttackingState.
 *       - Ensured AttackingState handles only attack execution logic.
 *
 * @note Architectural Intent
 *       - PlayerAttackingState should not process input directly.
 *       - All attack initiation occurs in GroundedState or other states.
 *       - This state is responsible only for attack timing, movement lock,
 *         and determining the correct exit state (Grounded or Falling).
 *       - Hitbox activation and combat logic will migrate to a dedicated
 *         PlayerCombatComponent in a future refactor.
 */

#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @class PlayerAttackingState
 * @brief Executes attack behavior and manages transitions after attack completion.
 */
class PlayerAttackingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    /**
     * @brief Called when entering the attacking state.
     *        Initializes attack timers, cooldown, and movement lock.
     */
    void Enter() override;

    /**
     * @brief Per-frame update for attack timing, movement lock, gravity,
     *        and transitions back to Grounded or Falling.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt) override;
};

