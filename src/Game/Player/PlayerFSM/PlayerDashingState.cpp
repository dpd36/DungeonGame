#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerDashingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"




void PlayerDashingState::Enter() {
    FSM_LOG("FSM: Enter Dashing");
    player.isDashing = true;
    player.dashTimer = player.DASH_DURATION;
    player.dashCooldown = player.DASH_COOLDOWN;

    player.facingRight = (player.dashDirection > 0);
    player.velocityX = player.dashDirection * player.DASH_SPEED;
    player.velocityY = 0.0f;
}

void PlayerDashingState::Update(float dt) {
    FSM_LOG("FSM: Update Dashing");
    player.dashTimer -= dt;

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

    // Maintain dash velocity
    player.velocityX = player.dashDirection * player.DASH_SPEED;
}