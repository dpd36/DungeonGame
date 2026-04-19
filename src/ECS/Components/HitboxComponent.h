#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file HitboxComponent.h
 * @brief Defines an attack volume used for melee/ranged combat.
 */

namespace ECS
{
    struct HitboxComponent
    {
        // Local offset from the owner's Transform position
        float offsetX = 0.0f;
        float offsetY = 0.0f;

        // Size of the hitbox in world units
        float width  = 0.0f;
        float height = 0.0f;

        // Damage dealt on hit
        int damage = 0;

        // Knockback direction + strength
        float knockbackX = 0.0f;
        float knockbackY = 0.0f;
        float knockbackStrength = 0.0f;

        // Whether this hitbox is currently active
        bool active = false;

        // Team/faction ID (0 = player, 1 = enemy, etc.)
        int team = 0;

        // Lifetime countdown (seconds). 0 = infinite.
        float lifetime = 0.0f;

        // If true, hitbox deactivates after hitting one target
        bool singleHit = false;

        // Prevents multi-hit attacks from hitting every frame
        float hitCooldown = 0.0f;

        // If true, this hitbox has already been blocked during the current swing
        // and should not reactivate until the attack state ends.
        bool blockedThisSwing = false;

        int activeStartFrame = -1;   // inclusive; -1 = disabled
        int activeEndFrame   = -1;   // inclusive; -1 = disabled

        float hitstopOnHit   = 0.0f; // seconds of gameplay pause on successful hit
    };
}

ECS_REQUIRE_NAMESPACE(HitboxComponent);