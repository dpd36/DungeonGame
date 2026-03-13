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
    if (player.onGround){
        FSM_LOG("FSM: Falling → Grounded (onGround == true)");
        fsm.ChangeState(PlayerStateID::Grounded);
    }
}