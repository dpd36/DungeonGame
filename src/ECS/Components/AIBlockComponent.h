#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file AIBlockComponent.h
 * @brief Stores shield-block behavior data for AI-controlled entities.
 *
 * Purpose:
 *   - Enables shield users to react to incoming player attacks.
 *   - Tracks whether the entity can currently block, how long blocking lasts,
 *     and how long before block may be used again.
 *
 * Notes:
 *   - This component contains both authored tuning values and runtime timers.
 *   - DamageSystem is responsible for respecting an active block.
 *   - AI / behavior tree logic is responsible for entering Block state.
 */
namespace ECS
{
    struct AIBlockComponent
    {
        bool canBlock = false;

        float blockChance = 0.0f;
        float blockCooldown = 0.0f;
        float blockDuration = 0.0f;
        float minReactionTime = 0.0f;

        // Runtime state
        float cooldownTimer = 0.0f;
        float activeTimer = 0.0f;
        float impactAnimTimer = 0.0f;
        bool justStartedBlock = false;
    };
}

ECS_REQUIRE_NAMESPACE(AIBlockComponent);