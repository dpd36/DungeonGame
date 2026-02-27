#include "Enemy.h"
#include "Player/Player.h"   // NEW: needed because we use Player methods
#include <cmath>             // std::abs
#include <iostream>

Enemy::Enemy(float startX, float groundY)
{
    x = startX;
    y = groundY;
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