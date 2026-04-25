#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file LightSourceComponent.h
 * @brief Data-only component for entities that emit light.
 *
 * LightSourceComponent declares an entity as a light emitter.
 *
 * This component does NOT:
 *   - Calculate lighting
 *   - Modify the lightmap
 *   - Render lighting
 *   - Own textures or renderer state
 *
 * Lighting behavior is handled by LightingSystem.
 */

namespace ECS
{
    struct LightSourceComponent
    {
        /**
         * @brief Radius of the emitted light in tile units.
         */
        float radiusTiles = 6.0f;

        /**
         * @brief Maximum light intensity at the source center.
         *
         * Normalized range: 0.0f to 1.0f.
         */
        float intensity = 1.0f;

        /**
         * @brief Falloff curve exponent.
         *
         * 1.0f = linear falloff.
         * Higher values make the edge dimmer faster.
         */
        float falloff = 1.0f;

        /**
         * @brief Whether this light currently contributes to lighting.
         */
        bool enabled = true;

        /**
         * @brief Whether this light may move or change during gameplay.
         *
         * Static lights can eventually be cached or updated less frequently.
         */
        bool dynamic = true;
    };
}