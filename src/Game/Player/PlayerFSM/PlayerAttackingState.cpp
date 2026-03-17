/**
 * @file PlayerAttackingState.cpp
 * @brief Handles player attack execution, movement locking, attack timing,
 *        and transitions back to Grounded or Falling states.
 *
 * This state represents the player's behavior during an attack animation.
 * It manages attack duration, cooldown, movement locking (for heavy attacks),
 * gravity application while airborne, and transitions out of the attack state.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Verified attackPressed → Attacking transition from GroundedState.
 *       - Updated documentation to match engine-wide style.
 *       - Ensured attackTimer and cooldown are initialized on Enter().
 *       - Confirmed movement locking behavior for heavy attacks.
 *
 * @note Architectural Intent
 *       - PlayerAttackingState should contain *only* attack execution logic.
 *       - All input handling occurs in Player.cpp → PlayerFSM.
 *       - All grounded/airborne transitions occur here based on physics state.
 *       - Hitbox activation is handled externally by PlayerCombatComponent
 *         (future migration target).
 */

#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerAttackingState.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Engine/DebugSystem/FSMLog.h"
#include <algorithm>

void PlayerAttackingState::Enter() {
    FSM_LOG("FSM: Enter Attacking");

    // Begin attack
    player.isAttacking = true;
    player.attackTimer = player.ATTACK_DURATION;
    player.attackCooldown = player.ATTACK_COOLDOWN;

    // Light attacks allow movement; heavy/special attacks lock movement
    bool isLightAttack = (player.lastAttackType == 0);
    player.lockMovementDuringAttack = !isLightAttack;

    if (player.lockMovementDuringAttack)
        player.velocityX = 0.0f;
}

void PlayerAttackingState::Update(float dt) {
    FSM_LOG("FSM: Update Attacking");

    // Decrease attack timer
    player.attackTimer -= dt;

    // Lock horizontal movement if required
    if (player.lockMovementDuringAttack)
        player.velocityX = 0.0f;

    // Apply gravity if airborne
    if (!player.onGround) {
        player.velocityY += player.GRAVITY * dt;
        player.velocityY = std::min(player.velocityY, player.MAX_FALL_SPEED);
    }

    // End attack when timer expires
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
