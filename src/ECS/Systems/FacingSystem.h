#pragma once

#include "ECS/System.h"
#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file FacingSystem.h
 * @brief Determines the visual facing direction (East/West) for entities.
 *
 * Overview:
 *   FacingSystem is responsible for deciding which direction an entity is
 *   visually facing. This direction is used by EntityStateSystem and
 *   AnimationSystem to select the correct animation (run_east, run_west, etc.).
 *
 *   This version uses a *hybrid* approach:
 *     1. If InputComponent is present → input determines facing.
 *     2. Else if PhysicsComponent velocity is non‑zero → velocity determines facing.
 *     3. Else → keep the previous facing direction (idle, landing, etc.).
 *
 * Responsibilities:
 *   - Detect horizontal direction changes (East ↔ West)
 *   - Update FacingComponent.dir and FacingComponent.previousDir
 *   - Trigger turn animations by setting FacingComponent.turnTimer
 *   - Preserve facing direction when idle (vx == 0)
 *
 * Non‑Responsibilities:
 *   - Does NOT choose animations (EntityStateSystem handles that)
 *   - Does NOT modify movement or physics
 *   - Does NOT handle diagonal facing (future expansion)
 *
 * Turn Animation Notes:
 *   - When direction changes, turnTimer is set to 0.25 seconds
 *   - AnimationSystem uses turnTimer to play turn animations
 *   - This system does not select turn animations directly
 *
 * Requirements:
 *   - FacingComponent (required)
 *   - PhysicsComponent (recommended)
 *   - InputComponent (optional)
 *
 * Behavior Summary:
 *   - Input > Velocity > Previous Direction
 *   - This ensures correct facing even when idle or sliding
 */

namespace ECS
{
    class FacingSystem : public System
    {
    public:

        /**
         * @brief Constructor — FacingSystem runs during the Logic phase.
         */
        FacingSystem(): ECS::System(SystemPhase::Logic) {}

        /**
         * @brief Updates facing direction for all entities with FacingComponent.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}
    };
}

// Required by ComponentNamespaceGuard
ECS_REQUIRE_NAMESPACE(FacingSystem);
