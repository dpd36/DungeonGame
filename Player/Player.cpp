#include "Player.h"
#include <iostream>
#include <cmath>
#include <algorithm>


/*
===========================================================
 PLAYER CLASS — FULLY DOCUMENTED VERSION
-----------------------------------------------------------
 This file handles:
   • Player input (via InputHandler)
   • Physics updates (gravity, movement, dash, jump)
   • Finite State Machine (FSM)
   • Attack logic (timers, cooldowns, direction)
   • Placeholder animation + hitbox rendering
   • Settings-ready combat behavior
===========================================================
*/

Player::Player(float startX, float startY)
    : positionX(startX), positionY(startY), onGround(false), combat()
{
    // Initial state depends on whether the player starts on ground
    currentState = onGround ? PlayerState::Grounded : PlayerState::Falling;
    OnEnterState(currentState);
}

/*
===========================================================
 UPDATE — Called once per frame
-----------------------------------------------------------
 Delegates:
   • UpdateInput() — read controls once per frame
   • UpdatePhysics() — physics + FSM in fixed timestep
===========================================================
*/
void Player::Update(float deltaTime)
{
    UpdateInput();
    UpdatePhysics(deltaTime);
}

/*
===========================================================
 INPUT — Read controls once per frame
-----------------------------------------------------------
 Latches dash inputs so physics loop can consume them safely.
===========================================================
*/
void Player::UpdateInput()
{
    inputHandler.Update();

    dashLeftLatched  = dashLeftLatched  || inputHandler.IsDashLeftTriggered();
    dashRightLatched = dashRightLatched || inputHandler.IsDashRightTriggered();
    
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed = inputHandler.IsJumpPressed();
}

/*
===========================================================
 PHYSICS — Runs in fixed timestep (1/60)
-----------------------------------------------------------
 Handles:
   • Gravity
   • Dash cooldown
   • Attack cooldown
   • Jump buffers + coyote time
   • FSM transitions
===========================================================
*/
void Player::UpdatePhysics(float dt)
{
    // --- Coyote Time ---
    if (onGround) {
        coyoteTimer = 0.15f;
    } else if (coyoteTimer > 0.0f) {
        coyoteTimer = std::max(0.0f, coyoteTimer - dt);
    }

    // --- Jump Buffer ---
    if (jumpBufferTimer > 0.0f) {
        jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);
    }

    // --- Dash Cooldown ---
    if (dashCooldown > 0.0f) {
        dashCooldown = std::max(0.0f, dashCooldown - dt);
    }

    // --- Attack Cooldown ---
    if (attackCooldown > 0.0f) {
        attackCooldown = std::max(0.0f, attackCooldown - dt);
    }

    // --- Leaving Ground Detection ---
    if (wasOnGround && !onGround) {
        ChangeState(PlayerState::Jumping);
    }

    wasOnGround = onGround;

    // --- Dash Trigger ---
    if (currentState != PlayerState::Dashing && dashCooldown <= 0.0f)
    {
        if (dashLeftLatched) {
            dashDirection = -1;
            ChangeState(PlayerState::Dashing);
        }
        else if (dashRightLatched) {
            dashDirection = 1;
            ChangeState(PlayerState::Dashing);
        }
    }

    // --- Attack Trigger ---
    if (currentState != PlayerState::Attacking &&
        inputHandler.IsAnyAttackPressed() &&
        attackCooldown <= 0.0f)
    {
        // Determine which attack key was pressed
        if (inputHandler.IsAttackXPressed()) lastAttackType = 0; // LIGHT
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1; // HEAVY
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2; // SPECIAL
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3; // SPECIAL

        ChangeState(PlayerState::Attacking);
    }

    // Clear dash latches after consumption
    dashLeftLatched = false;
    dashRightLatched = false;

    // --- Gravity (except during dash) ---
    if (!onGround && currentState != PlayerState::Dashing)
    {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // --- FSM Update ---
    switch (currentState) {
        case PlayerState::Grounded:  UpdateGrounded(dt);  break;
        case PlayerState::Jumping:   UpdateJumping(dt);   break;
        case PlayerState::Falling:   UpdateFalling(dt);   break;
        case PlayerState::Dashing:   UpdateDashing(dt);   break;
        case PlayerState::Attacking: UpdateAttacking(dt); break;
    }

    // --- Apply Movement ---
    positionX += velocityX * dt;
    positionY += velocityY * dt;
}

