/**
 * @file PlayerJumpingState.cpp
 * @brief Handles airborne movement during the upward phase of a jump,
 *        including air control, jump physics, and transitions to Falling
 *        or Grounded states.
 *
 * This state represents the player's behavior while ascending in a jump.
 * It manages horizontal air control, variable jump height (via jumpHeld),
 * gravity application, and transitions into Falling or Grounded depending
 * on velocity and collision state.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Updated documentation to match engine-wide style.
 *       - Verified JumpingState remains compatible with new InputSystem.
 *       - Confirmed JumpingState does not block attack transitions
 *         (attack initiation only occurs from grounded states).
 *
 * @note Architectural Intent
 *       - JumpingState should contain *only* airborne movement and jump physics.
 *       - All attack initiation occurs in GroundedState.
 *       - All falling behavior is delegated to FallingState.
 *       - JumpingState should not modify grounded locomotion logic.
 */

#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerJumpingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"
#include <algorithm>

void PlayerJumpingState::Update(float dt) {
    FSM_LOG("FSM: Update Jumping");

    // -----------------------------
    // Air Movement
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
    // Jump Physics
    // -----------------------------
    bool jumpHeld = player.inputHandler.IsJumpDown();
    bool jumpPressed = player.inputHandler.IsJumpPressed();

    player.jump.Update(dt, player.onGround, jumpPressed, jumpHeld,
                       player.JUMP_FORCE, player.velocityY);

    player.prevJumpHeld = jumpHeld;

    // -----------------------------
    // State Transitions
    // -----------------------------
    // Transition to Falling when upward velocity ends
    if (player.velocityY >= 0.0f) {
        FSM_LOG("FSM: Jumping → Falling (velocityY >= 0)");
        fsm.ChangeState(PlayerStateID::Falling);
        return;
    }

    // Transition to Grounded if landing early
    if (player.onGround) {
        FSM_LOG("FSM: Jumping → Grounded (onGround == true)");
        fsm.ChangeState(PlayerStateID::Grounded);
        return;
    }
}
