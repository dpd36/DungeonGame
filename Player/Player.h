#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include <string>

#include "JumpController.h"
#include "InputHandler.h"
#include "InputSnapshot.h"
#include "MoveInput.h"

/*
===========================================================
 PLAYER CLASS — HEADER (Rebuilt Clean Version)
-----------------------------------------------------------
 This version removes CombatComponent entirely and restores
 internal consistency with the Player.cpp currently in the
 branch. All attack, movement, dash, and FSM logic remains
 self-contained inside Player.cpp.
===========================================================
*/

class Player
{
public:
    Player(float startX, float startY);
    ~Player() = default;

    // Main update pipeline
    void Update(float deltaTime);
    void UpdateInput();
    void UpdatePhysics(float dt);
    void Render(SDL_Renderer* renderer) const;

    // Position accessors
    float GetX() const { return positionX; }
    float GetY() const { return positionY; }
    void  SetY(float y) { positionY = y; }
    void  SetVelocityY(float vy) { velocityY = vy; }
    void  SetOnGround(bool grounded) { onGround = grounded; }
    bool  IsOnGround() const { return onGround; }

    // Debug/UI
    float GetVelocityX() const { return velocityX; }
    float GetVelocityY() const { return velocityY; }
    std::string GetCurrentStateName() const;
    const InputHandler& GetInput() const { return inputHandler; }

private:

    /*
    ===========================================================
     POSITION + MOVEMENT
    ===========================================================
    */
    float positionX;
    float positionY;
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float width  = 30.0f;
    float height = 30.0f;

    bool onGround    = false;
    bool wasOnGround = false;

    bool facingRight = true;
    bool facingLeft  = false;

    /*
    ===========================================================
     DASH SYSTEM
    ===========================================================
    */
    bool  isDashing = false;
    float dashTimer = 0.0f;
    float dashCooldown = 0.5f;
    int   dashDirection = 1;

    static constexpr float DASH_DISTANCE = 300.0f;
    static constexpr float DASH_DURATION = 0.2f;
    static constexpr float DASH_COOLDOWN = 0.5f;
    static constexpr float DASH_SPEED    = 600.0f;
    static constexpr Uint32 DOUBLE_TAP_TIME = 200;

    bool dashLeftLatched  = false;
    bool dashRightLatched = false;

    /*
    ===========================================================
     COMBAT SYSTEM (Self-contained, no CombatComponent)
    ===========================================================
    */
    bool  isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int   lastAttackType = 0;

    static constexpr float ATTACK_DURATION = 0.15f;
    static constexpr float ATTACK_COOLDOWN = 0.3f;
    static constexpr float ATTACK_RANGE    = 50.0f;

    static constexpr bool DEFAULT_LOCK_MOVEMENT_DURING_ATTACK = true;
    bool lockMovementDuringAttack = DEFAULT_LOCK_MOVEMENT_DURING_ATTACK;

    /*
    ===========================================================
     MOVEMENT TUNABLES
    ===========================================================
    */
    static constexpr float MAX_RUN_SPEED  = 200.0f;
    static constexpr float ACCELERATION   = 1000.0f;
    static constexpr float FRICTION       = 1000.0f;
    static constexpr float GRAVITY        = 1200.0f;
    static constexpr float JUMP_FORCE     = -420.0f;
    static constexpr float MAX_FALL_SPEED = 800.0f;

    static constexpr float SPRINT_MULTIPLIER = 1.8f;
    static constexpr float SPRINT_DELAY      = 0.5f;

    float moveHoldTimer = 0.0f;

    /*
    ===========================================================
     JUMP SYSTEM
    ===========================================================
    */
    JumpController jump;
    bool prevJumpHeld = false;
    bool wasJumpHeld  = false;

    float coyoteTimer     = 0.0f;
    float jumpBufferTimer = 0.0f;

    /*
    ===========================================================
     INPUT SNAPSHOT (New Input System)
    ===========================================================
    */
    InputSnapshot cachedInput;
    MoveInput moveInput;

    /*
    ===========================================================
     FINITE STATE MACHINE (FSM)
    ===========================================================
    */
    enum class PlayerState {
        Grounded,
        Jumping,
        Falling,
        Dashing,
        Attacking
    };

    PlayerState currentState = PlayerState::Grounded;

    void ChangeState(PlayerState newState);
    void OnEnterState(PlayerState state);
    void OnExitState(PlayerState state);

    void UpdateGrounded(float dt);
    void UpdateJumping(float dt);
    void UpdateFalling(float dt);
    void UpdateDashing(float dt);
    void UpdateAttacking(float dt);

    /*
    ===========================================================
     INPUT HANDLER
    ===========================================================
    */
    InputHandler inputHandler;
};

#endif // PLAYER_H
