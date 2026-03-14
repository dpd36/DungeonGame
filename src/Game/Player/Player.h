#pragma once

#include <string>
#include <memory>

// Forward declarations
class PlayerFSM;
class Player;

// Player subsystems
#include "Game/Player/JumpController/JumpController.h"
#include "Game/Player/CombatComponent/CombatComponent.h"
#include "Game/Player/MoveInput/MoveInput.h"

// Engine input system
#include "Engine/Input/InputHandler.h"
#include "Engine/Input/InputSnapshot.h"

/* Update Log : Removed SDL dependencies from Player class 
                The Player class should not directly interact with SDL since 
                it's purely game logic. Rendering has been moved 
                to the engine-level Renderer, so Player should only contain 
                game logic. The Player class is now purely game logic.*/

// ============================================================================
// Player (GAME/ENTITIES)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Represents the player character. Handles movement, physics, combat,
//   and state machine logic. Rendering has been moved to the engine-level
//   Renderer, so this class contains ONLY game logic.
//
// ARCHITECTURAL ROLE:
//   • Pure game logic (no SDL).
//   • Renderer pulls position/size data to draw the player.
//   • FSM controls animation/state transitions.
// ============================================================================
class Player
{
public:
    Player(float startX, float startY);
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

    // Temporary method for Renderer to get world rect 
    // remove after game logic has been updated.
    void GetWorldRect(float& x, float& y, float& w, float& h) const {
    x = positionX - width * 0.5f;
    y = positionY - height;
    w = width;
    h = height;
}



public:
    // ------------------------------------------------------------------------
    // Public fields used by FSM and movement systems
    // ------------------------------------------------------------------------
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

    // FSM
    std::unique_ptr<PlayerFSM> fsm;
};