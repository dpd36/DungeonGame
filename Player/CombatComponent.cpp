#include "CombatComponent.h"

CombatComponent::CombatComponent()
    : isAttacking(false), attackTimer(0.0f), attackCooldown(0.0f), lastAttackType(0)
{
}

void CombatComponent::Update(float deltaTime)
{
    // Decrement attack cooldown every frame
    if (attackCooldown > 0.0f) {
        attackCooldown -= deltaTime;
        if (attackCooldown < 0.0f) attackCooldown = 0.0f;  // clamp to zero
    }

    // Update attack timer if actively attacking
    if (isAttacking) {
        attackTimer -= deltaTime;
        if (attackTimer <= 0.0f) {
            isAttacking = false;
        }
    }
}

bool CombatComponent::StartAttack(int attackType)
{
    // Can only start attack if cooldown is ready
    if (attackCooldown > 0.0f) {
        return false;
    }

    isAttacking = true;
    attackTimer = ATTACK_DURATION;
    attackCooldown = ATTACK_COOLDOWN;
    lastAttackType = attackType;

    return true;
}
