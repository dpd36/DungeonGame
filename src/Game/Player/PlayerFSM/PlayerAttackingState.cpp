#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerAttackingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"
#include <algorithm>



void PlayerAttackingState::Enter() {
    FSM_LOG("FSM: Enter Attacking");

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
    FSM_LOG("FSM: Update Attacking");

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

        if (player.onGround) {
            FSM_LOG("FSM: Attacking → Grounded (attackTimer expired, onGround == true)");
            fsm.ChangeState(PlayerStateID::Grounded);
        } else {
            FSM_LOG("FSM: Attacking → Falling (attackTimer expired, onGround == false)");
            fsm.ChangeState(PlayerStateID::Falling);
        }
        return;
    }
}