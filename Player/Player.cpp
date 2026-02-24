#include "Player.h"
#include <iostream>  // for state logging (temporary)
#include <cmath>     // for std::abs

Player::Player(float startX, float startY)
    : positionX(startX), positionY(startY), onGround(false)
{
    // Initial state
    currentState = onGround ? PlayerState::Grounded : PlayerState::Falling;
    OnEnterState(currentState);
}

void Player::Update(float dt, const InputSnapshot& in, Uint32 nowMs)
{
    cachedInput = in;
    cachedNowMs = nowMs;

    // Ensure the physics step uses grounded movement code when we say we're grounded
    if (onGround) {
        currentState = PlayerState::Grounded;
    }

    UpdatePhysics(dt);
}

void Player::UpdateInput()
{
    // "We read controls one time each frame."

    inputHandler.Update();

    // Latch dash triggers so they only happen once per frame
    // (Physics might run multiple times in one frame)
    dashLeftLatched  = dashLeftLatched  || inputHandler.IsDashLeftTriggered();
    dashRightLatched = dashRightLatched || inputHandler.IsDashRightTriggered();
    
    cachedInput.left        = inputHandler.IsMoveLeftDown();
    cachedInput.right       = inputHandler.IsMoveRightDown();
    cachedInput.jumpHeld    = inputHandler.IsJumpDown();
    cachedInput.jumpPressed = inputHandler.IsJumpPressed();
}

// Update physics in FIXED steps (dt = 1/60)

void Player::UpdatePhysics(float dt)
{
    //cachedInput = in; 
    //cachedNowMs = nowMs;

    

    if (!onGround) {
        velocityY += GRAVITY * dt;
        if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    }

    if (onGround) {
        coyoteTimer = 0.15f;
    } else if (coyoteTimer > 0.0f) {
        coyoteTimer -= dt;
        if (coyoteTimer < 0.0f) coyoteTimer = 0.0f;
    }

    if (jumpBufferTimer > 0.0f) {
        jumpBufferTimer -= dt;
        if (jumpBufferTimer < 0.0f) jumpBufferTimer = 0.0f;
    }

    // Dash cooldown counts down to 0
    if (dashCooldown > 0.0f) {
        dashCooldown -= dt;
        if (dashCooldown < 0.0f) dashCooldown = 0.0f;
    }

    // Decrement attack cooldown every frame
    if (attackCooldown > 0.0f) {
        attackCooldown -= dt;
        if (attackCooldown < 0.0f) attackCooldown = 0.0f;  // clamp to zero
    }

    // Detect leaving ground (jump or walk off edge)
    // Detect leaving ground
    if (wasOnGround && !onGround) {
        ChangeState(PlayerState::Jumping);
    }

    wasOnGround = onGround;

    // Dash trigger (latched from UpdateInput)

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

    // Attack check — interrupts most states (can attack from any state)
    if (currentState != PlayerState::Attacking && inputHandler.IsAnyAttackPressed() && attackCooldown <= 0.0f) {
        if (inputHandler.IsAttackXPressed()) lastAttackType = 0;
        else if (inputHandler.IsAttackCPressed()) lastAttackType = 1;
        else if (inputHandler.IsAttackJPressed()) lastAttackType = 2;
        else if (inputHandler.IsAttackKPressed()) lastAttackType = 3;
        ChangeState(PlayerState::Attacking);
    }

    // Delegate to current state
    // Once consumed, clear latches so one press = one dash
    dashLeftLatched = false;
    dashRightLatched = false;


    // Gravity (core physics)
    // "Gravity pulls you down a little bit every physics step."
    if (!onGround && currentState != PlayerState::Dashing)
    {
        velocityY += GRAVITY * dt;
        if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    }

    // State machine physics behavior

    switch (currentState) {
        case PlayerState::Grounded: UpdateGrounded(dt); break;
        case PlayerState::Jumping:  UpdateJumping(dt);  break;
        case PlayerState::Falling:  UpdateFalling(dt);  break;
        case PlayerState::Dashing:  UpdateDashing(dt);  break;
        case PlayerState::Attacking: UpdateAttacking(dt); break;
    }

    // Apply movement (position update)

    // "Position changes by speed × time."
    positionX += velocityX * dt;
    positionY += velocityY * dt;
}

void Player::ChangeState(PlayerState newState)
{
    if (newState == currentState) return;

    OnExitState(currentState);
    currentState = newState;
    OnEnterState(currentState);

    // Temporary debug log — remove or comment out later
    std::cout << "Player state changed to: " << GetCurrentStateName() << std::endl;
}

std::string Player::GetCurrentStateName() const
{
    switch (currentState) {
        case PlayerState::Grounded:     return "Grounded";
        case PlayerState::Jumping:      return "Jumping";
        case PlayerState::Falling:      return "Falling";
        case PlayerState::Dashing:      return "Dashing";
        case PlayerState::Attacking:    return "Attacking";
        default:                        return "Unknown";
    }
}

void Player::OnEnterState(PlayerState state)
{
    switch (state) {
        case PlayerState::Grounded:
            // Reset any fall velocity on landing
            velocityY = 0.0f;
            break;
        case PlayerState::Jumping:
            // Already set velocityY in jump trigger
            break;
        case PlayerState::Falling:
            // Nothing special yet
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
            isAttacking = true;
            attackTimer = ATTACK_DURATION;
            attackCooldown = ATTACK_COOLDOWN;
            velocityX = 0.0f;  // Stop moving while attacking
            break;
    }
}

void Player::OnExitState(PlayerState state)
{
    // Nothing yet — good place for cleanup later
}

// ── State-specific updates ──

