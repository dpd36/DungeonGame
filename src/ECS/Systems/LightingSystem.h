#pragma once

/**
 * ============================================================================
 * @file LightingSystem.h
 * @brief Populates the runtime Lightmap from ECS light source entities.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * LightingSystem is responsible for:
 *   • Reading light-emitting entities (LightSourceComponent)
 *   • Converting world-space positions to tile/lightmap coordinates
 *   • Writing light intensity values into Game::Lightmap
 *
 * It does NOT:
 *   • Perform any rendering (RendererSystem handles that)
 *   • Store persistent lighting data (Lightmap owns that)
 *   • Modify ECS transforms or physics
 *   • Draw debug visuals
 *
 * LIGHTING MODEL (PHASE 1)
 * -------------------------
 * This system implements a simple radial lighting model:
 *
 *   - Each light contributes within a circular radius (in tile units)
 *   - Light intensity falls off with distance from the source
 *   - Contributions from multiple lights are additive
 *   - Final light values are clamped to [0.0f, 1.0f]
 *
 * FALLBACK BEHAVIOR
 * -----------------
 * - If no lightmap is assigned → system performs no work
 * - If no light sources exist → lightmap remains at ambient value
 *
 * COORDINATE SPACE
 * ----------------
 * - TransformComponent is in world space (pixels)
 * - Lightmap is indexed in tile space
 * - Conversion:
 *       tileX = floor(worldX / tileWidth)
 *       tileY = floor(worldY / tileHeight)
 *
 * EXECUTION ORDER (recommended)
 * -----------------------------
 *   1. World update / ECS simulation
 *   2. LightingSystem      ← populates Lightmap
 *   3. RendererSystem      ← consumes Lightmap
 *
 * DESIGN CONSTRAINTS
 * ------------------
 * - No dependency on Engine/Rendering
 * - No dependency on SDL
 * - No side effects outside Lightmap
 *
 * ============================================================================
 */

#include "ECS/System.h"

namespace Game
{
    class Lightmap;
}

namespace ECS
{
    class EntityRegistry;
    class ComponentManager;

    /**
     * @brief Populates the runtime Lightmap from ECS light source entities.
     *
     * LightingSystem calculates light values only.
     *
     * It does NOT:
     *   - Render lighting
     *   - Include SDL
     *   - Call renderer APIs
     *   - Draw debug overlays
     */
    class LightingSystem : public System
    {
    public:
        LightingSystem()
            : System(SystemPhase::Render)
        {}

        void SetLightmap(Game::Lightmap* lightmap);
        void SetAmbientLight(float ambientLight);
        void SetTileSize(int tileWidth, int tileHeight);

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        static float Clamp01(float value);
        static float ApplyFalloff(float normalizedDistance, float falloff);

    private:
        Game::Lightmap* m_lightmap = nullptr;

        float m_ambientLight = 0.2f;

        int m_tileWidth = 16;
        int m_tileHeight = 16;
    };
}