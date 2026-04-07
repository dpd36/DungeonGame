#pragma once

/**
 * @file DashInputSystem.h
 * @brief Detects double‑tap left/right movement and sets dashPressed
 *        on the player's InputComponent.
 *
 * Responsibilities:
 *   - Track timestamps of left/right movement key presses.
 *   - Detect double‑tap within a configurable time window.
 *   - Write dashPressed = true for one frame.
 *
 * This system does NOT:
 *   - Move the player (PhysicsSystem)
 *   - Change player state (PlayerInputFSMSystem)
 *   - Read hardware input (InputSystem)
 *
 * It purely interprets movement intent into dash intent.
 */

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PlayerTag.h"

namespace ECS
{
    class DashInputSystem : public System
    {
    public:
        DashInputSystem() : ECS::System(ECS::SystemPhase::Logic) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        float lastLeftTapTime  = -1.0f;
        float lastRightTapTime = -1.0f;

        static constexpr float DOUBLE_TAP_WINDOW = 0.25f; // 250 ms
    };
}
