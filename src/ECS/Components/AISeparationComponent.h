#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * ============================================================================
 * @file AISeparationComponent.h
 * @brief Optional tuning component for soft enemy-to-enemy separation.
 *
 * OVERVIEW
 * --------
 * AISeparationComponent controls how strongly an AI entity tries to avoid
 * crowding nearby AI entities.
 *
 * This is NOT hard collision. It is a soft movement bias used to prevent
 * enemies from stacking, shoving, or jittering while chasing/patrolling.
 *
 * If an AI entity does not have this component, AISeparationSystem uses
 * safe default values.
 *
 * RESPONSIBILITIES:
 *   • Store separation radius
 *   • Store separation strength
 *   • Store vertical tolerance for same-platform separation
 *
 * NON-RESPONSIBILITIES:
 *   • Terrain collision
 *   • Player collision
 *   • Knockback
 *   • Damage/combat resolution
 *
 * ============================================================================
 */

namespace ECS
{
    struct AISeparationComponent
    {
        /**
         * @brief Horizontal spacing radius in pixels.
         *
         * Nearby AI entities closer than this distance will apply soft separation.
         */
        float radius = 28.0f;

        /**
         * @brief Maximum velocity bias applied by separation.
         *
         * This should remain small so enemies do not look like they are being
         * shoved or launched.
         */
        float strength = 35.0f;

        /**
         * @brief Maximum vertical difference allowed for separation.
         *
         * Prevents enemies on different platforms from affecting each other.
         */
        float verticalTolerance = 24.0f;
    };
}

ECS_REQUIRE_NAMESPACE(AISeparationComponent);