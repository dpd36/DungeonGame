/**
 * @file PlayerFallingState.cpp
 * @brief Handles downward airborne movement, limited air control, and
 *        transitions back to Grounded when landing.
 *
 * This state represents the player's behavior while descending in the air.
 * It manages horizontal air control, relies on Player::UpdatePhysics for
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

#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerFallingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"
#include <algorithm>

void PlayerFallingState::Update(float dt) {
    FSM_LOG("FSM: Update Falling");

    // -----------------------------
    // Air Movement (same as Jumping)
    // -----------------------------
    float moveInput = 0.0f;
    if (player.inputHandler.IsMoveLeftDown())  moveInput -= 1.0f;
    if (player.inputHandler.IsMoveRightDown()) moveInput += 1.0f;

    // Apply limited air control
    player.velocityX += moveInput * player.MAX_RUN_SPEED * 0.6f * dt;
    player.velocityX = std::clamp(player.velocityX,
                                  -player.MAX_RUN_SPEED,
                                   player.MAX_RUN_SPEED);

    // -----------------------------
    // Gravity handled in Player::UpdatePhysics
    // -----------------------------

    // -----------------------------
    // Landing Transition
    // -----------------------------
    if (player.onGround) {
        FSM_LOG("FSM: Falling → Grounded (onGround == true)");
        fsm.ChangeState(PlayerStateID::Grounded);
        return;
    }
}