void Player::UpdateGrounded(float dt)
{
    // Movement using InputHandler (WASD + arrows)
    float MoveInput = (cachedInput.left ? -1.0f : 0.0) + (cachedInput.right ? 1.0f : 0.0);

    // Hold-to-Sprint Timer Logic
    if (MoveInput != 0.0f)
    {
        moveHoldTimer += dt;
    }
    else
    {
        moveHoldTimer = 0.0f;
    }

    bool sprint = (moveHoldTimer >= SPRINT_DELAY);
    float maxSpeed = sprint ? (MAX_RUN_SPEED * SPRINT_MULTIPLIER) : MAX_RUN_SPEED;
    float targetSpeed = MoveInput * maxSpeed;

    // Smooth acceleration / deceleration
    if (MoveInput != 0.0f)
    {
        facingRight = (MoveInput > 0);

        float speedDiff = targetSpeed - velocityX;
        float accelAmount = ACCELERATION * dt;

        if (speedDiff > accelAmount) speedDiff = accelAmount;
        else if (speedDiff < -accelAmount) speedDiff = -accelAmount;

        velocityX += speedDiff;
    }
    else
    {
        float frictionAmount = FRICTION * dt;
        if (velocityX > 0.0f)
        {
            velocityX -= frictionAmount;
            if (velocityX < 0.0f) velocityX = 0.0f;
        }
        else if (velocityX < 0.0f)
        {
            velocityX += frictionAmount;
            if (velocityX > 0.0f) velocityX = 0.0f;
        }
    }

    // Jump input using InputHandler
    bool jumpHeld   = cachedInput.jumpHeld;
    bool jumpPressed = cachedInput.jumpPressed;

    bool oldOnGround = onGround;
    jump.Update(dt, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    // Jump state transition
    if (oldOnGround && !onGround && velocityY < 0.0f) {
        ChangeState(PlayerState::Jumping);
    }

    // If we leave ground without jumping (walk off edge)
    if (!onGround) {
        ChangeState(velocityY < 0.0f ? PlayerState::Jumping : PlayerState::Falling);
    }
}

void Player::UpdateJumping(float dt)
{
    // Air control
    float moveInput = (cachedInput.left ? -1.0f : 0.0f) + (cachedInput.right ? 1.0f : 0.0f);

    velocityX += moveInput * MAX_RUN_SPEED * 0.6f * dt;  // ~60% air control
    if (std::abs(velocityX) > MAX_RUN_SPEED) {
        velocityX = (velocityX > 0 ? 1.0f : -1.0f) * MAX_RUN_SPEED;
    }

    // Jump controller for variable cut + buffers
    bool jumpHeld   = cachedInput.jumpHeld;
    bool jumpPressed = cachedInput.jumpPressed;

    jump.Update(dt, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    // When upward velocity turns downward → switch to Falling
    if (velocityY >= 0.0f) {
        ChangeState(PlayerState::Falling);
    }

    // Emergency landing check
    if (onGround) {
        ChangeState(PlayerState::Grounded);
    }
}

void Player::UpdateFalling(float dt)
{
    // Reuse Jumping logic (air control + jump controller)
    UpdateJumping(dt);

    // When landing → switch to Grounded
    if (onGround) {
        ChangeState(PlayerState::Grounded);
    }
}

void Player::UpdateDashing(float dt)
{
    dashTimer -= dt;

    if (dashTimer <= 0.0f)
    {
        isDashing = false;
        velocityX = 0.0f;

        if (onGround) {
            ChangeState(PlayerState::Grounded);
        } else {
            ChangeState(PlayerState::Falling);
        }
        return;
    }

    velocityX = dashDirection * DASH_SPEED;

   /* if (!onGround) {
        velocityY += GRAVITY * dt;
        if (velocityY > MAX_FALL_SPEED) { velocityY = MAX_FALL_SPEED; }
    } */
}

void Player::UpdateAttacking(float deltaTime)
{
    attackTimer -= deltaTime;

    if (attackTimer <= 0.0f)
    {
        isAttacking = false;
        velocityX = 0.0f;

        // Transition back to ground or falling
        if (onGround) {
            ChangeState(PlayerState::Grounded);
        } else {
            ChangeState(PlayerState::Falling);
        }
        return;
    }

    // Apply gravity while attacking if airborne
    if (!onGround) {
        velocityY += GRAVITY * deltaTime;
        if (velocityY > MAX_FALL_SPEED) { velocityY = MAX_FALL_SPEED; }
    }
}

void Player::Render(SDL_Renderer* renderer) const
{
    // Simple color tint based on state (placeholder animation)
    if (currentState == PlayerState::Jumping || currentState == PlayerState::Falling) {
        SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255);  // orange in air
    } else if (currentState == PlayerState::Dashing) {
        SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);  // cyan when dashing
        SDL_Rect trail = {static_cast<int>(positionX - width), static_cast<int>(positionY - height), static_cast<int>(width*1.5f), static_cast<int>(height)};
        SDL_RenderFillRect(renderer, &trail);
    } else if (currentState == PlayerState::Attacking) {
        SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);  // magenta when attacking
        // Draw attack range indicator based on facing direction
        SDL_Rect attackRange = {
            static_cast<int>(positionX + (facingRight ? width/2 : -width/2 - ATTACK_RANGE)), 
            static_cast<int>(positionY - height/2), 
            static_cast<int>(ATTACK_RANGE), 
            static_cast<int>(height)
        };
        SDL_RenderFillRect(renderer, &attackRange);
    } else {
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);    // red grounded
    }

    SDL_Rect rect = {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    SDL_RenderFillRect(renderer, &rect);
}