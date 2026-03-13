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
    if (player.velocityY >= 0.0f) {
        FSM_LOG("FSM: Jumping → Falling (velocityY >= 0)");
        fsm.ChangeState(PlayerStateID::Falling);
        return; // avoid accessing this after state change
    }

    if (player.onGround) {
        FSM_LOG("FSM: Jumping → Grounded (onGround == true)");
        fsm.ChangeState(PlayerStateID::Grounded);
        return; // avoid accessing this after state change
    }
}