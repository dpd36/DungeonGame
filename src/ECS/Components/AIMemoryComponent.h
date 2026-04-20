#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file AIMemoryComponent.h
 * @brief Stores short-term target memory for AI entities.
 *
 * Purpose:
 *   - Lets monsters remember the player's last known position after
 *     line of sight is broken.
 *   - Supports Alerted -> Chase -> Disengage behavior.
 */
namespace ECS
{
    struct AIMemoryComponent
    {
        bool alerted = false;

        float lastKnownX = 0.0f;
        float lastKnownY = 0.0f;

        float timeSinceLastSeen = 0.0f;
        float maxMemoryTime = 1.5f;
    };
}

ECS_REQUIRE_NAMESPACE(AIMemoryComponent);