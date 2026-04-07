#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include "Engine/Rendering/Direction.h"

/**
 * @file FacingComponent.h
 * @brief Stores the direction an entity is currently facing.
 *
 * CHANGE LOG (SCRUM‑164):
 *  - Added diagonal direction support (NE, NW, SE, SW).
 *  - Updated documentation to reflect future 8‑direction animation expansion.
 *  - Preserved turnTimer + justChangedDirection for AnimationSystem.
 *
 * Notes:
 *   - Current game uses only 4-direction animations.
 *   - Diagonal support is included for future realism and smoother movement.
 */

namespace ECS
{
    struct FacingComponent
    {
        Game::Direction::Type dir         = Game::Direction::East;  ///< Current facing direction
        Game::Direction::Type previousDir = Game::Direction::East;  ///< Last frame's direction

        bool  justChangedDirection = false;             ///< Set by MovementSystem
        float turnTimer            = 0.0f;              ///< Used by AnimationSystem
    };
}

ECS_REQUIRE_NAMESPACE(FacingComponent);
