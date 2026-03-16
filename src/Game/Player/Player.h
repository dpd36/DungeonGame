#pragma once

#include <string>
#include <memory>

// Forward declarations
class PlayerFSM;

// Player subsystems
#include "Game/Player/JumpController/JumpController.h"
#include "Game/Player/CombatComponent/CombatComponent.h"
#include "Game/Player/MoveInput/MoveInput.h"

// Engine input system
#include "Engine/Input/InputHandler.h"
#include "Engine/Input/InputSnapshot.h"

// Collision system AABB
#include "Engine/Physics/CollisionSystem.h"

/**
 * Player
 * ------
 * Pure game-logic representation of the player character.
 *
 * Responsibilities:
 *   - Movement, physics, combat, and state machine logic
 *   - Exposes world-space AABB for collision and rendering
 *
 * Non‑Responsibilities:
 *   - Rendering (handled by Renderer)
 *   - SDL interaction (engine-level only)
 */
class Player
{
public:
    Player(float startX, float startY, float spriteW, float spriteH);
    ~Player();

    // ------------------------------------------------------------------------
    // Update functions
    // ------------------------------------------------------------------------
    void Update(float deltaTime);
    void UpdateInput();
    void UpdatePhysics(float dt);
    void TakeDamage();

    // ------------------------------------------------------------------------
    // Accessors
    // ------------------------------------------------------------------------
    float GetX() const { return positionX; }
    float GetY() const { return positionY; }

    float GetWidth()  const { return width; }
    float GetHeight() const { return height; }

    void  SetY(float y) { positionY = y; }
    void  SetVelocityY(float vy) { velocityY = vy; }

    bool  IsOnGround() const { return onGround; }
    void  SetOnGround(bool grounded)
    {
        wasOnGround = onGround;
        onGround = grounded;
    }

    /**
     * GetAABB
     * -------
     * Returns the player's world-space bounding box in float units.
     *
     * Used by:
     *   - CollisionSystem (physics)
     *   - Renderer (converted to SDL_Rect)
     */
    AABB GetAABB() const
    {
        return {
            positionX - physicsWidth * 0.5f, // top-left X
            positionY - physicsHeight,       // top-left Y
            physicsWidth,
            physicsHeight
        };
    }

public:
    // ------------------------------------------------------------------------
    // Public fields used by FSM and movement systems
    // ------------------------------------------------------------------------
    // Position and velocity
    float positionX = 0.0f;
    float positionY = 0.0f;
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float physicsWidth  = 32.0f;
    float physicsHeight = 48.0f;
    float width  = physicsWidth;
    float height = physicsHeight;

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
    int   dashDirection = 0;
    bool  dashLeftLatched = false;
    bool  dashRightLatched = false;

    bool isAttacking = false;
    float attackTimer = 0.0f;
    float attackCooldown = 0.0f;
    int   lastAttackType = 0;
    bool  lockMovementDuringAttack = false;

    MoveInput cachedInput;
    InputHandler inputHandler;
    CombatComponent combat;

    // ------------------------------------------------------------------------
    // Constants
    // ------------------------------------------------------------------------
    static constexpr float GRAVITY = 1200.0f;
    static constexpr float MAX_FALL_SPEED = 600.0f;
    static constexpr float MAX_RUN_SPEED = 300.0f;
    static constexpr float ACCELERATION = 2000.0f;
    static constexpr float FRICTION = 1800.0f;
    static constexpr float SPRINT_DELAY = 0.35f;
    static constexpr float SPRINT_MULTIPLIER = 1.35f;
    static constexpr float JUMP_FORCE = -1000.0f;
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

    // FSM
    std::unique_ptr<PlayerFSM> fsm;
};

