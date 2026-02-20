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

    if (moveInput != 0.0f)
    {
        facingRight = (moveInput > 0);
        velocityX = moveInput * MAX_RUN_SPEED;
    }
    else
    {
        velocityX = 0.0f;
    }

    // Jump input
    bool jumpHeld = keys[SDL_SCANCODE_SPACE];
    bool jumpPressed = (jumpHeld && !prevJumpHeld);

    jump.Update(deltaTime, onGround, jumpPressed, jumpHeld, JUMP_FORCE, velocityY);
    prevJumpHeld = jumpHeld;

    // Gravity only when not grounded
    if (!onGround)
    {
        velocityY += GRAVITY * deltaTime;
        if (velocityY > MAX_FALL_SPEED) velocityY = MAX_FALL_SPEED;
    }

    // Apply movement
    positionX += velocityX * deltaTime;
    positionY += velocityY * deltaTime;

    /* // Coyote timer (placeholder)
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
    */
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