/*
===========================================================
 STATE TRANSITION SYSTEM
===========================================================
*/
void Player::ChangeState(PlayerState newState)
{
    if (newState == currentState) return;

    OnExitState(currentState);
    currentState = newState;
    OnEnterState(currentState);

    std::cout << "Player state changed to: " << GetCurrentStateName() << std::endl;
}

std::string Player::GetCurrentStateName() const
{
    switch (currentState) {
        case PlayerState::Grounded:  return "Grounded";
        case PlayerState::Jumping:   return "Jumping";
        case PlayerState::Falling:   return "Falling";
        case PlayerState::Dashing:   return "Dashing";
        case PlayerState::Attacking: return "Attacking";
        default:                     return "Unknown";
    }
}

/*
===========================================================
 ON ENTER STATE — Initialize state-specific variables
===========================================================
*/
void Player::OnEnterState(PlayerState state)
{
    switch (state)
    {
        case PlayerState::Grounded:
            velocityY = 0.0f;
            break;

        case PlayerState::Jumping:
            break;

        case PlayerState::Falling:
            break;

        case PlayerState::Dashing:
            isDashing = true;
            dashTimer = DASH_DURATION;
            dashCooldown = DASH_COOLDOWN;
            facingRight = (dashDirection > 0);
            velocityX = dashDirection * DASH_SPEED;
            velocityY = 0.0f;
            break;

        case PlayerState::Attacking:
        {
            isAttacking = true;
            attackTimer = ATTACK_DURATION;
            attackCooldown = ATTACK_COOLDOWN;

            /*
            ===========================================================
             MOVEMENT LOCK LOGIC — Option A + Settings Support
            -----------------------------------------------------------
             • Light attack (X)  → movement allowed
             • Heavy/Special     → movement locked
             • Can be overridden by settings menu later
            ===========================================================
            */

            // Default setting (can be changed in future settings menu)
            lockMovementDuringAttack = DEFAULT_LOCK_MOVEMENT_DURING_ATTACK;

            // Per-attack-type override (Option A)
            bool isLightAttack = (lastAttackType == 0);
            if (isLightAttack)
                lockMovementDuringAttack = false;
            else
                lockMovementDuringAttack = true;

            // Apply movement lock immediately
            if (lockMovementDuringAttack)
                velocityX = 0.0f;

            break;
        }
    }
}

void Player::OnExitState(PlayerState state)
{
    // Future cleanup (e.g., disable hitboxes)
}

/*
===========================================================
 STATE UPDATES
===========================================================
*/

