#pragma once

/**
 * @file SystemOrder.h
 * @brief Centralized execution order for all ECS systems.
 *
 * Systems execute in ascending order. Lower numbers run first.
 *
 * FINAL PIPELINE (Unity/Godot/FNA style):
 *
 *  FIXED STEP (deterministic):
 *   1. InputSystem            – Read local input
 *   2. NetworkSystem          – Sync remote input
 *   3. AISystem               – Enemy/agent intent
 *   4. PhysicsMovementSystem  – Acceleration, gravity, velocity integration
 *   5. CollisionSystem        – Resolve collisions, set isGrounded
 *   6. PhysicsPostSystem      – Friction + slope (requires grounded)
 *
 *  LOGIC STEP (variable timestep):
 *   7. CombatSystem           – Hitbox/hurtbox → DamageEvent
 *   8. DamageSystem           – Apply damage, knockback, Hurt
 *   9. FacingSystem           – Determine sprite facing
 *  10. MovementSystem         – Short-hop, fallback movement (non-physics)
 *  11. EntityStateSystem      – FSM (Idle/Run/Jump/Fall/Dash/Hurt)
 *  12. AnimationSelection     – Choose animation clip
 *  13. AnimationSystem        – Advance animation frames
 *  14. CameraSystem           – Follow player AFTER logic
 *
 *  RENDER STEP:
 *  15. RendererSystem         – Draw final world state
 */

namespace SystemOrder
{
    // ---------------------------------------------------------------------
    // FIXED STEP
    // ---------------------------------------------------------------------
    static constexpr int Input            = 100;
    static constexpr int UIInput          = 150; // UI input routing (not owned by UIManager)
    static constexpr int Network          = 200;
    static constexpr int AISense          = 300;
    static constexpr int AIState          = 310;
    static constexpr int AICombat         = 320;
    static constexpr int AIMovement       = 330;
    static constexpr int AISeparation     = 340;
    static constexpr int PlayerEnemySeparation = 345;

    // Physics BEFORE collision
    static constexpr int PhysicsMovement  = 400;

    // Collision resolves + sets grounded
    static constexpr int Collision        = 450;

    // Physics AFTER collision (friction + slope)
    static constexpr int PhysicsPost      = 460;

    // ---------------------------------------------------------------------
    // LOGIC STEP
    // ---------------------------------------------------------------------
    static constexpr int Combat           = 500;
    static constexpr int Chest            = 505;
    static constexpr int Damage           = 510;
    static constexpr int Drop             = 512;
    static constexpr int Pickup           = 515;
    static constexpr int PotionUse        = 516;
    static constexpr int Audio            = 517;
    static constexpr int Facing           = 520;

    // MovementSystem is LOGIC, not physics
    static constexpr int Movement         = 525;

    static constexpr int EntityState      = 530;
    static constexpr int AnimationSelect  = 540;
    static constexpr int Animation        = 550;
    static constexpr int Corpse           = 560;
    static constexpr int Checkpoint       = 570;
    static constexpr int Respawn          = 580;

    // Room transitions happen after player/world logic has updated positions,
    // but before CameraSystem clamps/follows the active room.
    static constexpr int RoomTransition   = 590;

    // ---------------------------------------------------------------------
    // CAMERA + RENDER
    // ---------------------------------------------------------------------
    static constexpr int Camera           = 600;
    static constexpr int Lighting         = 650;
    static constexpr int Render3D         = 675;
    static constexpr int Renderer         = 700;
    static constexpr int HUD              = 710;
}