#pragma once

#include <vector>
#include <memory>
#include <SDL2/SDL_mixer.h>

#include "Game/Systems/Enemy/EnemyHealth.h"
#include "Game/Player/AttackHitbox/AttackHitbox.h"
#include "Game/Systems/Item/Item.h"
#include "Game/Systems/Loot/LootTable.h"

class Player;

/**
 * Enemy.h
 * -------
 * Pure logic enemy entity.
 *
 * Responsibilities:
 *   - AI state (Patrol / Chase / Attack)
 *   - Movement + direction
 *   - Attack timing + hitbox
 *   - Health + death
 *   - Loot generation
 *
 * Rendering is handled by the engine-level Renderer.
 * No SDL types appear in this class. -CD
 */

class Enemy
{
public:
    Enemy(float startX, float groundY);

    // Update enemy logic
    void Update(float dt, Player& player);

    // Rendering removed — handled by Renderer
    // void Render(SDL_Renderer* renderer) const;

    // SDL_Rect removed — use float AABB
    // SDL_Rect GetRect() const;

    // Damage + death
    void TakeDamage(float damage) { health.TakeDamage(damage); }
    bool IsDead() const { return health.IsDead(); }
    void ApplyKnockback(bool fromRight);

    // Loot
    std::vector<std::unique_ptr<Item>> GenerateLoot() const;

    // ------------------------------------------------------------------------
    // Accessors for Renderer + collision
    // ------------------------------------------------------------------------
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetWidth()  const { return width; }
    float GetHeight() const { return height; }


    // Temporary method for Renderer to get world rect
    // remove after game logic has been updated.
    void GetWorldRect(float& x, float& y, float& w, float& h) const {
    x = this->GetX() - width * 0.5f;
    y = GetY() - height;
    w = width;
    h = height;

    }
    AABB GetAABB() const;


private:
    // Position (center-bottom origin)
    float x = 0.0f;
    float y = 0.0f;

    // Size
    float width  = 30.0f;
    float height = 30.0f;

    // Movement
    float velocityX = 0.0f;
    int direction = 1;

    // Patrol bounds
    float patrolMinX = 100.0f;
    float patrolMaxX = 700.0f;

    // Attack timing
    float attackCooldownTimer = 0.0f;
    float attackWindupTimer   = 0.0f;
    float velocityY = 0.0f;
    float groundY = 0.0f;
    bool isKnockedBack = false;

    enum class EnemyState
    {
        Patrol,
        Chase,
        Attack
    };

    EnemyState state = EnemyState::Patrol;

    // Health
    EnemyHealth health{100.0f};

    // Attack hitbox (pure logic)
    AttackHitbox attackHitbox;

    // Loot table
    std::unique_ptr<LootTable> lootTable;

    // Tunables
    static constexpr float PATROL_SPEED    = 90.0f;
    static constexpr float CHASE_SPEED     = 130.0f;
    static constexpr float AGGRO_RANGE     = 220.0f;
    static constexpr float ATTACK_RANGE    = 55.0f;
    static constexpr float ATTACK_COOLDOWN = 1.0f;
    static constexpr float ATTACK_WINDUP   = 0.15f;
    static constexpr float KNOCKBACK_FORCE_X = 220.0f;
    static constexpr float KNOCKBACK_FORCE_Y = -320.0f;
    static constexpr float GRAVITY = 900.0f;

    static Mix_Chunk* s_hitSound;

private:
    float DistanceToPlayer(float playerX) const;

    void UpdatePatrol(float dt);
    void UpdateChase(float dt, float playerX);
    void TryAttack(float dt, float playerX, Player& player);
};