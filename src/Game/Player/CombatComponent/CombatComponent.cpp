#include "Game/Player/CombatComponent/CombatComponent.h"
#include <SDL2/SDL.h>


CombatComponent::CombatComponent()
    : isAttacking(false), attackTimer(0.0f), attackCooldown(0.0f), lastAttackType(0)
{
}

void CombatComponent::Update(float deltaTime, const SDL_Rect& playerRect, bool facingRight)
{
    // Update cooldown
    if (attackCooldown > 0.0f) {
        attackCooldown -= deltaTime;
        if (attackCooldown < 0.0f) attackCooldown = 0.0f;
    }

    // Update active attack timer
    if (isAttacking) {
        attackTimer -= deltaTime;
        if (attackTimer <= 0.0f) {
            isAttacking = false;
            hasHitEnemyThisSwing = false;  // Reset hit flag when attack ends
        }
    }

    // Keep the hitbox positioned with the player and update its lifetime
    hitbox.SetPosition(playerRect, facingRight);
    hitbox.Update(deltaTime);
}

void CombatComponent::Render(SDL_Renderer* renderer) const
{
    // Render hitbox for debugging
    hitbox.Render(renderer);
}

bool CombatComponent::StartAttack(int attackType, const SDL_Rect& playerRect, bool facingRight)
{
    // Can only start if cooldown ready
    if (attackCooldown > 0.0f) {
        return false;
    }

    isAttacking = true;
    attackTimer = ATTACK_DURATION;
    attackCooldown = ATTACK_COOLDOWN;
    lastAttackType = attackType;
    hasHitEnemyThisSwing = false;  // Reset for new swing

    // Position + activate hitbox immediately
    hitbox.SetPosition(playerRect, facingRight);
    hitbox.Activate();

    return true;
}

bool CombatComponent::CheckAndApplyDamageToEnemy(const SDL_Rect& enemyRect)
{
    if (!hitbox.IsActive() || hasHitEnemyThisSwing) {
        return false;
    }

    if (SDL_HasIntersection(&hitbox.GetRect(), &enemyRect)) {
        // Hit detected → apply damage
        // Here you would call enemy.TakeDamage(ATTACK_DAMAGE);
        // For now, just mark as hit and return true
        hasHitEnemyThisSwing = true;
        return true;
    }

    return false;
}