void Player::UpdateGrounded(float dt)
{
    float moveInput = 0.0f;
    if (inputHandler.IsMoveLeftDown())  moveInput -= 1.0f;
    if (inputHandler.IsMoveRightDown()) moveInput += 1.0f;

    // Sprint timer
    if (moveInput != 0.0f)
        moveHoldTimer += dt;
    else
        moveHoldTimer = 0.0f;

    bool sprint = (moveHoldTimer >= SPRINT_DELAY);
    float maxSpeed = sprint ? (MAX_RUN_SPEED * SPRINT_MULTIPLIER) : MAX_RUN_SPEED;
    float targetSpeed = MoveInput * maxSpeed;

    // Acceleration / friction
    if (moveInput != 0.0f)
    {
        facingRight = (moveInput > 0);
        float speedDiff = targetSpeed - velocityX;
        float accelAmount = ACCELERATION * dt;

        speedDiff = std::clamp(speedDiff, -accelAmount, accelAmount);
        velocityX += speedDiff;
    }
    else
    {
        float frictionAmount = FRICTION * dt;
        if (velocityX > 0.0f)
            velocityX = std::max(0.0f, velocityX - frictionAmount);
        else
            velocityX = std::min(0.0f, velocityX + frictionAmount);
    }

    // Jump logic
    bool jumpHeld = inputHandler.IsJumpDown();
    bool jumpPressed = inputHandler.IsJumpPressed();

    bool oldOnGround = onGround;
    jump.Update(dt, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    if (oldOnGround && !onGround && velocityY < 0.0f)
        ChangeState(PlayerState::Jumping);

    if (!onGround)
        ChangeState(velocityY < 0.0f ? PlayerState::Jumping : PlayerState::Falling);
}

void Player::UpdateJumping(float dt)
{
    float moveInput = 0.0f;
    if (inputHandler.IsMoveLeftDown())  moveInput -= 1.0f;
    if (inputHandler.IsMoveRightDown()) moveInput += 1.0f;

    velocityX += moveInput * MAX_RUN_SPEED * 0.6f * dt;
    velocityX = std::clamp(velocityX, -MAX_RUN_SPEED, MAX_RUN_SPEED);

    bool jumpHeld = inputHandler.IsJumpDown();
    bool jumpPressed = inputHandler.IsJumpPressed();

    jump.Update(dt, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    if (velocityY >= 0.0f)
        ChangeState(PlayerState::Falling);

    if (onGround)
        ChangeState(PlayerState::Grounded);
}

void Player::UpdateFalling(float dt)
{
    UpdateJumping(dt);

    if (onGround)
        ChangeState(PlayerState::Grounded);
}

void Player::UpdateDashing(float dt)
{
    dashTimer -= dt;

    if (dashTimer <= 0.0f)
    {
        isDashing = false;
        velocityX = 0.0f;

        ChangeState(onGround ? PlayerState::Grounded : PlayerState::Falling);
        return;
    }

    velocityX = dashDirection * DASH_SPEED;
}

/*
===========================================================
 ATTACKING STATE — Core Combat Behavior
-----------------------------------------------------------
 Handles:
   • Attack timer
   • Movement lock (settings + per-attack-type)
   • Gravity while airborne
   • Future hitbox logic
===========================================================
*/
void Player::UpdateAttacking(float dt)
{
    attackTimer -= dt;

    // Movement lock (settings + per-attack-type)
    if (lockMovementDuringAttack)
        velocityX = 0.0f;

    // Gravity while attacking
    if (!onGround)
    {
        velocityY += GRAVITY * dt;
        velocityY = std::min(velocityY, MAX_FALL_SPEED);
    }

    // Attack ends
    if (attackTimer <= 0.0f)
    {
        velocityX = 0.0f;

        ChangeState(onGround ? PlayerState::Grounded : PlayerState::Falling);
        return;
    }
}

/*
===========================================================
 RENDER — Placeholder Animation + Debug Hitbox
===========================================================
*/
void Player::Render(SDL_Renderer* renderer) const
{
    // Color based on state
    if (currentState == PlayerState::Jumping || currentState == PlayerState::Falling)
    {
        SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255); // orange
    }
    else if (currentState == PlayerState::Dashing)
    {
        SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255); // cyan
        SDL_Rect trail = {
            static_cast<int>(positionX - width),
            static_cast<int>(positionY - height),
            static_cast<int>(width * 1.5f),
            static_cast<int>(height)
        };
        SDL_RenderFillRect(renderer, &trail);
    }
    else if (currentState == PlayerState::Attacking)
    {
        SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255); // magenta

        // Attack hitbox visualization
        SDL_Rect attackRange = {
            static_cast<int>(positionX + (facingRight ? width/2 : -width/2 - ATTACK_RANGE)),
            static_cast<int>(positionY - height/2),
            static_cast<int>(ATTACK_RANGE),
            static_cast<int>(height)
        };
        SDL_RenderFillRect(renderer, &attackRange);
    }
    else
    {
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // red grounded
    }

    // Player body
    SDL_Rect rect = {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    SDL_RenderFillRect(renderer, &rect);
}