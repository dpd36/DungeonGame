#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file ChestComponent.h
 * @brief Tracks the open/close state of an interactive chest entity.
 *
 * Lifecycle:
 *   Closed  → (player attack) → Opening → (animation done) → Opened
 *
 * ChestSystem reads this component and drives state transitions.
 */

namespace ECS
{
    enum class ChestState
    {
        Closed,   ///< Default. Waiting to be hit.
        Opening,  ///< Damage received; opening animation playing.
        Opened    ///< Fully open; loot already dropped.
    };

    struct ChestComponent
    {
        ChestState state       = ChestState::Closed;
        bool       lootDropped = false;
    };
}

ECS_REQUIRE_NAMESPACE(ChestComponent);
