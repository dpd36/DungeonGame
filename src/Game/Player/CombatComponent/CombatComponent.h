#ifndef COMBAT_COMPONENT_H
#define COMBAT_COMPONENT_H

#include <SDL2/SDL.h>

#include "Game/Player/AttackHitbox/AttackHitbox.h"


class CombatComponent {
public:
    CombatComponent();
    ~CombatComponent() = default;

    // Update with owner/player rect so the component can position hitboxes
    void Update(float deltaTime, const SDL_Rect& playerRect, bool facingRight);
    void Render(SDL_Renderer* renderer) const;

    // Attack triggers - caller should provide player rect & facing to immediately position the hitbox
    bool StartAttack(int attackType, const SDL_Rect& playerRect, bool facingRight);

    // Check if the active hitbox intersects with an enemy rect and apply damage if so
    bool CheckAndApplyDamageToEnemy(const SDL_Rect& enemyRect);

    // Accessors
    bool IsAttacking() const { return isAttacking; }
    float GetAttackCooldown() const { return attackCooldown; }
    int GetLastAttackType() const { return lastAttackType; }
    float GetAttackTimer() const { return attackTimer; }

    static constexpr float ATTACK_DAMAGE = 25.0f;  // damage per hit

    bool HasHitEnemyThisSwing() const { return hasHitEnemyThisSwing; }
    void ResetHitFlag() { hasHitEnemyThisSwing = false; }

private:
    bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int lastAttackType = 0;  // Track which attack key was pressed (0=X, 1=C, 2=J, 3=K)

    static constexpr float ATTACK_DURATION = 0.15f;   // seconds
    static constexpr float ATTACK_COOLDOWN = 0.3f;    // seconds

    bool hasHitEnemyThisSwing = false;  // prevent multi-hits per swing

    // Hitbox used for active attacks
    AttackHitbox hitbox;
};

#endif // COMBAT_COMPONENT_H
