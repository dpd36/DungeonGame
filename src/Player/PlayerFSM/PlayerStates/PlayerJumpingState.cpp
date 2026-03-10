#include "../../Player.h"
#include "PlayerJumpingState.h"
#include "../PlayerFSM.h"
#include <algorithm>
#include "StateDebug.h"


void PlayerJumpingState::Update(float dt) {
    FSM_LOG("Update: Jumping");
    // Debug: log pointers to help diagnose EXC_BAD_ACCESS when reading player
    // std::cout << "[DBG] PlayerJumpingState this=" << this
    //           << " player_ptr=" << &player << std::endl;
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
        fsm.ChangeState(PlayerStateID::Falling);
        return; // avoid accessing this after state change
    }

    if (player.onGround) {
        fsm.ChangeState(PlayerStateID::Grounded);
        return; // avoid accessing this after state change
    }
}