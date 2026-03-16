#include "Game/Systems/Enemy/EnemyHealth.h"


EnemyHealth::EnemyHealth(float maxHealth)
    : maxHealth(maxHealth), currentHealth(maxHealth)
{
}

void EnemyHealth::TakeDamage(float damage)
{
    if (damage <= 0.0f || IsDead()) return;

    currentHealth -= damage;
    if (currentHealth < 0.0f) currentHealth = 0.0f;

    // Optional debug log
    // std::cout << "Enemy took " << damage << " damage. Health: " << currentHealth << "/" << maxHealth << std::endl;
}
