/**
 * @file InputSystem.cpp
 * @brief Translates raw SDL keyboard state into InputComponent values
 *        for the *local* player entity.
 *
 * High-level responsibilities:
 *   - Poll SDL keyboard state once per frame.
 *   - Perform edge detection (pressed vs held).
 *   - Convert key presses into normalized movement and action flags.
 *   - Write these values into the InputComponent of the *local* player.
 *
 * This system does NOT:
 *   - Move entities (PhysicsSystem handles movement)
 *   - Trigger gameplay logic (PlayerInputFSMSystem handles that)
 *   - Update remote players (NetworkSystem handles that)
 */

#include "InputSystem.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PlayerTag.h"

#include <SDL2/SDL.h>

namespace
{
    bool g_gameplayInputBlocked = false;
    bool g_invertX              = false;
}

namespace ECS
{
     void InputSystem::SetGameplayInputBlocked(bool blocked)
    {
        g_gameplayInputBlocked = blocked;
        // Centralizes gameplay input blocking inside the input layer, which
        // keeps UI/debug overlays separate from gameplay systems.
    }

    bool InputSystem::IsGameplayInputBlocked()
    {
        return g_gameplayInputBlocked;
    }

    void InputSystem::SetInvertX(bool invert)
    {
        g_invertX = invert;
    }

    bool InputSystem::IsInvertX()
    {
        return g_invertX;
    }

    void InputSystem::Update(ECS::EntityRegistry& registry,
                         ECS::ComponentManager& components,
                         float /*deltaTime*/)
    {
        // Update raw keyboard state pointer
        keys = SDL_GetKeyboardState(nullptr);


        // Find local player
        ECS::Entity localPlayer;
        for (auto id : registry.GetActiveIDs())
        {
            ECS::Entity e{id};
            if (!registry.IsAlive(e)) continue;
            if (!components.Has<ECS::PlayerTag>(e)) continue;

            if (components.Get<ECS::PlayerTag>(e).isLocal)
            {
                localPlayer = e;
                break;
            }
        }

        if (!localPlayer.IsValid()) return;
        if (!components.Has<ECS::InputComponent>(localPlayer)) return;

        auto& input = components.Get<ECS::InputComponent>(localPlayer);

        // Preserve previous frame
        bool prevJumpHeld  = input.jumpHeld;
        bool prevDashHeld  = input.dashHeld;
        bool prevPauseHeld = input.pauseHeld;
        bool prevAttackHeld  = input.attackHeld; 
        bool prevUsePotionHeld = input.usePotionHeld;

 if (g_gameplayInputBlocked)
        {
            input.moveX = 0.0f;
            input.moveY = 0.0f;
            input.jumpHeld = false;
            input.jumpPressed = false;
            input.dashHeld = false;
            input.dashPressed = false;
            input.attackHeld = false;
            input.attack = false;
            input.attackPressed = false;
            input.interact = false;
            input.pauseHeld = false;
            input.pausePressed = false;
            input.usePotionHeld = false;
            input.usePotionPressed = false;
            return;
            // Clears gameplay intent while blocked, which prevents stuck inputs
            // when the console/UI is open and avoids leaking old actions.
        }

        // ------------------------------------------------------------
        // Horizontal movement
        // ------------------------------------------------------------
        float moveX = 0.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  moveX = -1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) moveX = +1.0f;
        if (g_invertX) moveX = -moveX;

        // ------------------------------------------------------------
        // Vertical movement (mirrors dungeongame03 directional input)
        // ------------------------------------------------------------
        float moveY = 0.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    moveY = +1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  moveY = -1.0f;

        // ------------------------------------------------------------
        // Actions
        // ------------------------------------------------------------
        // ------------------------------------------------------------
        // Actions
        // ------------------------------------------------------------
        bool jumpHeld   = keys[SDL_SCANCODE_SPACE];
        bool dashHeld   = keys[SDL_SCANCODE_LSHIFT];
        bool attackHeld =
            keys[SDL_SCANCODE_J] ||
            keys[SDL_SCANCODE_X] ||
            keys[SDL_SCANCODE_C] ||
            keys[SDL_SCANCODE_K];
        bool interact   = keys[SDL_SCANCODE_E];
        bool usePotionHeld = keys[SDL_SCANCODE_Q];
        bool pauseHeld  = keys[SDL_SCANCODE_ESCAPE];

        // Edge detection
        bool jumpPressed  = (!prevJumpHeld  && jumpHeld);
        bool dashPressed  = (!prevDashHeld  && dashHeld);
        bool pausePressed = (!prevPauseHeld && pauseHeld);
        bool attackPressed = (!prevAttackHeld  && attackHeld); 
        bool usePotionPressed = (!prevUsePotionHeld && usePotionHeld);

        // ------------------------------------------------------------
        // Write final values
        // ------------------------------------------------------------
        input.moveX = moveX;
        input.moveY = moveY;

        input.jumpHeld    = jumpHeld;
        input.jumpPressed = jumpPressed;

        input.dashHeld    = dashHeld;
        input.dashPressed = dashPressed;

        input.attackHeld    = attackHeld;
        input.attack        = attackHeld; 
        input.attackPressed = attackPressed; 

        input.interact    = interact;
        input.usePotionHeld = usePotionHeld;
        input.usePotionPressed = usePotionPressed;

        input.pauseHeld   = pauseHeld;
        input.pausePressed = pausePressed;
    }

}


