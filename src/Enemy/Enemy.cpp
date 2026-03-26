#include "Enemy.h"
#include "../Player/Player.h"
#include "../Item/LootTable.h"
#include <cmath>
#include <iostream>

Mix_Chunk* Enemy::s_hitSound = nullptr;

Enemy::Enemy(float startX, float groundY)
    : x(startX), y(groundY), groundY(groundY)
{
    lootTable = std::make_unique<BasicEnemyLootTable>();
    if (!s_hitSound) {
        s_hitSound = Mix_LoadWAV("../../Assets/Audio/EnemyKnockBackSE.wav");
        if (!s_hitSound) {
            std::cerr << "Mix_LoadWAV failed: " << Mix_GetError() << "\n";
        }
    }
    std::cout << "[Enemy] Spawned at (" << x << ", " << y << ")" << std::endl;
}

Enemy::~Enemy()
{
    // shared sound is freed in Game::Shutdown() to avoid double-free and bad frame.
}

float Enemy::DistanceToPlayer(float playerX) const
{
    return std::abs(playerX - x);
}

void Enemy::Update(float dt, Player& player)
{
    float playerX = player.GetX();

    if (attackCooldownTimer > 0.0f) attackCooldownTimer -= dt;
    if (attackWindupTimer   > 0.0f) attackWindupTimer   -= dt;

    SDL_Rect enemyRect = GetRect();
    attackHitbox.SetPosition(enemyRect, direction > 0);  // face same direction as movement
    attackHitbox.Update(dt);

    // Make player take damage (future player death)
    if (attackHitbox.IsActive()) {
        SDL_Rect playerRect = player.GetPlayerRect();
        if (SDL_HasIntersection(&attackHitbox.GetRect(), &playerRect)) {
            player.TakeDamage();
        }
    }

    float dist = DistanceToPlayer(playerX);

    if (dist <= ATTACK_RANGE && player.IsOnGround()) {
        state = EnemyState::Attack;
    } else if (dist <= AGGRO_RANGE) {
        state = EnemyState::Chase;
    } else {
        state = EnemyState::Patrol;
    }
    if (!isKnockedBack)
    {
        switch (state) {
            case EnemyState::Patrol:  UpdatePatrol(dt); break;
            case EnemyState::Chase:   UpdateChase(dt, playerX); break;
            case EnemyState::Attack:  TryAttack(dt, playerX, player); break;
        }
    }
    if (isKnockedBack)
    {
        velocity.y += GRAVITY * dt;
        x += velocity.x * dt;
        y += velocity.y * dt;

        if (y >= groundY)
        {
            y = groundY;
            velocity = {0.0f, 0.0f};
            isKnockedBack = false;
        }
    }
    else
    {
        x += velocityX * dt;
    }

    if (x < patrolMinX) x = patrolMinX;
    if (x > patrolMaxX) x = patrolMaxX;
    if (hitFlashTimer > 0.0f) hitFlashTimer -= dt;
}

void Enemy::UpdatePatrol(float /*dt*/)
{
    velocityX = direction * PATROL_SPEED;
    if (x <= patrolMinX) direction = 1;
    if (x >= patrolMaxX) direction = -1;
}

void Enemy::UpdateChase(float /*dt*/, float playerX)
{
    direction = (playerX > x) ? 1 : -1;
    velocityX = direction * CHASE_SPEED;
}

void Enemy::TryAttack(float /*dt*/, float /*playerX*/, Player& player)
{
    velocityX = 0.0f;

    if (attackCooldownTimer <= 0.0f)
    {
        attackCooldownTimer = ATTACK_COOLDOWN;
        attackWindupTimer   = ATTACK_WINDUP;

        std::cout << "[Enemy] Attack!\n";

        SDL_Rect enemyRect = GetRect();
        attackHitbox.SetPosition(enemyRect, direction > 0);
        attackHitbox.Activate();

        player.TakeDamage();
    }
}

void Enemy::Render(SDL_Renderer* renderer) const
{
    if (IsDead()) return;

    if (hitFlashTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // red hit flash
    } else if(attackWindupTimer > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255); // purple attacking
    } else if (state == EnemyState::Chase) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255); // yellow chasing
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);   // blue patrol
    }

    SDL_Rect bodyRect = {
        static_cast<int>(x - width / 2.0f),
        static_cast<int>(y - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    SDL_RenderFillRect(renderer, &bodyRect);

    attackHitbox.Render(renderer);
}

void Enemy::ApplyKnockback(bool fromRight)
{
    if (s_hitSound) {
        if (Mix_PlayChannel(-1, s_hitSound, 0) == -1) {
            std::cerr << "Mix_PlayChannel failed: " << Mix_GetError() << "\n";
        }
    } else {
        std::cerr << "Enemy hitSound is nullptr!\n";
    }
    
    if (fromRight)
        velocity.x = -KNOCKBACK_FORCE_X;
    else
        velocity.x = KNOCKBACK_FORCE_X;
    velocity.y = KNOCKBACK_FORCE_Y;
    isKnockedBack = true;
    hitFlashTimer = HIT_FLASH_DURATION;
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