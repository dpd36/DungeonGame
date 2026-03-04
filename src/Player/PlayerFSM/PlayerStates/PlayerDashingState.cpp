#include "../../Player.h"
#include "PlayerDashingState.h"
#include "../PlayerFSM.h"
#include "StateDebug.h"


void PlayerDashingState::Enter() {
    FSM_LOG("Enter: Dashing");
    player.isDashing = true;
    player.dashTimer = player.DASH_DURATION;
    player.dashCooldown = player.DASH_COOLDOWN;

    player.facingRight = (player.dashDirection > 0);
    player.velocityX = player.dashDirection * player.DASH_SPEED;
    player.velocityY = 0.0f;
}

void PlayerDashingState::Update(float dt) {
    FSM_LOG("Update: Dashing");
    player.dashTimer -= dt;

    if (player.dashTimer <= 0.0f) {
        player.isDashing = false;
        player.velocityX = 0.0f;

        fsm.ChangeState(player.onGround
                        ? PlayerStateID::Grounded
                        : PlayerStateID::Falling);
        return;
    }

    // Maintain dash velocity
    player.velocityX = player.dashDirection * player.DASH_SPEED;
}