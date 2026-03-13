#ifndef ENEMY_HEALTH_H
#define ENEMY_HEALTH_H

#include <SDL2/SDL.h>

class EnemyHealth {
public:
    EnemyHealth(float maxHealth = 100.0f);

    void TakeDamage(float damage);
    bool IsDead() const { return currentHealth <= 0.0f; }
    float GetCurrentHealth() const { return currentHealth; }
    float GetMaxHealth() const { return maxHealth; }

private:
    float maxHealth;
    float currentHealth;
};

#endif // ENEMY_HEALTH_H