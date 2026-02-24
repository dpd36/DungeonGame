#ifndef COMBAT_COMPONENT_H
#define COMBAT_COMPONENT_H

#include <SDL2/SDL.h>

class CombatComponent {
public:
    CombatComponent();
    ~CombatComponent() = default;

    void Update(float deltaTime);

    // Attack triggers
    bool StartAttack(int attackType);

    // Accessors
    bool IsAttacking() const { return isAttacking; }
    float GetAttackCooldown() const { return attackCooldown; }
    int GetLastAttackType() const { return lastAttackType; }
    float GetAttackTimer() const { return attackTimer; }

private:
    bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int lastAttackType = 0;  // Track which attack key was pressed (0=X, 1=C, 2=J, 3=K)

    static constexpr float ATTACK_DURATION = 0.15f;   // seconds
    static constexpr float ATTACK_COOLDOWN = 0.3f;    // seconds
    static constexpr float ATTACK_RANGE = 50.0f;      // pixels from player center
};

#endif // COMBAT_COMPONENT_H
