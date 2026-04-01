#include "Game/Player/CombatComponent/CombatComponent.h"
#include <iostream>

/**
 * CombatComponent.cpp
 * -------------------
 * Implementation of the player's combat mechanics.
 *
 * The CombatComponent class manages the player's attack state, including
 * timing, hitbox management, and damage application. It interacts with the
 * AttackHitbox class to create temporary hitboxes during attacks and checks
 * for collisions with enemies.
 *
 * This component is a core part of the player's combat system and will be
 * expanded with additional attack types, combos, and interactions in future
 * SCRUM tasks.
 */

// Moved the SDL renderer parameter to the Render function since 
// CombatComponent should not handle rendering directly.-CD

// ============================================================================
// Constructor
// ============================================================================
CombatComponent::CombatComponent()
    : isAttacking(false),
      attackTimer(0.0f),
      attackCooldown(0.0f),
      lastAttackType(0),
      hasHitEnemyThisSwing(false)
{
}

// ============================================================================
// Update
// ----------------------------------------------------------------------------
// PURPOSE:
//   Update attack timers and reposition the hitbox relative to the player.
//   No SDL, no rendering — pure logic.
// ============================================================================
void CombatComponent::Update(
    float deltaTime,
    float playerX, float playerY,
    float playerW, float playerH,
    bool facingRight)
{
    // Cooldown timer
    if (attackCooldown > 0.0f)
    {
        attackCooldown -= deltaTime;
        if (attackCooldown < 0.0f) attackCooldown = 0.0f;
    }

    //Combo window timer
    if(comboTimer > 0.0f)
    {
        comboTimer -= deltaTime;
        if (comboTimer <= 0.0f)
        {
            comboTimer = 0.0f;
            comboStep = 0;
        }
    }

    // Active attack timer
    if (isAttacking)
    {
        attackTimer -= deltaTime;
        if (attackTimer <= 0.0f)
        {
            isAttacking = false;
            hasHitEnemyThisSwing = false;
        }
    }

    // Update hitbox position (pure math)
    hitbox.SetPosition(playerX, playerY, playerW, playerH, facingRight);

    // Update hitbox lifetime
    hitbox.Update(deltaTime);
}

// ============================================================================
// StartAttack
// ----------------------------------------------------------------------------
// PURPOSE:
//   Begin a new attack if cooldown allows. Activates hitbox immediately.
// ============================================================================
bool CombatComponent::StartAttack(
    int attackType,
    float playerX, float playerY,
    float playerW, float playerH,
    bool facingRight)
{
    if (attackCooldown > 0.0f)
        return false;

    if(comboTimer > 0.0f)
    {
        comboStep++;
        if (comboStep > 2)
        comboStep = 0;
    }
    else
    {
        comboStep = 0;
    }
    std::cout << "[Combat] Combo step: " << comboStep + 1 << " / 3\n";
    comboTimer = COMBO_WINDOW;
    isAttacking = true;
    attackTimer = ATTACK_DURATION;
    attackCooldown = ATTACK_COOLDOWN;
    lastAttackType = attackType;
    hasHitEnemyThisSwing = false;

    // Position + activate hitbox
    hitbox.SetPosition(playerX, playerY, playerW, playerH, facingRight);
    hitbox.Activate();

    return true;
}

// ============================================================================
// CheckAndApplyDamageToEnemy
// ----------------------------------------------------------------------------
// PURPOSE:
//   Check if the active hitbox overlaps an enemy hitbox.
//   Uses pure AABB math — no SDL.
// ============================================================================
bool CombatComponent::CheckAndApplyDamageToEnemy(
    float enemyX, float enemyY,
    float enemyW, float enemyH)
{
    if (!hitbox.IsActive() || hasHitEnemyThisSwing)
        return false;

    // AABB collision
    // Added the getters to access the hitbox's position and size for the collision check.-CD
    bool overlapX =
        hitbox.GetX() < enemyX + enemyW &&
        hitbox.GetX() + hitbox.GetW() > enemyX;

    bool overlapY =
        hitbox.GetY() < enemyY + enemyH &&
        hitbox.GetY() + hitbox.GetH() > enemyY;

    if (overlapX && overlapY)
    {
        hasHitEnemyThisSwing = true;
        return true; // Enemy takes damage
    }

    return false;
}