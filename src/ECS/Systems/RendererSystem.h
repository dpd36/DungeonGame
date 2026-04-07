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
     * @brief ECS rendering system for tilemaps + sprite entities.
     *
     * OVERVIEW
     * --------
     * RendererSystem draws:
     *   1. WorldGrid tilemap chunks (background)
     *   2. Sprite entities (foreground)
     *
     * RESPONSIBILITIES
     * ----------------
     * • Apply camera transform to all world-space positions
     * • Render tilemaps using TileRenderer (tileset resolved internally)
     * • Render sprites using SpriteComponent + TransformComponent
     * • Compute source rect from SpriteSheet.frames
     * • Apply scaling, pivot, and feet-offset correction
     *
     * NON‑RESPONSIBILITIES
     * ---------------------
     * • Animation playback (AnimationSystem)
     * • Animation selection (AnimationSelectionSystem)
     * • Texture ownership (TextureManager)
     * • Physics or collision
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

        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float dt) override;

    private:
        Engine::Renderer* m_renderer     = nullptr;
        Engine::Camera*   m_camera       = nullptr;
        WorldGrid*        m_world        = nullptr;
        TileRenderer*     m_tileRenderer = nullptr;
    };
} // namespace Game
