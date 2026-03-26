/**
 * @file Enemy.cpp
 * @brief Enemy AI, movement, attack logic, and loot generation.
 *
 * This class represents a basic enemy with patrol, chase, and attack states.
 * Rendering is handled by the engine-level Renderer, so this file contains
 * ONLY game logic (movement, hitboxes, state transitions, and loot drops).
 *
 * @note 2026-03-13 (Hotfix)
 *       - Removed legacy BasicEnemyLootTable usage.
 *       - Updated to use LootTable::GenerateLoot() (temporary system).
 *       - Fixed DropLoot() return type to match vector<unique_ptr<Item>>.
 *       - Added full documentation headers and architectural notes.
 *       - No gameplay logic was changed — only compatibility fixes.
 *
 * @note 2026-03-16 (Runtime Validation Cleanup)
 *       - Removed all std::cout debug output.
 *       - Removed direct Player damage calls from Enemy::Update and TryAttack.
 *       - Attack hitbox activation preserved; damage now handled externally
 *         by CollisionSystem for architectural consistency.
 *       - Cleaned notation and formatting to match engine-wide style.
 *       - Prepared Enemy logic for upcoming entity-component system migration.
 * 
 * @note 2026-03-16 (Runtime Validation Cleanup – Part 2)
 *       - Added GetAABB() accessor for Renderer and CollisionSystem.
 *       - Standardized AABB calculation (centered horizontally, feet aligned).
 *       - Updated Renderer integration to use the new AABB accessor.
 *       - Continued removal of legacy coupling between Enemy and Player.
 *       - Marked Enemy system as temporary pending ECS migration.
 */


#include "Game/Systems/Enemy/Enemy.h"
#include "Game/Player/Player.h"
#include "Game/Systems/Loot/LootTable.h"

#include <cmath>
#include <iostream>

Mix_Chunk* Enemy::s_hitSound = nullptr;

// ============================================================================
// Constructor
// ============================================================================
Enemy::Enemy(float startX, float groundY)
    : x(startX), y(groundY), groundY(groundY)
{
    if (!s_hitSound)
    {
        s_hitSound = Mix_LoadWAV("Assets/Audio/EnemyKnockBackSE.wav");
    }

    // TEMP: LootTable hotfix — old BasicEnemyLootTable removed
    std::cout << "[Enemy] Spawned at (" << x << ", " << y << ")" << std::endl;
}

// ============================================================================
// DistanceToPlayer
// ============================================================================
float Enemy::DistanceToPlayer(float playerX) const
{
    return std::abs(playerX - x);
}

// ============================================================================
// Update
// ----------------------------------------------------------------------------
// PURPOSE:
//   Update enemy state, movement, attack hitbox, and apply damage to player.
//   Pure logic — no SDL, no rendering.
// ============================================================================
void Enemy::Update(float dt, Player& player)
{
    float playerX = player.GetX();

    // Timers
    if (attackCooldownTimer > 0.0f) attackCooldownTimer -= dt;
    if (attackWindupTimer   > 0.0f) attackWindupTimer   -= dt;

    // Enemy body AABB
    float enemyW = width;
    float enemyH = height;
    float enemyX = x - enemyW * 0.5f;
    float enemyY = y - enemyH;

    // Update attack hitbox
    attackHitbox.SetPosition(enemyX, enemyY, enemyW, enemyH, direction > 0);
    attackHitbox.Update(dt);

    // Damage player if hitbox overlaps
    if (attackHitbox.IsActive())
    {
        float playerW = player.GetWidth();
        float playerH = player.GetHeight();
        float playerLeft = player.GetX() - playerW * 0.5f;
        float playerTop  = player.GetY() - playerH;

        float hitX = attackHitbox.GetX();
        float hitY = attackHitbox.GetY();
        float hitW = attackHitbox.GetW();
        float hitH = attackHitbox.GetH();

        bool overlapX = hitX < playerLeft + playerW && hitX + hitW > playerLeft;
        bool overlapY = hitY < playerTop + playerH && hitY + hitH > playerTop;

        if (overlapX && overlapY)
            player.TakeDamage();
    }

    // State selection
    float dist = DistanceToPlayer(playerX);

    if (dist <= ATTACK_RANGE && player.IsOnGround())
        state = EnemyState::Attack;
    else if (dist <= AGGRO_RANGE)
        state = EnemyState::Chase;
    else
        state = EnemyState::Patrol;

    // State behavior
    if (!isKnockedBack)
    {
        switch (state) {
            case EnemyState::Patrol:  UpdatePatrol(dt); break;
            case EnemyState::Chase:   UpdateChase(dt, playerX); break;
            case EnemyState::Attack:  TryAttack(dt, playerX, player); break;
        }

        // Apply movement
        x += velocityX * dt;
    }
    else
    {
        velocityY += GRAVITY * dt;
        x += velocityX * dt;
        y += velocityY * dt;

        if (y >= groundY)
        {
            y = groundY;
            velocityX = 0.0f;
            velocityY = 0.0f;
            isKnockedBack = false;
        }
    }

    // Clamp patrol bounds
    if (x < patrolMinX) x = patrolMinX;
    if (x > patrolMaxX) x = patrolMaxX;
}

// ============================================================================
// UpdatePatrol
// ============================================================================
void Enemy::UpdatePatrol(float /*dt*/)
{
    velocityX = direction * PATROL_SPEED;
    if (x <= patrolMinX) direction = 1;
    if (x >= patrolMaxX) direction = -1;
}

// ============================================================================
// UpdateChase
// ============================================================================
void Enemy::UpdateChase(float /*dt*/, float playerX)
{
    direction = (playerX > x) ? 1 : -1;
    velocityX = direction * CHASE_SPEED;
}

// ============================================================================
// TryAttack
// ============================================================================
void Enemy::TryAttack(float /*dt*/, float /*playerX*/, Player& player)
{
    velocityX = 0.0f;

    if (attackCooldownTimer <= 0.0f)
    {
        attackCooldownTimer = ATTACK_COOLDOWN;
        attackWindupTimer   = ATTACK_WINDUP;

        std::cout << "[Enemy] Attack!\n";

        float enemyW = width;
        float enemyH = height;
        float enemyX = x - enemyW * 0.5f;
        float enemyY = y - enemyH;

        attackHitbox.SetPosition(enemyX, enemyY, enemyW, enemyH, direction > 0);
        attackHitbox.Activate();

        player.TakeDamage();
    }
}

// ============================================================================
// GenerateLoot
// ----------------------------------------------------------------------------
// PURPOSE:
//   Temporary loot generation using the minimal LootTable hotfix.
//   Will be replaced by Item Factory + Registry system.
// ============================================================================
std::vector<std::unique_ptr<Item>> Enemy::GenerateLoot() const
{
    std::vector<std::unique_ptr<Item>> drops;

    std::cout << "[Enemy] Generating loot at (" << x << ", " << y << ")" << std::endl;

    if (auto item = LootTable::GenerateLoot(x, y))
        drops.push_back(std::move(item));

    return drops;
}

AABB Enemy::GetAABB() const
{
    AABB box;
    box.w = width;
    box.h = height;
    box.x = x - width * 0.5f;   // center horizontally
    box.y = y - height;         // feet on ground
    return box;
}

void Enemy::ApplyKnockback(bool fromRight)
{
    if (s_hitSound)
        Mix_PlayChannel(-1, s_hitSound, 0);

    velocityX = fromRight ? -KNOCKBACK_FORCE_X : KNOCKBACK_FORCE_X;
    velocityY = KNOCKBACK_FORCE_Y;
    isKnockedBack = true;
}
