#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include "JumpController.h"

class Player {
public:
    Player(float startX, float startY);
    ~Player() = default;

    void Update(float deltaTime);
    void Render(SDL_Renderer* renderer) const;

    // Accessors needed for main.cpp collision check
    float GetX() const { return positionX; }
    float GetY() const { return positionY; }
    void  SetY(float y) { positionY = y; }  // for snapping to ground
    // Temporary access for ground snap (remove later)
    void SetVelocityY(float vy) { velocityY = vy; }
    void SetOnGround(bool grounded) { onGround = grounded; }

    bool IsOnGround() const { return onGround; }

private:
    
    JumpController jump;
    bool prevJumpHeld = false;

    float positionX;
    float positionY;
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float width  = 30.0f;
    float height = 30.0f;

    bool onGround    = false;
    bool facingRight = true;

    // Tunable constants (feel free to experiment)
    static constexpr float MAX_RUN_SPEED  = 220.0f;   // pixels per second
    static constexpr float GRAVITY        = 1200.0f;
    static constexpr float JUMP_FORCE     = -420.0f;
    static constexpr float MAX_FALL_SPEED = 600.0f;

    // Placeholders for future tasks (coyote, buffer, dash)
    float coyoteTimer     = 0.0f;
    float jumpBufferTimer = 0.0f;
    bool  isDashing       = false;
    float dashTimer       = 0.0f;
};

#endif // PLAYER_H