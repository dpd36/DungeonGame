#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file InputComponent.h
 * @brief Stores raw, per-frame hardware input intent for an entity.
 *
 * This component contains ONLY hardware-derived intent flags.
 * It does NOT contain:
 *   - movement logic
 *   - physics values
 *   - animation logic
 *   - cooldowns or gameplay rules
 *
 * Written by:
 *   - InputSystem (keyboard/controller polling)
 *
 * Read by:
 *   - PlayerInputFSMSystem (state transitions)
 *   - MovementSystem (acceleration intent)
 *   - CombatSystem (attack triggers)
 *
 * Design Goals:
 *   - InputSystem is the ONLY system touching hardware input.
 *   - Gameplay systems read intent, not hardware state.
 *   - No component mixes responsibilities.
 */

namespace ECS
{
    struct InputComponent
    {
        // ------------------------------------------------------------
        // Digital movement (platformer)
        // ------------------------------------------------------------

        /// True while the player is holding left.
        bool moveLeft = false;

        /// True while the player is holding right.
        bool moveRight = false;

        // ------------------------------------------------------------
        // Analog movement axes
        // ------------------------------------------------------------

        /// Horizontal axis: -1 = left, 0 = neutral, +1 = right.
        float moveX = 0.0f;

        /// Vertical axis (unused for platformer, reserved for ladders/menus).
        float moveY = 0.0f;

        // ------------------------------------------------------------
        // Jump input (pressed/held distinction)
        // ------------------------------------------------------------

        /// True ONLY on the frame jump transitions from up → down.
        bool jumpPressed = false;

        /// True while the jump key is physically held.
        bool jumpHeld = false;

        // ------------------------------------------------------------
        // Dash input
        // ------------------------------------------------------------

        /// True ONLY on the frame dash transitions from up → down.
        bool dashPressed = false;

        /// True while the dash key is physically held.
        bool dashHeld = false;

        // ------------------------------------------------------------
        // Attack input
        // ------------------------------------------------------------

        /// True ONLY on the frame attack transitions from up → down.
        bool attackPressed = false;

        /// True while the attack key is physically held.
        bool attackHeld = false;

        // Raw attack intent (legacy compatibility)
        bool attack = false;

        // ------------------------------------------------------------
        // Interact input
        // ------------------------------------------------------------

        bool interact = false;

        // ------------------------------------------------------------
        // Item use input
        // ------------------------------------------------------------

        /// True ONLY on the frame potion/use-item transitions from up → down.
        bool usePotionPressed = false;

        /// True while the potion/use-item key is physically held.
        bool usePotionHeld = false;

        // ------------------------------------------------------------
        // Pause / menu input
        // ------------------------------------------------------------

        /// True ONLY on the frame pause transitions from up → down.
        bool pausePressed = false;

        /// True while the pause key is physically held.
        bool pauseHeld = false;
    };
}

ECS_REQUIRE_NAMESPACE(InputComponent);