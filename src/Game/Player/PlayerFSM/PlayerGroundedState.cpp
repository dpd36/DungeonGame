#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerGroundedState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"
#include <algorithm>




void PlayerGroundedState::Enter() {
    FSM_LOG("FSM: Enter Grounded");
    // Reset vertical velocity when touching ground
    player.velocityY = 0.0f;
}

void PlayerGroundedState::Update(float dt) {
    FSM_LOG("FSM: Update Grounded");
    // -----------------------------
    // Horizontal Movement
    // -----------------------------
    static float moveHoldTimer = 0.0f;

    float moveInput = 0.0f;
    if (player.inputHandler.IsMoveLeftDown())  moveInput -= 1.0f;
    if (player.inputHandler.IsMoveRightDown()) moveInput += 1.0f;

    // Sprint detection
    if (moveInput != 0.0f)
        moveHoldTimer += dt;
    else
        moveHoldTimer = 0.0f;

    bool sprint = (moveHoldTimer >= player.SPRINT_DELAY);
    float maxSpeed = sprint ? (player.MAX_RUN_SPEED * player.SPRINT_MULTIPLIER)
                            : player.MAX_RUN_SPEED;

    float targetSpeed = moveInput * maxSpeed;

    if (moveInput != 0.0f) {
        player.facingRight = (moveInput > 0);

        float speedDiff = targetSpeed - player.velocityX;
        float accelAmount = player.ACCELERATION * dt;

        speedDiff = std::clamp(speedDiff, -accelAmount, accelAmount);
        player.velocityX += speedDiff;
    }
    else {
        // Apply friction when no input
        float frictionAmount = player.FRICTION * dt;
        if (player.velocityX > 0.0f)
            player.velocityX = std::max(0.0f, player.velocityX - frictionAmount);
        else
            player.velocityX = std::min(0.0f, player.velocityX + frictionAmount);
    }

    // -----------------------------
    // Jump Handling
    // -----------------------------
    bool jumpHeld = player.inputHandler.IsJumpDown();
    bool jumpPressed = player.inputHandler.IsJumpPressed();

    bool oldOnGround = player.onGround;

    player.jump.Update(dt, player.onGround, jumpPressed, jumpHeld,
                       player.JUMP_FORCE, player.velocityY);

    player.prevJumpHeld = jumpHeld;

    // -----------------------------
    // State Transitions
    // -----------------------------
    if (oldOnGround && !player.onGround && player.velocityY < 0.0f) {
        FSM_LOG("FSM: Grounded → Jumping (left ground while moving upward)");
        fsm.ChangeState(PlayerStateID::Jumping);
        return; 
    }

    if (!player.onGround) {
        if (player.velocityY < 0.0f) {
            FSM_LOG("FSM: Grounded → Jumping (velocityY < 0)");
            fsm.ChangeState(PlayerStateID::Jumping);
        } else {
            FSM_LOG("FSM: Grounded → Falling (velocityY >= 0)");
            fsm.ChangeState(PlayerStateID::Falling);
        }
        return;
    }
}