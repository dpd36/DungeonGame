#pragma once

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/ComponentNamespaceGuard.h"

#include <SDL2/SDL.h> // For keyboard state polling (Uint8* and SDL_GetKeyboardState)

/**
 * @file InputSystem.h
 * @brief Polls local input devices and writes to the local player's InputComponent.
 *
 * Responsibilities:
 *   - Reads keyboard/controller input on THIS machine.
 *   - Performs edge detection (pressed vs held).
 *   - Writes movement and action intent into the InputComponent
 *     of the entity whose PlayerTag.isLocal == true.
 *
 * This system does NOT:
 *   - Update remote players (NetworkSystem handles that)
 *   - Move entities (PhysicsSystem handles that)
 *   - Trigger attacks or gameplay logic (PlayerInputFSMSystem handles that)
 *
 * Recommended execution order:
 *   1. InputSystem        (local input)
 *   2. NetworkSystem      (send local, receive remote)
 *   3. PlayerInputFSMSystem (state transitions)
 *   4. PhysicsSystem      (movement)
 *   5. CollisionSystem
 *   6. AnimationSystem
 *   7. RenderSystem
 */

namespace ECS
{
    class InputSystem : public ECS::System
    {
    public:
        InputSystem(): ECS::System(ECS::SystemPhase::Fixed) {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;


    static void SetGameplayInputBlocked(bool blocked);
    // Allows higher-level runtime UI overlays to suppress gameplay polling,
    // which cleanly blocks player control while the console is open.

    static bool IsGameplayInputBlocked();
    // Exposes current block state for debugging/testing, which makes console
    // input behavior easier to verify without coupling systems together.


    private:
        // Raw keyboard state pointer from SDL
        const Uint8* keys = nullptr;
    };
}
ECS_REQUIRE_NAMESPACE(InputSystem);