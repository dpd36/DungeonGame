/**
 * @file InputSystem.h
 * @brief Centralized keyboard input polling for gameplay systems.
 *
 * This module provides a clean, engine-level interface for retrieving
 * per-frame keyboard input. The InputSystem replaces the legacy direct
 * SDL input handling that previously lived inside Player.cpp before the
 * FSM migration. All gameplay systems (PlayerFSM, UI, future ECS input
 * components) should consume InputSnapshot rather than querying SDL
 * directly.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Implemented InputSnapshot and InputSystem::Poll().
 *       - Restored attackPressed and jumpPressed mapping.
 *       - Reconnected Player.cpp → PlayerFSM input pipeline.
 *       - Eliminated legacy SDL_GetKeyboardState usage in gameplay code.
 *
 * @note Architectural Intent
 *       - Maintain strict separation between input collection and gameplay.
 *       - Ensure deterministic, frame-stable input snapshots.
 *       - Provide a single source of truth for all keyboard input.
 *       - Prepare for future expansion (mouse input, controller input,
 *         rebinding, input buffering, and ECS integration).
 */

#pragma once
#include <SDL2/SDL.h>

/**
 * @struct InputSnapshot
 * @brief Immutable per-frame keyboard input state.
 *
 * This struct captures the instantaneous keyboard state for the current
 * frame. It is produced by InputSystem::Poll() and consumed by gameplay
 * systems such as PlayerFSM. No gameplay code should call SDL directly.
 */
struct InputSnapshot {
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;

    bool jumpPressed = false;
    bool attackPressed = false;
};

/**
 * @class InputSystem
 * @brief Static interface for collecting keyboard input.
 *
 * Poll() should be called once per frame by the main game loop or by
 * Player.cpp before updating the FSM. It returns a fully populated
 * InputSnapshot representing the current keyboard state.
 */
class InputSystem {
public:
    /**
     * @brief Poll the current keyboard state and return an InputSnapshot.
     * @return InputSnapshot containing all relevant gameplay input flags.
     */
    static InputSnapshot Poll();
};
