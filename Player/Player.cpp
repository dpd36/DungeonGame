#include "Player.h"

Player::Player(float startX, float startY)
    : positionX(startX), positionY(startY), onGround(false)
{
}

void Player::Update(float deltaTime)
{
    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // Horizontal movement
    float moveInput = 0.0f;
    if (keys[SDL_SCANCODE_LEFT]  || keys[SDL_SCANCODE_A]) moveInput -= 1.0f;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) moveInput += 1.0f;
    
    // If sprinting, max speed becomes bigger (like switching from jogging to sprinting)
     float targetSpeed = moveInput * MAX_RUN_SPEED; // target speed depends on whether sprint is on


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
    if (keys[SDL_SCANCODE_SPACE] && onGround)
    {
        velocityY = JUMP_FORCE;
        onGround = false;
    }

    // Gravity only when not grounded
    if (!onGround)
    {
        velocityY += GRAVITY * deltaTime;
        if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    }

    // Apply movement
    positionX += velocityX * deltaTime;
    positionY += velocityY * deltaTime;

    // Coyote timer (placeholder)
    if (onGround)
    {
        coyoteTimer = 0.15f;
    }
    else if (coyoteTimer > 0.0f)
    {
        coyoteTimer -= deltaTime;
    }

    if (jumpBufferTimer > 0.0f)
    {
        jumpBufferTimer -= deltaTime;
    }
}

void Player::Render(SDL_Renderer* renderer) const
{
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_Rect rect = {
        static_cast<int>(positionX - width / 2.0f),
        static_cast<int>(positionY - height),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    SDL_RenderFillRect(renderer, &rect);
}