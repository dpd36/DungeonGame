#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file MovementModeComponent.h
 * @brief Defines whether an entity is grounded, flying, or hovering.
 *
 * Purpose:
 *   - Allows AI and physics systems to distinguish tile-bound monsters from
 *     monsters that move freely in 2D.
 */
namespace ECS
{
    enum class MovementMode
    {
        Grounded,
        Flying,
        Hovering
    };

    struct MovementModeComponent
    {
        MovementMode mode = MovementMode::Grounded;
    };
}

ECS_REQUIRE_NAMESPACE(MovementModeComponent);