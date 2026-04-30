#pragma once

#include "ECS/System.h"
#include "ECS/Entity.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "Game/World/Tilemap.h"
#include "Game/World/RoomGraph.h"
#include "Game/World/WorldGrid.h"
#include "Engine/Rendering/Renderer.h"

class Camera;

/**
 * @file CameraSystem.h
 * @brief Positions the camera based on the *local* player's Transform.
 *
 * Behavior:
 *   - Finds the entity with PlayerTag.isLocal == true.
 *   - Reads its TransformComponent.x/y.
 *   - Centers the Camera on that world position.
 *
 * Multiplayer:
 *   - Only the local player's Transform controls the camera.
 *
 * Single-player:
 *   - The single player entity has isLocal = true, so behavior is identical.
 *
 * This system does NOT:
 *   - Move entities
 *   - Handle zoom, shake, smoothing, or interpolation
 *   - Modify any components
 *
 * Execution order:
 *   - Should run AFTER movement/physics systems (so camera follows updated positions)
 *   - Should run BEFORE RenderSystem (so renderer uses correct camera transform)
 */

namespace Engine { class Camera; } 

namespace Game
{
    class CameraSystem : public ECS::System
    {
    public:
            CameraSystem(Game::Tilemap* tilemap, float screenWidth, float screenHeight)
            : ECS::System(ECS::SystemPhase::Logic)
            , m_tilemap(tilemap)
            , m_screenWidth(screenWidth)
            , m_screenHeight(screenHeight) {}

        /**
         * @brief Assigns the camera instance this system will control.
         */
        void SetCamera(Engine::Camera* camera) { m_camera = camera; }

        void SetViewportSource(Engine::Renderer* r) { m_renderer = r; }

        void SetRoomGraph(Game::RoomGraph* g) { m_roomGraph = g; }

        void SetWorldGrid(Game::WorldGrid* grid) { m_worldGrid = grid; }

        void SetWorldSizePx(int w, int h) { m_worldWidthPx = w; m_worldHeightPx = h; }

        /**
         * @brief Called once per frame by the GameControlLoop.
         *
         * @param registry   Entity registry for active entity queries.
         * @param components Component storage for accessing PlayerTag + Transform.
         * @param deltaTime  Unused (camera is instantaneous).
         */
        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float deltaTime) override;

    private:
        Engine::Camera* m_camera = nullptr; ///< Camera to be positioned each frame.
        Game::Tilemap* m_tilemap;
        Engine::Renderer* m_renderer = nullptr;
        Game::RoomGraph* m_roomGraph = nullptr;
        Game::WorldGrid* m_worldGrid = nullptr;
        float    m_screenWidth;
        float    m_screenHeight;
        int      m_worldWidthPx  = 0;
        int      m_worldHeightPx = 0;
    
        // Smooth camera room transition state.
        // CameraSystem owns this because camera smoothing is view behavior,
        // not RoomGraph state and not player movement state.
        int   m_lastActiveRoomId = 0;
        bool  m_roomTransitionActive = false;
        float m_roomTransitionTimer = 0.0f;
        float m_roomTransitionDuration = 0.22f;
    
        float m_transitionStartX = 0.0f;
        float m_transitionStartY = 0.0f;
        float m_transitionTargetX = 0.0f;
        float m_transitionTargetY = 0.0f;

    };
} // namespace Game