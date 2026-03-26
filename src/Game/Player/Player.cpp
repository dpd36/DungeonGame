#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"

#include <algorithm>
#include <cmath>
#include <iostream>

// ============================================================================
// Constructor / Destructor
// ============================================================================
Player::~Player() = default;

Player::Player(float startX, float startY, float spriteW, float spriteH)
    : positionX(startX),
      positionY(startY),
      width(spriteW),
      height(spriteH),
      onGround(false)
{
    fsm = std::make_unique<PlayerFSM>(*this);
}

// ============================================================================
// Update (variable timestep)
// ----------------------------------------------------------------------------
// Handles input + variable‑timestep logic. Physics is handled separately in
// FixedUpdate via GameControlLoop.
// ============================================================================
void Player::Update(float deltaTime)
{
    UpdateInput();
    UpdatePhysics(deltaTime);
}

// ============================================================================
// Input Handling
// ----------------------------------------------------------------------------
// Reads input state and latches one‑frame triggers for dash and jump buffering.
// ============================================================================
void Player::UpdateInput()
{
    inputHandler.Update();

    // Latch dash inputs (consumed in physics step)
    dashLeftLatched  |= inputHandler.IsDashLeftTriggered();
    dashRightLatched |= inputHandler.IsDashRightTriggered();

    // Cache continuous inputs
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed |= inputHandler.IsJumpPressed();
}

// ============================================================================
// Physics Update (fixed timestep)
// ----------------------------------------------------------------------------
// Applies gravity, timers, FSM behavior, and movement. Collision resolution
// happens in GameControlLoop::FixedUpdate after this step.
// ============================================================================
void Player::UpdatePhysics(float dt)
{


    // ------------------------------------------------------------------------
    // Gravity
    // ------------------------------------------------------------------------
    if (!onGround)
    {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // ------------------------------------------------------------------------
    // Timers
    // ------------------------------------------------------------------------
    if (onGround)
        coyoteTimer = 0.15f;
    else
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);

    jumpBufferTimer      = std::max(0.0f, jumpBufferTimer - dt);
    dashCooldown         = std::max(0.0f, dashCooldown - dt);
    attackCooldown       = std::max(0.0f, attackCooldown - dt);
    damageFlashTimer     = std::max(0.0f, damageFlashTimer - dt);
    damageCooldownTimer  = std::max(0.0f, damageCooldownTimer - dt);

    // ------------------------------------------------------------------------
    // Dash & Attack Triggers
    // ------------------------------------------------------------------------
    if (dashCooldown <= 0.0f)
    {
        if (dashLeftLatched)
        {
            dashDirection = -1;
            fsm->ChangeState(PlayerStateID::Dashing);
        }
        else if (dashRightLatched)
        {
            dashDirection = 1;
            fsm->ChangeState(PlayerStateID::Dashing);
        }
    }

    dashLeftLatched  = false;
    dashRightLatched = false;

    // Attack trigger
    if (inputHandler.IsAnyAttackPressed() && attackCooldown <= 0.0f)
    {
        if      (inputHandler.IsAttackXPressed()) lastAttackType = 0;
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1;
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2;
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3;

        AABB hitbox = GetAABB();

        if (combat.StartAttack(lastAttackType,
                               hitbox.x, hitbox.y,
                               hitbox.w, hitbox.h,
                               facingRight))
        {
            fsm->ChangeState(PlayerStateID::Attacking);
        }
    }

    // ------------------------------------------------------------------------
    // FSM Behavior
    // ------------------------------------------------------------------------
    fsm->Update(dt);

    // Consume edge-triggered jump press after fixed-step logic has used it.
    cachedInput.jumpPressed = false;

    // ------------------------------------------------------------------------
    // Apply Movement
    // ------------------------------------------------------------------------
    positionX += velocityX * dt;
    positionY += velocityY * dt;

    // ------------------------------------------------------------------------
    // 6. Update Combat Hitbox
    // ------------------------------------------------------------------------
    AABB box = GetAABB();
    combat.Update(dt, box.x, box.y, box.w, box.h, facingRight);
}

// ============================================================================
// Damage Handling
// ============================================================================
void Player::TakeDamage()
{
    if (damageCooldownTimer > 0.0f)
        return;

    damageFlashTimer     = DAMAGE_FLASH_DURATION * 1.5f;
    damageCooldownTimer  = DAMAGE_COOLDOWN;

    // Knockback
    velocityY += KNOCKBACK_FORCE;
    velocityX += facingRight ? -200.0f : 200.0f;

    std::cout << "[Player] Hit! Health decreased (flash & knockback)\n";
}
