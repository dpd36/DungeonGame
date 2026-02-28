#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include <string>
#include <memory>

class PlayerFSM;        // forward declare

// Player input systems
#include "JumpController.h"
#include "InputHandler.h"
#include "InputSnapshot.h"
#include "MoveInput.h"
// Combat
#include "CombatComponent.h"



class Player
{
public:
    Player(float startX, float startY);
    ~Player();

    void Update(float deltaTime);
    void Render(SDL_Renderer* renderer) const;
    void UpdateInput();
    void UpdatePhysics(float dt);
    void TakeDamage();

    // ----------- REQUIRED BY main.cpp -----------
    float GetY() const { return positionY; }
    void SetY(float y) { positionY = y; }

    void SetVelocityY(float vy) { velocityY = vy; }

    float GetX() const { return positionX; }
    bool IsOnGround() const { return onGround; }

    void SetOnGround(bool grounded)
    {
        wasOnGround = onGround;
        onGround = grounded;
    }

    // ----------- REQUIRED BY PlayerGroundedState -----------
    float moveHoldTimer = 0.0f;

    // ----------- Public fields accessed by states -----------

    float positionX = 0.0f;
    float positionY = 0.0f;

    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float width  = 35.0f;
    float height = 35.0f;

    bool facingRight = true;

    bool onGround = false;
    bool wasOnGround = false;

    JumpController jump;
    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    bool prevJumpHeld = false;

    bool isDashing = false;
    float dashTimer = 0.0f;
    float dashCooldown = 0.0f;
    int dashDirection = 0;
    bool dashLeftLatched = false;
    bool dashRightLatched = false;

    bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int lastAttackType = 0;
    bool lockMovementDuringAttack = false;

    MoveInput cachedInput;
    InputHandler inputHandler;
    CombatComponent combat;

    const float GRAVITY = 1800.0f;
    const float MAX_FALL_SPEED = 1200.0f;

    const float MAX_RUN_SPEED = 300.0f;
    const float ACCELERATION = 2000.0f;
    const float FRICTION = 1800.0f;

    const float SPRINT_DELAY = 0.35f;
    const float SPRINT_MULTIPLIER = 1.35f;

    const float JUMP_FORCE = -650.0f;
    // damage flash timer
    float damageFlashTimer = 0.0f;
    static constexpr float DAMAGE_FLASH_DURATION = 0.2f; // seconds

    const float DASH_SPEED = 900.0f;
    const float DASH_DURATION = 0.15f;
    const float DASH_COOLDOWN = 0.35f;

    const float ATTACK_DURATION = 0.25f;
    const float ATTACK_COOLDOWN = 0.35f;
    const float ATTACK_RANGE = 40.0f;

    const bool DEFAULT_LOCK_MOVEMENT_DURING_ATTACK = true;

    std::unique_ptr<PlayerFSM> fsm;
};

#endif // PLAYER_H