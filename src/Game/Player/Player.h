#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include <string>
#include <memory>

class PlayerFSM;

// Subsystems
#include "Game/Player/JumpController/JumpController.h"
#include "Engine/Input/InputHandler.h"
#include "Engine/Input/InputSnapshot.h"
#include "Game/Player/MoveInput/MoveInput.h"
#include "Game/Player/CombatComponent/CombatComponent.h"

class Player {
public:
    Player(float startX, float startY);
    ~Player();

    void Update(float deltaTime);
    void Render(SDL_Renderer* renderer) const;

    void UpdateInput();
    void UpdatePhysics(float dt);
    void TakeDamage();

    // Accessors
    float GetX() const { return positionX; }
    float GetY() const { return positionY; }
    void  SetY(float y) { positionY = y; }
    void  SetVelocityY(float vy) { velocityY = vy; }
    bool  IsOnGround() const { return onGround; }
    void  SetOnGround(bool grounded) {
        wasOnGround = onGround;
        onGround = grounded;
    }

    SDL_Rect GetPlayerRect() const;

public:
    // Public fields used by states/FSM
    float positionX = 0.0f;
    float positionY = 0.0f;
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float width = 35.0f;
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

    // Constants
    static constexpr float GRAVITY = 1800.0f;
    static constexpr float MAX_FALL_SPEED = 1200.0f;
    static constexpr float MAX_RUN_SPEED = 300.0f;
    static constexpr float ACCELERATION = 2000.0f;
    static constexpr float FRICTION = 1800.0f;
    static constexpr float SPRINT_DELAY = 0.35f;
    static constexpr float SPRINT_MULTIPLIER = 1.35f;
    static constexpr float JUMP_FORCE = -650.0f;
    static constexpr float DASH_SPEED = 900.0f;
    static constexpr float DASH_DURATION = 0.15f;
    static constexpr float DASH_COOLDOWN = 0.35f;
    static constexpr float ATTACK_DURATION = 0.25f;
    static constexpr float ATTACK_COOLDOWN = 0.35f;
    static constexpr float ATTACK_RANGE = 40.0f;
    static constexpr float DAMAGE_COOLDOWN = 0.6f;
    static constexpr float KNOCKBACK_FORCE = -400.0f;

    // Damage flash
    float damageFlashTimer = 0.0f;
    static constexpr float DAMAGE_FLASH_DURATION = 0.2f;

    // Damage handling
    float damageCooldownTimer = 0.0f;
    float damageKnockbackVelocity = 0.0f;

    std::unique_ptr<PlayerFSM> fsm;
};

#endif // PLAYER_H