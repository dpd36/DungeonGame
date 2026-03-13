#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include <iostream>
#include <algorithm>
#include <cmath>


Player::~Player() = default;

Player::Player(float startX, float startY)
    : positionX(startX),
      positionY(startY),
      onGround(false)
{
    fsm = std::make_unique<PlayerFSM>(*this);
}

// ────────────────────────────────────────────────
// High-level update: delegates to input + physics
// ────────────────────────────────────────────────
void Player::Update(float deltaTime)
{
    UpdateInput();
    UpdatePhysics(deltaTime);
}

// ────────────────────────────────────────────────
// Input: read once per frame, cache + latch
// ────────────────────────────────────────────────
void Player::UpdateInput()
{
    inputHandler.Update();

    // Latch dash inputs (consume in physics step)
    dashLeftLatched  = dashLeftLatched  || inputHandler.IsDashLeftTriggered();
    dashRightLatched = dashRightLatched || inputHandler.IsDashRightTriggered();

    // Cache continuous inputs
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed = inputHandler.IsJumpPressed();
}

// ────────────────────────────────────────────────
// Physics: fixed timestep responsibilities only
// - timers, triggers, gravity, FSM, movement
// ────────────────────────────────────────────────
void Player::UpdatePhysics(float dt)
{
    // 1. Timers
    if (onGround) {
        coyoteTimer = 0.15f;
    } else if (coyoteTimer > 0.0f) {
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);
    }

    if (jumpBufferTimer > 0.0f) {
        jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);
    }

    if (dashCooldown > 0.0f) {
        dashCooldown = std::max(0.0f, dashCooldown - dt);
    }

    if (attackCooldown > 0.0f) {
        attackCooldown = std::max(0.0f, attackCooldown - dt);
    }

    if (damageFlashTimer > 0.0f) {
        damageFlashTimer -= dt;
        if (damageFlashTimer < 0.0f) damageFlashTimer = 0.0f;
    }

    if (damageCooldownTimer > 0.0f) {
        damageCooldownTimer -= dt;
        if (damageCooldownTimer < 0.0f) damageCooldownTimer = 0.0f;
    }

    // 2. Triggers (dash & attack)
    if (dashCooldown <= 0.0f)
    {
        if (dashLeftLatched) {
            dashDirection = -1;
            fsm->ChangeState(PlayerStateID::Dashing);
        }
        else if (dashRightLatched) {
            dashDirection = 1;
            fsm->ChangeState(PlayerStateID::Dashing);
        }
    }

    dashLeftLatched = false;
    dashRightLatched = false;

    if (inputHandler.IsAnyAttackPressed() && attackCooldown <= 0.0f)
    {
        if (inputHandler.IsAttackXPressed()) lastAttackType = 0;
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1;
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2;
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3;

        SDL_Rect playerRect = GetPlayerRect();

        if (combat.StartAttack(lastAttackType, playerRect, facingRight)) {
            fsm->ChangeState(PlayerStateID::Attacking);
        }
    }

    // 3. Gravity (unless FSM overrides)
    if (!onGround) {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // 4. Delegate behavior to FSM
    fsm->Update(dt);

    // 5. Apply movement
    positionX += velocityX * dt;
    positionY += velocityY * dt;

    // 6. Update combat hitbox position
    combat.Update(dt, GetPlayerRect(), facingRight);
}

// Helper to avoid duplicating rect creation
SDL_Rect Player::GetPlayerRect() const
{
    return {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
}

void Player::Render(SDL_Renderer* renderer) const
{
    Uint8 r = 255, g = 255, b = 255;

    if (damageFlashTimer > 0.0f) {
        // Brief bright white-yellow flash when hit
        r = 255;
        g = 220;
        b = 100;
    } else {
        // Normal state colors
        switch (fsm->GetStateID())
        {
            case PlayerStateID::Jumping:
            case PlayerStateID::Falling:
                r = 255; g = 165; b = 0;   // orange
                break;

            case PlayerStateID::Dashing:
                r = 0; g = 255; b = 255;   // cyan
                break;

            case PlayerStateID::Attacking:
                r = 255; g = 0; b = 255;   // magenta
                break;

            default:
                r = 255; g = 0; b = 0;     // red
                break;
        }
    }

    SDL_SetRenderDrawColor(renderer, r, g, b, 255);

    SDL_Rect rect = GetPlayerRect();
    SDL_RenderFillRect(renderer, &rect);

    // Combat hitbox
    combat.Render(renderer);
}

void Player::TakeDamage()
{
    if (damageCooldownTimer > 0.0f) {
        return; // still in cooldown → ignore hit
    }

    // Apply damage reaction
    damageFlashTimer = DAMAGE_FLASH_DURATION * 1.5f;   // longer flash for visibility
    damageCooldownTimer = DAMAGE_COOLDOWN;

    // Brief knockback (direction depends on facing or enemy position later)
    // For now: simple upward + away from attack direction
    velocityY += KNOCKBACK_FORCE;           // upward push
    velocityX += facingRight ? -200.0f : 200.0f;  // away from facing

    std::cout << "[Player] Hit! Health decreased (flash & knockback)\n";
}