#include "Game/Player/Player.h"
#include "Game/Player/PlayerFSM/PlayerFSM.h"

#include <iostream>
#include <algorithm>
#include <cmath>

// Change Log:
// - Removed SDL dependencies from Player class. The Player class
//   should not directly interact with SDL since it's purely game logic. 
//   Rendering has been moved to the engine-level Renderer. 

// ============================================================================
// Constructor / Destructor
// ============================================================================
Player::~Player() = default;

Player::Player(float startX, float startY)
    : positionX(startX),
      positionY(startY),
      onGround(false)
{
    fsm = std::make_unique<PlayerFSM>(*this);
}

// ============================================================================
// Update (variable timestep)
// ============================================================================
void Player::Update(float deltaTime)
{
    UpdateInput();
    UpdatePhysics(deltaTime);
}

// ============================================================================
// Input Handling
// ============================================================================
void Player::UpdateInput()
{
    inputHandler.Update();

    // Latch dash inputs (consumed in physics step)
    dashLeftLatched  = dashLeftLatched  || inputHandler.IsDashLeftTriggered();
    dashRightLatched = dashRightLatched || inputHandler.IsDashRightTriggered();

    // Cache continuous inputs
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed = inputHandler.IsJumpPressed();
}

// ============================================================================
// Physics Update (fixed timestep)
// ============================================================================
void Player::UpdatePhysics(float dt)
{
    // ------------------------------------------------------------------------
    // 1. Timers
    // ------------------------------------------------------------------------
    if (onGround)
        coyoteTimer = 0.15f;
    else if (coyoteTimer > 0.0f)
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);

    if (jumpBufferTimer > 0.0f)
        jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);

    if (dashCooldown > 0.0f)
        dashCooldown = std::max(0.0f, dashCooldown - dt);

    if (attackCooldown > 0.0f)
        attackCooldown = std::max(0.0f, attackCooldown - dt);

    if (damageFlashTimer > 0.0f)
        damageFlashTimer = std::max(0.0f, damageFlashTimer - dt);

    if (damageCooldownTimer > 0.0f)
        damageCooldownTimer = std::max(0.0f, damageCooldownTimer - dt);

    // ------------------------------------------------------------------------
    // 2. Dash & Attack Triggers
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

    dashLeftLatched = false;
    dashRightLatched = false;

    // Attack trigger
    if (inputHandler.IsAnyAttackPressed() && attackCooldown <= 0.0f)
    {
        if (inputHandler.IsAttackXPressed()) lastAttackType = 0;
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1;
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2;
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3;

        // Pure math hitbox (no SDL)
        float hitboxX = positionX - width * 0.5f;
        float hitboxY = positionY - height;
        float hitboxW = width;
        float hitboxH = height;

        if (combat.StartAttack(lastAttackType, hitboxX, hitboxY, hitboxW, hitboxH, facingRight))
        {
            fsm->ChangeState(PlayerStateID::Attacking);
        }
    }

    // ------------------------------------------------------------------------
    // 3. Gravity
    // ------------------------------------------------------------------------
    if (!onGround)
    {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // ------------------------------------------------------------------------
    // 4. FSM Behavior
    // ------------------------------------------------------------------------
    fsm->Update(dt);

    // ------------------------------------------------------------------------
    // 5. Apply Movement
    // ------------------------------------------------------------------------
    positionX += velocityX * dt;
    positionY += velocityY * dt;

    // ------------------------------------------------------------------------
    // 6. Update Combat Hitbox
    // ------------------------------------------------------------------------
    float hitboxX = positionX - width * 0.5f;
    float hitboxY = positionY - height;
    combat.Update(dt, hitboxX, hitboxY, width, height, facingRight);
}

// ============================================================================
// Damage Handling
// ============================================================================
void Player::TakeDamage()
{
    if (damageCooldownTimer > 0.0f)
        return;

    damageFlashTimer = DAMAGE_FLASH_DURATION * 1.5f;
    damageCooldownTimer = DAMAGE_COOLDOWN;

    // Knockback
    velocityY += KNOCKBACK_FORCE;
    velocityX += facingRight ? -200.0f : 200.0f;

    std::cout << "[Player] Hit! Health decreased (flash & knockback)\n";
}
