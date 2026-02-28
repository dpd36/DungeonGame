#include "Player.h"
#include "PlayerFSM.h"
#include <iostream>
#include <algorithm>
#include <cmath>

Player::~Player() = default; 

/**
 * Player Constructor
 * ---------------------------------------------------------
 * Initializes core movement variables and constructs the FSM.
 * The FSM determines the player's behavioral state (Grounded,
 * Jumping, Falling, Dashing, Attacking).
 */
Player::Player(float startX, float startY)
    : positionX(startX),
      positionY(startY),
      onGround(false)
{
    // Create the FSM and start in Grounded state
    fsm = std::make_unique<PlayerFSM>(*this);
}

/**
 * Update
 * ---------------------------------------------------------
 * Called once per frame.
 * - Reads input
 * - Runs physics
 * - Delegates state-specific behavior to the FSM
 */
void Player::Update(float deltaTime)
{
    UpdateInput();
    UpdatePhysics(deltaTime);
}

/**
 * UpdateInput
 * ---------------------------------------------------------
 * Reads all player input once per frame.
 * Dash inputs are latched so the physics loop can consume
 * them safely without missing a frame.
 */
void Player::UpdateInput()
{
    inputHandler.Update();

    // Latch dash inputs
    dashLeftLatched  = dashLeftLatched  || inputHandler.IsDashLeftTriggered();
    dashRightLatched = dashRightLatched || inputHandler.IsDashRightTriggered();

    // Cache movement + jump input
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed = inputHandler.IsJumpPressed();
}

/**
 * UpdatePhysics
 * ---------------------------------------------------------
 * Runs at a fixed timestep (1/60).
 * Handles:
 *   - Gravity
 *   - Jump buffer + coyote time
 *   - Dash cooldown
 *   - Attack cooldown
 *   - Ground detection
 *   - Delegation to FSM for state-specific behavior
 */
void Player::UpdatePhysics(float dt)
{
    // -----------------------------
    // Coyote Time
    // -----------------------------
    if (onGround)
        coyoteTimer = 0.15f;
    else if (coyoteTimer > 0.0f)
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);

    // -----------------------------
    // Jump Buffer
    // -----------------------------
    if (jumpBufferTimer > 0.0f)
        jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);

    // -----------------------------
    // Dash Cooldown
    // -----------------------------
    if (dashCooldown > 0.0f)
        dashCooldown = std::max(0.0f, dashCooldown - dt);

    // -----------------------------
    // Attack Cooldown
    // -----------------------------
    if (attackCooldown > 0.0f)
        attackCooldown = std::max(0.0f, attackCooldown - dt);

    // -----------------------------
    // Dash Trigger
    // -----------------------------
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

    // Clear dash latches after consumption
    dashLeftLatched = false;
    dashRightLatched = false;

    // -----------------------------
    // Attack Trigger
    // -----------------------------
    if (inputHandler.IsAnyAttackPressed() && attackCooldown <= 0.0f)
    {
        if (inputHandler.IsAttackXPressed()) lastAttackType = 0; // Light
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1; // Heavy
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2; // Special
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3; // Special

        // Build a player rect for the combat system to position hitboxes
        SDL_Rect playerRect = {
            static_cast<int>(positionX - width / 2.0f),
            static_cast<int>(positionY - height),
            static_cast<int>(width),
            static_cast<int>(height)
        };

        // Activate combat component's attack hitbox and change state if start succeeded
        if (combat.StartAttack(lastAttackType, playerRect, facingRight)) {
            fsm->ChangeState(PlayerStateID::Attacking);
        }
    }

    // -----------------------------
    // Gravity (FSM may override)
    // -----------------------------
    if (!onGround)
    {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // damage flash countdown
if (damageFlashTimer > 0.0f)
{
    damageFlashTimer -= dt;
    if (damageFlashTimer < 0.0f) damageFlashTimer = 0.0f;
}
    // -----------------------------
    // Delegate to FSM
    // -----------------------------
    fsm->Update(dt);

    // -----------------------------
    // Apply Movement
    // -----------------------------
    positionX += velocityX * dt;
    positionY += velocityY * dt;

    // Update combat component (keep hitbox positioned relative to player)
    SDL_Rect playerRect = {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    combat.Update(dt, playerRect, facingRight);
}

/**
 * Render
 * ---------------------------------------------------------
 * Debug rendering for player and state-specific visuals.
 * Colors:
 *   - Red: Grounded
 *   - Orange: Jumping/Falling
 *   - Cyan: Dashing
 *   - Magenta: Attacking (with attack hitbox)
 */
void Player::Render(SDL_Renderer* renderer) const
{
    // State-based debug coloring
    switch (fsm->GetStateID())
    {
        case PlayerStateID::Jumping:
        case PlayerStateID::Falling:
            SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255); // Orange
            break;

        case PlayerStateID::Dashing:
            SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255); // Cyan
            break;

        case PlayerStateID::Attacking:
            SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255); // Magenta
            break;

        default:
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // Red
            break;
    }

    // Draw player body
    SDL_Rect rect = {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    SDL_RenderFillRect(renderer, &rect);

    // Render combat hitbox for debug (if active)
    combat.Render(renderer);
}

void Player::TakeDamage()
{
    // "Player got hit! Turn purple for a moment."
    damageFlashTimer = DAMAGE_FLASH_DURATION;
}
