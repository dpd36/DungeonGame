#include "Enemy.h"
#include "../Player/Player.h"
#include "../Item/LootTable.h"
#include <cmath>
#include <iostream>

Enemy::Enemy(float startX, float groundY)
{
    x = startX;
    y = groundY;
    lootTable = std::make_unique<BasicEnemyLootTable>();
    
    std::cout << "[Enemy] Spawned at (" << x << ", " << y << ")" << std::endl;
}

float Enemy::DistanceToPlayer(float playerX) const
{
    return std::abs(playerX - x);
}

void Enemy::Update(float dt, Player& player)
{
    // "We read the player's position from the Player object."
    float playerX = player.GetX();

    // Cooldown timer counts down
    if (attackCooldownTimer > 0.0f) {
        attackCooldownTimer -= dt;
        if (attackCooldownTimer < 0.0f) attackCooldownTimer = 0.0f;
    }

    // Windup timer counts down (visual flash)
    if (attackWindupTimer > 0.0f) {
        attackWindupTimer -= dt;
        if (attackWindupTimer < 0.0f) attackWindupTimer = 0.0f;
    }

    float dist = DistanceToPlayer(playerX);

    // Decide state based on distance
    if (dist <= ATTACK_RANGE && player.IsOnGround() ) {
        state = EnemyState::Attack;
    }
    else if (dist <= AGGRO_RANGE) {
        state = EnemyState::Chase;
    }
    else {
        state = EnemyState::Patrol;
    }

    // Run the chosen behavior
    switch (state)
    {
        case EnemyState::Patrol:
            UpdatePatrol(dt);
            break;

        case EnemyState::Chase:
            UpdateChase(dt, playerX);
            break;

        case EnemyState::Attack:
            TryAttack(dt, playerX, player);
            break;
    }

    // Apply movement
    x += velocityX * dt;

    // Keep enemy inside patrol area
    if (x < patrolMinX) x = patrolMinX;
    if (x > patrolMaxX) x = patrolMaxX;
}

void Enemy::UpdatePatrol(float /*dt*/)
{
    // Kid: "Enemy walks back and forth."
    velocityX = direction * PATROL_SPEED;

    if (x <= patrolMinX) direction = 1;
    if (x >= patrolMaxX) direction = -1;
}

void Enemy::UpdateChase(float /*dt*/, float playerX)
{
    // Kid: "Enemy moves toward the player."
    direction = (playerX > x) ? 1 : -1;
    velocityX = direction * CHASE_SPEED;
}

void Enemy::TryAttack(float /*dt*/, float /*playerX*/, Player& player)
{
    // Kid: "Enemy stops to swing."
    velocityX = 0.0f;

    // Attack only if cooldown is ready
    if (attackCooldownTimer <= 0.0f)
    {
        attackCooldownTimer = ATTACK_COOLDOWN;
        attackWindupTimer = ATTACK_WINDUP;

        std::cout << "[Enemy] Attack!\n";

        // NEW: make player flash purple (you must have Player::TakeDamage())
        player.TakeDamage();
    }
}

void Enemy::Render(SDL_Renderer* renderer) const
{
    // Colors for quick testing
    if (attackWindupTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255); // purple attacking
    }
    else if (state == EnemyState::Chase) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255); // yellow chasing
    }
    else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);   // blue patrol
    }

    SDL_Rect rect = {
        static_cast<int>(x - width / 2.0f),
        static_cast<int>(y - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };

    SDL_RenderFillRect(renderer, &rect);
}

SDL_Rect Enemy::GetRect() const
{
    return {
        static_cast<int>(x - width / 2.0f),
        static_cast<int>(y - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
}
std::vector<std::unique_ptr<Item>> Enemy::GenerateLoot() const
{
    if (!lootTable) {
        std::cerr << "[Enemy] Warning: No loot table!" << std::endl;
        return {};  // Return empty vector
    }
    
    std::cout << "[Enemy] Generating loot at (" << x << ", " << y << ")" << std::endl;
    return lootTable->GenerateLoot(x, y);
}