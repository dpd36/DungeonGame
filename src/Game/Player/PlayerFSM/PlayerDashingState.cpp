/**
 * @file PlayerDashingState.cpp
 * @brief Handles dash initiation, dash velocity maintenance, dash timing,
 *        and transitions back to Grounded or Falling states.
 *
 * This state represents the player's behavior during a dash. It initializes
 * dash velocity, applies movement locking, manages dash duration, and
 * transitions back to locomotion states when the dash ends.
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

#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerDashingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"

void PlayerDashingState::Enter() {
    FSM_LOG("FSM: Enter Dashing");

    player.isDashing = true;
    player.dashTimer = player.DASH_DURATION;
    player.dashCooldown = player.DASH_COOLDOWN;

    // Determine dash direction and apply initial velocity
    player.facingRight = (player.dashDirection > 0);
    player.velocityX = player.dashDirection * player.DASH_SPEED;
    player.velocityY = 0.0f;
}

void PlayerDashingState::Update(float dt) {
    FSM_LOG("FSM: Update Dashing");

    // Decrease dash timer
    player.dashTimer -= dt;

    // End dash when timer expires
    if (player.dashTimer <= 0.0f) {
        player.isDashing = false;
        player.velocityX = 0.0f;

        if (player.onGround) {
            FSM_LOG("FSM: Dashing → Grounded (dashTimer expired, onGround == true)");
            fsm.ChangeState(PlayerStateID::Grounded);
        } else {
            FSM_LOG("FSM: Dashing → Falling (dashTimer expired, onGround == false)");
            fsm.ChangeState(PlayerStateID::Falling);
        }
        return;
    }

    // Maintain dash velocity throughout the dash
    player.velocityX = player.dashDirection * player.DASH_SPEED;
}
