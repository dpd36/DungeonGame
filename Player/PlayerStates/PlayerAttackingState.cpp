#include "../Player.h"
#include "PlayerAttackingState.h"
#include "../PlayerFSM.h"
#include <algorithm>
#include "../StateDebug.h"


void PlayerAttackingState::Enter() {
    FSM_LOG("Enter: Attacking");

    player.isAttacking = true;
    player.attackTimer = player.ATTACK_DURATION;
    player.attackCooldown = player.ATTACK_COOLDOWN;

    // Light attacks allow movement; heavy/special lock movement
    bool isLightAttack = (player.lastAttackType == 0);
    player.lockMovementDuringAttack = !isLightAttack;

    if (player.lockMovementDuringAttack)
        player.velocityX = 0.0f;
}

void PlayerAttackingState::Update(float dt) {
    FSM_LOG("Update: Attacking");

    player.attackTimer -= dt;

    if (player.lockMovementDuringAttack)
        player.velocityX = 0.0f;

    // Apply gravity if airborne
    if (!player.onGround) {
        player.velocityY += player.GRAVITY * dt;
        player.velocityY = std::min(player.velocityY, player.MAX_FALL_SPEED);
    }

    // End attack
    if (player.attackTimer <= 0.0f) {
        player.velocityX = 0.0f;

        fsm.ChangeState(player.onGround
                        ? PlayerStateID::Grounded
                        : PlayerStateID::Falling);
        return;
    }
}