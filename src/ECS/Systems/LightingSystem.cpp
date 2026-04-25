/**
 * ============================================================================
 * @file LightingSystem.cpp
 * @brief Runtime lightmap population via ECS light sources.
 *
 * IMPLEMENTATION NOTES
 * --------------------
 * - Lighting is recomputed every update (no caching yet).
 * - Uses brute-force sampling within each light radius.
 * - Safe for early implementation; can be optimized later.
 *
 * FUTURE EXTENSIONS
 * -----------------
 * - Incremental updates (dirty regions)
 * - RGB lighting instead of scalar intensity
 * - Light occlusion (blocking by tiles)
 * - Soft shadows
 *
 * PERFORMANCE CHARACTERISTICS
 * ---------------------------
 * Complexity per frame:
 *
 *   O(L * R^2)
 *
 *   Where:
 *     L = number of light sources
 *     R = radius in tiles
 *
 * This is acceptable for:
 *   - small to medium number of lights
 *   - early development / debug builds
 *
 * ============================================================================
 */

#include "LightingSystem.h"

#include "ECS/ComponentManager.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/LightSourceComponent.h"
#include "Game/World/Lightmap.h"

#include <algorithm>
#include <cmath>

namespace ECS
{
    void LightingSystem::SetLightmap(Game::Lightmap* lightmap)
    {
        m_lightmap = lightmap;
    }

    void LightingSystem::SetAmbientLight(float ambientLight)
    {
        m_ambientLight = Clamp01(ambientLight);
    }

    void LightingSystem::SetTileSize(int tileWidth, int tileHeight)
    {
        if (tileWidth > 0)
            m_tileWidth = tileWidth;

        if (tileHeight > 0)
            m_tileHeight = tileHeight;
    }

    void LightingSystem::Update(EntityRegistry&,
                                ComponentManager& components,
                                float)
    {
        if (!m_lightmap || m_lightmap->IsEmpty())
            return;

        m_lightmap->Clear(m_ambientLight);

        components.ForEach<LightSourceComponent>(
            [&](Entity e, LightSourceComponent& light)
            {
                if (!light.enabled)
                    return;

                if (!components.Has<TransformComponent>(e))
                    return;

                const auto& transform = components.Get<TransformComponent>(e);

                const int centerTileX =
                    static_cast<int>(std::floor(transform.x / static_cast<float>(m_tileWidth)));

                const int centerTileY =
                    static_cast<int>(std::floor(transform.y / static_cast<float>(m_tileHeight)));

                const int radiusTiles =
                    static_cast<int>(std::ceil(light.radiusTiles));

                if (radiusTiles <= 0 || light.intensity <= 0.0f)
                    return;

                for (int y = centerTileY - radiusTiles; y <= centerTileY + radiusTiles; ++y)
                {
                    for (int x = centerTileX - radiusTiles; x <= centerTileX + radiusTiles; ++x)
                    {
                        if (!m_lightmap->InBounds(x, y))
                            continue;

                        const float dx = static_cast<float>(x - centerTileX);
                        const float dy = static_cast<float>(y - centerTileY);

                        const float distance = std::sqrt(dx * dx + dy * dy);

                        if (distance > light.radiusTiles)
                            continue;

                        const float normalizedDistance = distance / light.radiusTiles;
                        const float falloffValue =
                            ApplyFalloff(normalizedDistance, light.falloff);

                        const float contribution =
                            Clamp01(light.intensity) * falloffValue;

                        m_lightmap->Add(x, y, contribution);
                    }
                }
            }
        );
    }

    float LightingSystem::Clamp01(float value)
    {
        if (value < 0.0f)
            return 0.0f;

        if (value > 1.0f)
            return 1.0f;

        return value;
    }

    float LightingSystem::ApplyFalloff(float normalizedDistance, float falloff)
    {
        const float clampedDistance = Clamp01(normalizedDistance);
        const float base = 1.0f - clampedDistance;

        if (falloff <= 0.0f)
            return base;

        return std::pow(base, falloff);
    }
}