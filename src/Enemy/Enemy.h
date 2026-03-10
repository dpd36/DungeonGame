#ifndef ENEMY_H
#define ENEMY_H

#include <SDL2/SDL.h>
#include "../EnemyHealth/EnemyHealth.h"
#include <vector>
#include <memory>
#include "../Item/Item.h"
#include "../Item/LootTable.h"

// forward declaration (avoids circular include problems)
class Player;

class Enemy {
public:
    Enemy(float startX, float groundY);

    // Update now takes Player& so we can call player.TakeDamage()
    void Update(float dt, Player& player);

    void Render(SDL_Renderer* renderer) const;

    SDL_Rect GetRect() const;
    void TakeDamage(float damage) { health.TakeDamage(damage); }
    bool IsDead() const { return health.IsDead(); }

    std::vector<std::unique_ptr<Item>> GenerateLoot() const;

private:
    float x = 0.0f;
    float y = 0.0f;

    float width  = 30.0f;
    float height = 30.0f;

    float velocityX = 0.0f;
    int direction = 1; // 1 = right, -1 = left

    float patrolMinX = 100.0f;
    float patrolMaxX = 700.0f;

    float attackCooldownTimer = 0.0f; // counts down to 0
    float attackWindupTimer   = 0.0f; // short flash while attacking

    enum class EnemyState {
        Patrol,
        Chase,
        Attack
    };

    EnemyState state = EnemyState::Patrol;

    EnemyHealth health{100.0f};

    std::unique_ptr<LootTable> lootTable;

    static constexpr float PATROL_SPEED    = 90.0f;
    static constexpr float CHASE_SPEED     = 130.0f;
    static constexpr float AGGRO_RANGE     = 220.0f;
    static constexpr float ATTACK_RANGE    = 55.0f;
    static constexpr float ATTACK_COOLDOWN = 1.0f;
    static constexpr float ATTACK_WINDUP   = 0.15f;

private:
    float DistanceToPlayer(float playerX) const;

    void UpdatePatrol(float dt);
    void UpdateChase(float dt, float playerX);
    void TryAttack(float dt, float playerX, Player& player);
};

#endif // ENEMY_H