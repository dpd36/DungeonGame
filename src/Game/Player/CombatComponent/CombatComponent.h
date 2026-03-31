#pragma once

#include "Game/Player/AttackHitbox/AttackHitbox.h"

/**
 * CombatComponent.h
 * -----------------
 * Handles player combat logic:
 *   - attack hitbox creation
 *   - damage values
 *   - attack timing / cooldowns
 *
 * Lives in: Game/Player/CombatComponent
 * Used by: Player, PlayerFSM
 *
 * NOTE:
 *   Rendering and SDL dependencies have been removed. This component is now
 *   pure game logic. The engine-level Renderer may draw hitboxes for debugging.
 */

class CombatComponent
{
public:
    CombatComponent();
    ~CombatComponent() = default;

    // ------------------------------------------------------------------------
    // Update
    // PURPOSE:
    //   Update attack timers and reposition the hitbox relative to the player.
    //   All parameters are pure floats (no SDL).
    // ------------------------------------------------------------------------
    void Update(
        float deltaTime,
        float playerX, float playerY,
        float playerW, float playerH,
        bool facingRight
    );

    // ------------------------------------------------------------------------
    // StartAttack
    // PURPOSE:
    //   Begin a new attack if cooldown allows. Hitbox is positioned immediately.
    // ------------------------------------------------------------------------
    bool StartAttack(
        int attackType,
        float playerX, float playerY,
        float playerW, float playerH,
        bool facingRight
    );

    // ------------------------------------------------------------------------
    // CheckAndApplyDamageToEnemy
    // PURPOSE:
    //   Check if the active hitbox overlaps an enemy hitbox.
    //   Uses pure AABB math (no SDL).
    // ------------------------------------------------------------------------
    bool CheckAndApplyDamageToEnemy(
        float enemyX, float enemyY,
        float enemyW, float enemyH
    );

    // Accessors
    bool IsAttacking() const { return isAttacking; }
    float GetAttackCooldown() const { return attackCooldown; }
    int GetLastAttackType() const { return lastAttackType; }
    float GetAttackTimer() const { return attackTimer; }
    int GetComboStep() const { return comboStep; }
    
    static constexpr float ATTACK_DAMAGE = 25.0f;

    bool HasHitEnemyThisSwing() const { return hasHitEnemyThisSwing; }
    void ResetHitFlag() { hasHitEnemyThisSwing = false; }

private:

int comboStep = 0;
float comboTimer = 0.0f;
static constexpr float COMBO_WINDOW = 0.5f;
bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int lastAttackType = 0;

    static constexpr float ATTACK_DURATION = 0.15f;
    static constexpr float ATTACK_COOLDOWN = 0.3f;

    bool hasHitEnemyThisSwing = false;

    // Pure logic hitbox (no SDL)
    AttackHitbox hitbox;
};
