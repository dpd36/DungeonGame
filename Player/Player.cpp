#include "Player.h"
#include <iostream>  // for state logging (temporary)

Player::Player(float startX, float startY)
    : positionX(startX), positionY(startY), onGround(false)
{
    // Initial state
    currentState = onGround ? PlayerState::Grounded : PlayerState::Falling;
    OnEnterState(currentState);
}

void Player::Update(float deltaTime)
{
    const Uint8* keys = SDL_GetKeyboardState(NULL);

    HandleDashInput(keys, deltaTime);

    if (!onGround) {
        velocityY += GRAVITY * deltaTime;
        if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    }

    // Update timers (shared across states)
    if (onGround) {
        coyoteTimer = 0.15f;
    } else if (coyoteTimer > 0.0f) {
        coyoteTimer -= deltaTime;
    }
    if (jumpBufferTimer > 0.0f) {
        jumpBufferTimer -= deltaTime;
    }

    // Detect leaving ground (jump or walk off edge)
    if (wasOnGround && !onGround) {
        ChangeState(PlayerState::Jumping);  // or Falling if velocityY > 0, but Jumping is fine start
    }

    // Remember current ground state for next frame
    wasOnGround = onGround;

    // Delegate to current state
    switch (currentState) {
        case PlayerState::Grounded: UpdateGrounded(deltaTime); break;
        case PlayerState::Jumping:  UpdateJumping(deltaTime);  break;
        case PlayerState::Falling:  UpdateFalling(deltaTime);  break;
        case PlayerState::Dashing:  UpdateDashing(deltaTime);  break;
    }

    // Apply position update (common to all states)
    positionX += velocityX * deltaTime;
    positionY += velocityY * deltaTime;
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
        case PlayerState::Grounded: return "Grounded";
        case PlayerState::Jumping:  return "Jumping";
        case PlayerState::Falling:  return "Falling";
        case PlayerState::Dashing:  return "Dashing";
        default:                    return "Unknown";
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
    }
}

void Player::OnExitState(PlayerState state)
{
    // Nothing yet — good place for cleanup later
}

// ── State-specific updates ──

