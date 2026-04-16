#pragma once

#include "ECS/System.h"

// Forward declarations with correct namespaces
namespace Engine
{
    class Renderer;
    class Camera;
}

namespace Game
{
    class WorldGrid;
    class TileRenderer;

    /**
     * ============================================================================
     * @file RendererSystem.h
     * @brief Unified ECS rendering system driven entirely by LayerRegistry.
     *
     * OVERVIEW (SCRUM‑239)
     * --------------------
     * RendererSystem is the *single owner* of the entire render pipeline.
     * All rendering order, visibility, and parallax behavior are determined
     * exclusively by SceneLayerSchema.json via LayerRegistry.
     *
     * Supported layer types:
     *   • Tile      – background, terrain, etc.
     *   • Entity    – sprite entities with SpriteComponent + TransformComponent
     *   • Overlay   – UI‑like world overlays (future expansion)
     *   • Debug     – debug visualization layers
     *
     * RendererSystem performs a single unified pass:
     *
     *      for each layer in LayerRegistry (sorted by order):
     *          if Tile:    TileRenderer::RenderTileLayer(...)
     *          if Entity:  render all sprite entities assigned to this layer
     *          if Overlay: (reserved for future overlay renderer)
     *          if Debug:   DebugOverlay::RenderLayer(...)
     *
     * COORDINATE CONTRACT
     * --------------------
     * • Transform.x / Transform.y = FEET position in WORLD SPACE (pixels)
     * • Camera.GetX/Y()           = CAMERA TOP‑LEFT in WORLD SPACE (pixels)
     * • TileRenderer receives camera top‑left in world space
     *
     * RESPONSIBILITIES
     * ----------------
     * • Apply camera + parallax transform to all world‑space positions
     * • Render tile layers via TileRenderer (per‑layer, not all at once)
     * • Render sprite entities in deterministic LayerRegistry order
     * • Apply scaling, pivot, and feet‑offset correction
     * • Integrate debug layers as first‑class layers
     *
     * NON‑RESPONSIBILITIES
     * ---------------------
     * • Animation playback (AnimationSystem)
     * • Animation selection (AnimationSelectionSystem)
     * • Texture ownership (TextureManager)
     * • Physics or collision
     * • TilemapSystem rendering (removed in SCRUM‑239)
     *
     * ============================================================================
     */
    class RendererSystem : public ECS::System
    {
    public:
        RendererSystem()
            : ECS::System(ECS::SystemPhase::Render)
        {}

        RendererSystem(Engine::Renderer* renderer,
                       Engine::Camera* camera,
                       WorldGrid* world,
                       TileRenderer* tileRenderer)
            : ECS::System(ECS::SystemPhase::Render)
            , m_renderer(renderer)
            , m_camera(camera)
            , m_world(world)
            , m_tileRenderer(tileRenderer)
        {}

        // Dependency injection
        void SetRenderer(Engine::Renderer* r)      { m_renderer = r; }
        void SetCamera(Engine::Camera* c)          { m_camera = c; }
        void SetWorld(WorldGrid* w)                { m_world = w; }
        void SetTileRenderer(TileRenderer* tr)     { m_tileRenderer = tr; }

        /**
         * @brief Main render entry point.
         *
         * Executes the unified layer‑driven pipeline:
         *   1. Query LayerRegistry for ordered layers
         *   2. Render each layer according to its type
         *   3. Apply camera + parallax transform
         *   4. Render tiles, entities, overlays, and debug layers
         */
        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float dt) override;

        /**
         * @brief UI Rendering API
         *
         * Called by UIManager/UIScreens to render UI elements.
         * Screens access the Renderer to draw their own UI elements
         * to screen space (not world space).
         */
        Engine::Renderer* GetRenderer() const { return m_renderer; }

    private:
        Engine::Renderer* m_renderer     = nullptr;
        Engine::Camera*   m_camera       = nullptr;
        WorldGrid*        m_world        = nullptr;
        TileRenderer*     m_tileRenderer = nullptr;
    };
} // namespace Game