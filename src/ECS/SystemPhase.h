#pragma once
namespace ECS
{
    /**
     * @brief Execution phase for ECS systems.
     *
     * Systems are grouped into three phases:
     *
     *   Fixed  – Deterministic, fixed timestep (physics, collision, post-physics)
     *   Logic  – Variable timestep (AI, combat, FSM, animation, movement)
     *   Render – Rendering only (no game logic)
     *
     * GameControlLoop:
     *   FixedUpdate()  → runs Fixed systems
     *   Update()       → runs Logic systems
     *   Render()       → runs Render systems
     * 
     *      FIXED:
     *          InputSystem
     *          NetworkSystem
     *          AISystem
     *          PhysicsMovementSystem
     *          CollisionSystem
     *          PhysicsPostSystem
     *
     *      LOGIC:
     *          CombatSystem
     *          DamageSystem
     *          FacingSystem
     *          MovementSystem
     *          EntityStateSystem
     *          AnimationSelectionSystem
     *          AnimationSystem
     *          CameraSystem
     *
     *      RENDER:
     *          RendererSystem
     *
     * 
     */
    enum class SystemPhase
    {
        Fixed,   // PhysicsMovement, Collision, PhysicsPost
        Logic,   // AI, Combat, Damage, Facing, MovementSystem, FSM, Animation
        Render   // RendererSystem
    };
}