void Player::UpdateGrounded(float deltaTime)
{
    const Uint8* keys = SDL_GetKeyboardState(NULL);
    
    // // Dashing Functionality
    // if (isDashing) {
    //     dashTimer -= deltaTime;
    //     if (dashTimer <= 0.0f) {
    //         isDashing = false;
    //         velocityX = facingRight ? DASH_DISTANCE : -DASH_DISTANCE;
    //     }
    // }

    bool leftPressed  = keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A];
    bool rightPressed = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];

    Uint32 currentTime = SDL_GetTicks();

    if (dashCooldown > 0.0f) {
        dashCooldown -= deltaTime;
    }

    if (leftPressed && !prevLeftPressed) {
        if (currentTime - lastLeftTap < DOUBLE_TAP_TIME && dashCooldown <= 0.0f) {
            // Trigger dash
            // isDashing = true;
            // dashTimer = DASH_DURATION;
            // dashCooldown = DASH_COOLDOWN;
            // velocityX = -DASH_SPEED;
            // facingRight = false;
            dashDirection = -1;
            ChangeState(PlayerState::Dashing);
            return;
        }
        lastLeftTap = currentTime;
    }

    if (rightPressed && !prevRightPressed) {
        if (currentTime - lastRightTap < DOUBLE_TAP_TIME && dashCooldown <= 0.0f) {
            // Trigger dash
            // isDashing = true;
            // dashTimer = DASH_DURATION;
            // dashCooldown = DASH_COOLDOWN;
            // velocityX = DASH_SPEED;
            // facingRight = true;
            dashDirection = 1;
            ChangeState(PlayerState::Dashing);
            return;
        }
        lastRightTap = currentTime;
    }
    prevRightPressed = rightPressed;
    prevLeftPressed = leftPressed;

    // if (isDashing) {
    //     // During dash, ignore normal movement input
    //     positionX += velocityX * deltaTime;
    //     positionY += velocityY * deltaTime;
    //     return;

    //     if (!onGround) {
    //         velocityY += GRAVITY * deltaTime;
    //         if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    //     }
    //     return;
    // }

    float moveInput = 0.0f;
    if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) moveInput -= 1.0f;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) moveInput += 1.0f;

    // Hold-to-Sprint Timer Logic

    if (moveInput != 0.0f)
    {
        moveHoldTimer += deltaTime;
        // "While we keep holding the button, a timer counts up."
    }
    else
    {
        moveHoldTimer = 0.0f;
        // "If we stop holding the button, the timer resets."
    }

    // Sprint activates after holding long enough
    bool sprint = (moveHoldTimer >= SPRINT_DELAY);
    // "If we held the button for 1.5 seconds, we run faster."

    
     // If sprinting, max speed becomes bigger (like switching from jogging to sprinting)
    float maxSpeed = sprint ? (MAX_RUN_SPEED * SPRINT_MULTIPLIER) : MAX_RUN_SPEED;
    float targetSpeed = moveInput * maxSpeed; // target speed depends on whether sprint is on



    if (moveInput != 0.0f)
    {
        facingRight = (moveInput > 0);
        //velocityX = moveInput * MAX_RUN_SPEED;
    // Difference between where we are and where we want to be
    float speedDiff = targetSpeed - velocityX;

    // Maximum change this frame
    float accelAmount = ACCELERATION * deltaTime; // how much speed can change THIS frame
    

    // Move velocity toward target smoothly
    if (speedDiff > accelAmount)
        speedDiff = accelAmount;
    else if (speedDiff < -accelAmount)
        speedDiff = -accelAmount;

    velocityX += speedDiff;

    
    // "We don't teleport to full speed.
    // We slowly push the speed closer to the goal."

    }
    else
    {
    // No input → apply friction to slow down
    float frictionAmount = FRICTION * deltaTime;  // how much speed can reduce THIS frame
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
    // Jump input
    bool jumpHeld = keys[SDL_SCANCODE_SPACE];
    bool jumpPressed = (jumpHeld && !prevJumpHeld);

    bool oldOnGround = onGround;
    jump.Update(deltaTime, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    // If jump was just consumed (velocityY became negative and we were grounded)
    if (oldOnGround && !onGround && velocityY < 0.0f) {
        ChangeState(PlayerState::Jumping);
    }

    // Gravity only when not grounded
    if (!onGround)
    {
        ChangeState(velocityY < 0.0f ? PlayerState::Jumping : PlayerState::Falling);
    }
}

void Player::UpdateJumping(float deltaTime)
{
    const Uint8* keys = SDL_GetKeyboardState(NULL);
    float moveInput = 0.0f;
    if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) moveInput -= 1.0f;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) moveInput += 1.0f;

    velocityX += moveInput * MAX_RUN_SPEED * 0.6f * deltaTime;  // ~60% air control
    if (std::abs(velocityX) > MAX_RUN_SPEED) {
        velocityX = (velocityX > 0 ? 1.0f : -1.0f) * MAX_RUN_SPEED;
    }

    // Jump controller for variable cut + buffers
    bool jumpHeld   = keys[SDL_SCANCODE_SPACE];
    bool jumpPressed = (jumpHeld && !prevJumpHeld);

    jump.Update(deltaTime, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    // When upward velocity turns downward → switch to Falling
    if (velocityY >= 0.0f) {
        ChangeState(PlayerState::Falling);
    }

    
    if (onGround)
    {
        ChangeState(PlayerState::Grounded);
    } 
}

void Player::UpdateFalling(float deltaTime)
{
    // Same as Jumping for now (gravity + air control)
    UpdateJumping(deltaTime);

    // When landing → switch to Grounded
    if (onGround) {
        ChangeState(PlayerState::Grounded);
    }
    
}

void Player::UpdateDashing(float deltaTime)
{
    dashTimer -= deltaTime;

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

    if (!onGround) {
        velocityY += GRAVITY * deltaTime;
        if (velocityY > MAX_FALL_SPEED) { velocityY = MAX_FALL_SPEED; }
    }
}

void Player::HandleDashInput(const Uint8* keys, float deltaTime)
{
    if (dashCooldown > 0.0f) {
        dashCooldown -= deltaTime;
        return;  // can't dash yet
    }

    bool leftPressed  = keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A];
    bool rightPressed = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];

    Uint32 currentTime = SDL_GetTicks();

    // Left double-tap
    if (leftPressed && !prevLeftPressed) {
        if (currentTime - lastLeftTap < DOUBLE_TAP_TIME) {
            dashDirection = -1;
            ChangeState(PlayerState::Dashing);
            dashCooldown = DASH_COOLDOWN;
            return;
        }
        lastLeftTap = currentTime;
    }

    // Right double-tap
    if (rightPressed && !prevRightPressed) {
        if (currentTime - lastRightTap < DOUBLE_TAP_TIME) {
            dashDirection = 1;
            ChangeState(PlayerState::Dashing);
            dashCooldown = DASH_COOLDOWN;
            return;
        }
        lastRightTap = currentTime;
    }

    prevLeftPressed  = leftPressed;
    prevRightPressed = rightPressed;
}

void Player::Render(SDL_Renderer* renderer) const
{
    // Simple color tint based on state (placeholder animation)
    if (currentState == PlayerState::Jumping || currentState == PlayerState::Falling) {
        SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255);  // orange in air
    } else if (currentState == PlayerState::Dashing) {
        SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);  // cyan when dashing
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