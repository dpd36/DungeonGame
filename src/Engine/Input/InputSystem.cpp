/**
 * @file InputSystem.cpp
 * @brief Implementation of centralized keyboard input polling.
 *
 * This module provides a single, engine-level entry point for retrieving
 * per-frame keyboard input. It replaces the legacy direct SDL input
 * handling that previously lived inside Player.cpp before the FSM
 * migration. All gameplay systems should consume InputSnapshot rather
 * than querying SDL directly.
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Implemented InputSystem::Poll() to restore input pipeline.
 *       - Added attackPressed and jumpPressed mapping.
 *       - Reconnected Player.cpp → PlayerFSM input flow.
 *       - Eliminated all remaining SDL_GetKeyboardState usage from
 *         gameplay code.
 *
 * @note Architectural Intent
 *       - Maintain strict separation between input collection and
 *         gameplay logic.
 *       - Ensure deterministic, frame-stable input snapshots.
 *       - Provide a single source of truth for keyboard input.
 *       - Prepare for future expansion (controller input, rebinding,
 *         input buffering, ECS integration).
 */

#include "InputSystem.h"

InputSnapshot InputSystem::Poll()
{
    InputSnapshot snapshot;

    // Retrieve SDL keyboard state
    const Uint8* state = SDL_GetKeyboardState(NULL);

    // Movement keys (WASD + Arrow Keys)
    snapshot.left  = state[SDL_SCANCODE_A] || state[SDL_SCANCODE_LEFT];
    snapshot.right = state[SDL_SCANCODE_D] || state[SDL_SCANCODE_RIGHT];
    snapshot.up    = state[SDL_SCANCODE_W] || state[SDL_SCANCODE_UP];
    snapshot.down  = state[SDL_SCANCODE_S] || state[SDL_SCANCODE_DOWN];

    // Action keys
    snapshot.jumpPressed =
        state[SDL_SCANCODE_SPACE];

    // Attack keys (multiple bindings)
    snapshot.attackPressed =
        state[SDL_SCANCODE_J] ||
        state[SDL_SCANCODE_X] ||
        state[SDL_SCANCODE_C] ||
        state[SDL_SCANCODE_K];

    return snapshot;
}
