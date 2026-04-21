#pragma once

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/InputComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "Engine/Rendering/Direction.h"

/**
 * ============================================================================
 * @file MovementSystem.h
 * @brief Handles facing direction and non‑physics fallback movement.
 *
 * OVERVIEW
 * --------
 * MovementSystem interprets player input and updates:
 *   • FacingComponent (diagonal‑aware)
 *   • Variable jump height (short‑hop)
 *   • Direct Transform movement when NO PhysicsComponent exists
 *
 * This system does NOT apply acceleration, velocity integration, friction,
 * or collision — PhysicsSystem owns all authoritative movement.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Read InputComponent (moveX, moveY, jumpHeld)
 * • Update FacingComponent using Direction::FromVector()
 * • Support diagonal facing for animation expansion
 * • Apply variable jump height (short‑hop)
 * • Move TransformComponent directly if PhysicsComponent is absent
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Horizontal acceleration (PhysicsSystem)
 * • Velocity integration (PhysicsSystem)
 * • Collision resolution (CollisionSystem)
 * • Animation selection (AnimationSystem)
 *
 * EXECUTION ORDER (recommended)
 * -----------------------------
 *   1. InputSystem
 *   2. NetworkSystem
 *   3. MovementSystem        ← facing + jump shaping + fallback movement
 *   4. PhysicsSystem         ← authoritative movement engine
 *   5. CollisionSystem
 *   6. EntityStateSystem
 *   7. AnimationSystem
 *   8. RenderSystem
 *
 * ============================================================================
 */
namespace ECS
{
    class MovementSystem : public System
    {
    public:
        MovementSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        /**
         * @brief Updates facing direction and applies non‑physics fallback movement.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        // MovementSystem is frame‑based; PhysicsSystem handles fixed‑step integration.
        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}
