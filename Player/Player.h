#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include "JumpController.h"
#include "InputHandler.h"
#include <string>

struct InputSnapshot {
    bool left = false;
    bool right = false;
    bool jumpHeld = false;
    bool jumpPressed = false;
};

class Player {
public:
    
    float GetVelocityX() const { return velocityX; }
    float GetVelocityY() const { return velocityY; }

    void Update(float deltaTime, const InputSnapshot& in, Uint32 nowMs);
    Player(float startX, float startY);
    ~Player() = default;

    void Update(float deltaTime);
     //input is updated once per frame
    void UpdateInput();
    //physics is updated in fixed steps (1/60)
    void UpdatePhysics(float dt);
    void Render(SDL_Renderer* renderer) const;

    // Accessors needed for main.cpp collision check
    float GetX() const { return positionX; }
    float GetY() const { return positionY; }
    void  SetY(float y) { positionY = y; }  // for snapping to ground
    // Temporary access for ground snap (remove later)
    void SetVelocityY(float vy) { velocityY = vy; }
    void SetOnGround(bool grounded) { onGround = grounded; }

    bool IsOnGround() const { return onGround; }

    std::string GetCurrentStateName() const;

    // Getter for InputHandler (useful for debug, rebinding UI later, etc.)
    const InputHandler& GetInput() const { return inputHandler; }

private:
    
    InputSnapshot cachedInput{};
    Uint32 cachedNowMs = 0;
    JumpController jump;
    bool prevJumpHeld = false;
    bool wasJumpHeld = false;

    float positionX;
    float positionY;
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float width  = 30.0f;
    float height = 30.0f;

    bool onGround    = false;
    bool facingRight = true;
    bool facingLeft = false;
    bool wasOnGround = false;

    // Variables needed for dash
    bool isDashing = false;
    float dashTimer = 0.0f;
    float dashCooldown = 0.5f;
    int dashDirection = 1;
    bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int lastAttackType = 0;  // Track which attack key was pressed (0=X, 1=C, 2=J, 3=K)

    static constexpr float DASH_DISTANCE = 300.0f; // pixels
    static constexpr float DASH_DURATION = 0.2f;   // seconds
    static constexpr float DASH_COOLDOWN = 0.5f;   // seconds
    static constexpr float DASH_SPEED = 600.0f;   // pixels per second
    static constexpr Uint32 DOUBLE_TAP_TIME = 200; // milliseconds
    static constexpr float ATTACK_DURATION = 0.15f;  // seconds
    static constexpr float ATTACK_COOLDOWN = 0.3f;   // seconds
    static constexpr float ATTACK_RANGE = 50.0f;     // pixels from player center

    // Tunable constants for movement
    static constexpr float MAX_RUN_SPEED  = 200.0f;   // pixels per second
    // added acceleration and friction for smoother movement
    static constexpr float ACCELERATION = 1000.0f;  // how fast we speed up
    static constexpr float FRICTION     = 1000.0f;  // how fast we slow down
    static constexpr float GRAVITY        = 1200.0f;
    static constexpr float JUMP_FORCE     = -420.0f;
    static constexpr float MAX_FALL_SPEED = 800.0f;
    static constexpr float SPRINT_MULTIPLIER = 1.8f;
    // Sprint starts automatically after holding left/right for this long
    static constexpr float SPRINT_DELAY = 0.5f; // seconds to hold before sprint begins

    // Timer to measure how long the player has held a movement key
    float moveHoldTimer = 0.0f; // counts up while holding left/right, resets when released

    // Placeholders for future tasks (coyote, buffer, dash)
    float coyoteTimer     = 0.0f;
    float jumpBufferTimer = 0.0f;

    // "If a button is pressed once this frame, we store it here so physics can use it safely."
    // This prevents one press from being used multiple times if the physics loop runs multiple steps.
    bool dashLeftLatched = false;
    bool dashRightLatched = false;

    // Finite State Machine
    enum class PlayerState {
        Grounded,
        Jumping,
        Falling,
        Dashing,
        Attacking,
        // Future: WallSliding, DoubleJumping, etc.
    };

    PlayerState currentState = PlayerState::Grounded;

    // State transition helper
    void ChangeState(PlayerState newState);

    // State-specific enter/exit
    void OnEnterState(PlayerState state);
    void OnExitState(PlayerState state);

    // State-specific update
    void UpdateGrounded(float dt);
    void UpdateJumping(float dt);
    void UpdateFalling(float dt);
    void UpdateDashing(float dt);
    void UpdateAttacking(float dt);
    void HandleDashInput(const Uint8* keys, float deltaTime);
    // void HandleDashInput(const Uint8* keys, float deltaTime);

    // Input handler instance
    InputHandler inputHandler;
};

#endif // PLAYER_H