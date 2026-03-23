#ifndef ENEMY_H
#define ENEMY_H

#include <SDL2/SDL.h>
#include "../EnemyHealth/EnemyHealth.h"
#include "../Player/AttackHitbox/AttackHitbox.h"
#include <vector>
#include <memory>
#include "../Item/Item.h"
#include "../Item/LootTable.h"
#include <SDL2/SDL_mixer.h>

class Player;

class Enemy {
public:
    Enemy(float startX, float groundY);
    ~Enemy();
    Enemy(Enemy&&) = default;
    Enemy& operator=(Enemy&&) = default;
    void Update(float dt, Player& player);

    static Mix_Chunk* s_hitSound;
    void Render(SDL_Renderer* renderer) const;
    void ApplyKnockback(bool fromRight);
    float GetX() const { return x; }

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
    int direction = 1;

    float patrolMinX = 100.0f;
    float patrolMaxX = 700.0f;

    float attackCooldownTimer = 0.0f;
    float attackWindupTimer   = 0.0f;

    float groundY = 0.0f;
    float hitFlashTimer = 0.0f;
    bool isKnockedBack = false;
    SDL_FPoint velocity = {0.0f, 0.0f};

    enum class EnemyState {
        Patrol,
        Chase,
        Attack
    };

    EnemyState state = EnemyState::Patrol;

    EnemyHealth health{100.0f};

    AttackHitbox attackHitbox;

    std::unique_ptr<LootTable> lootTable;

    static constexpr float PATROL_SPEED    = 90.0f;
    static constexpr float CHASE_SPEED     = 130.0f;
    static constexpr float AGGRO_RANGE     = 220.0f;
    static constexpr float ATTACK_RANGE    = 55.0f;
    static constexpr float ATTACK_COOLDOWN = 1.0f;
    static constexpr float ATTACK_WINDUP   = 0.15f;
<<<<<<< HEAD
=======
    static constexpr float KNOCKBACK_FORCE_X  = 200.0f;
    static constexpr float KNOCKBACK_FORCE_Y  = -350.0f;
    static constexpr float GRAVITY            = 800.0f;
    static constexpr float HIT_FLASH_DURATION = 0.1f;
>>>>>>> bc07710 (SCRUM-22: add knockback hit sound effect to Enemy)

private:
    float DistanceToPlayer(float playerX) const;

    void UpdatePatrol(float dt);
    void UpdateChase(float dt, float playerX);
    void TryAttack(float dt, float playerX, Player& player);
};

#endif // ENEMY_H