#pragma once

#include "ECS/ComponentNamespaceGuard.h"

#include <string>

/**
 * @file AIRangedComponent.h
 * @brief Stores ranged-attack behavior data for AI-controlled entities.
 *
 * Purpose:
 *   - Enables ranged monsters such as archers, mages, and spitters.
 *   - Defines the valid distance window, cooldown, and projectile type.
 */
namespace ECS
{
    struct AIRangedComponent
    {
        bool canShoot = false;

        float minRange = 80.0f;
        float maxRange = 220.0f;
        float fireCooldown = 1.25f;

        std::string projectileType;

        // Runtime state
        float cooldownTimer = 0.0f;
    };
}

ECS_REQUIRE_NAMESPACE(AIRangedComponent);