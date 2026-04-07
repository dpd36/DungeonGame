#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file HurtboxComponent.h
 * @brief Defines the damage‑receiving volume for an entity.
 *
 * Purpose:
 *   - Used by CombatSystem to detect when a Hitbox overlaps this Hurtbox.
 *   - Pure data: no logic, no timers, no gameplay rules.
 *
 * Design Notes:
 *   - Mirrors HitboxComponent structure for symmetry.
 *   - Supports offset, size, team filtering, and temporary disabling.
 *   - Extensible for armor, elemental resistances, stagger thresholds, etc.
 */

namespace ECS
{
    struct HurtboxComponent
    {
        // Local offset from the owner's Transform position
        float offsetX = 0.0f;
        float offsetY = 0.0f;

        // Size of the hurtbox in world units
        float width  = 0.0f;
        float height = 0.0f;

        // Whether this hurtbox is currently active
        bool active = true;

        // Team/faction ID (0 = player, 1 = enemy, 2 = neutral, etc.)
        int team = 0;

        // Optional: temporary disable timer (e.g., during dodge roll)
        float disableTimer = 0.0f;

        // Optional: damage multiplier (armor, vulnerability, etc.)
        float damageMultiplier = 1.0f;

        // Optional: stagger threshold for advanced combat
        float staggerResistance = 0.0f;
    };
}

ECS_REQUIRE_NAMESPACE(HurtboxComponent);
