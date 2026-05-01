#include "CameraSystem.h"
#include "Engine/Rendering/Camera.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"

#include <algorithm>
#include <cmath>

/**
 * @brief Updates the camera position based on the local player's Transform.
 *
 * This method:
 *   - Iterates over active entity IDs.
 *   - Finds the entity with PlayerTag.isLocal == true.
 *   - Reads its TransformComponent.
 *   - Centers the camera on that world position.
 *
 * Notes:
 *   - Only one local player should exist; loop breaks after finding it.
 *   - Performs no smoothing or interpolation.
 */
namespace Game
{
    namespace
    {
        constexpr int kZLayerStrideTiles = 200;
    }

    void CameraSystem::Update(ECS::EntityRegistry& registry,
                            ECS::ComponentManager& components,
                            float deltaTime)
    {
        if (!m_camera)
        {
            DebugOverlay::Get().LogError(
                "camera",
                "CameraSystem::Update - m_camera is NULL. "
                "Ensure SetCamera(&camera) was called in GameControlLoop::Init()."
            );
            return;
        }

        // ---------------------------------------------------------
        // Keep camera viewport in LOGICAL world space, not physical window size
        // ---------------------------------------------------------
        const int w = m_renderer->GetLogicalWidth();
        const int h = m_renderer->GetLogicalHeight();
        m_camera->SetViewportSize(w, h);

        // ---------------------------------------------------------
        // Base world size. This is the full fallback world bounds.
        // If RoomGraph is available, these will be replaced by the
        // active room bounds after the player is found.
        // ---------------------------------------------------------
        float worldW = (m_worldWidthPx > 0)
            ? static_cast<float>(m_worldWidthPx)
            : static_cast<float>(m_tilemap->GetWidth() * m_tilemap->GetTileWidth());

        float worldH = (m_worldHeightPx > 0)
            ? static_cast<float>(m_worldHeightPx)
            : static_cast<float>(m_tilemap->GetHeight() * m_tilemap->GetTileHeight());

        float roomMinX = 0.0f;
        float roomMinY = 0.0f;

        const float viewW  = static_cast<float>(m_camera->GetViewportWidth());
        const float viewH  = static_cast<float>(m_camera->GetViewportHeight());

        const float halfW  = viewW * 0.5f;
        const float halfH  = viewH * 0.5f;

        // ---------------------------------------------------------
        // 1. Find the local player
        // ---------------------------------------------------------
        ECS::Entity player{0};
        bool found = false;

        for (auto id : registry.GetActiveIDs())
        {
            ECS::Entity e{id};

            if (!registry.IsAlive(e))
                continue;

            if (!components.Has<ECS::PlayerTag>(e))
                continue;

            const auto& tag = components.Get<ECS::PlayerTag>(e);
            if (!tag.isLocal)
                continue;

            player = e;
            found = true;
            break;
        }

        // ---------------------------------------------------------
        // Helper lambda: calculate a safe camera center with small-world handling
        // ---------------------------------------------------------
        auto calculateSafeCenter = [&](float desiredCenterX,
                                       float desiredCenterY,
                                       float& outX,
                                       float& outY)
        {
            outX = desiredCenterX;
            outY = desiredCenterY;
        
            // If world is smaller than viewport in a dimension,
            // lock to world center in that dimension.
            if (worldW <= viewW)
            {
                outX = roomMinX + (worldW * 0.5f);
            }
            else
            {
                outX = std::clamp(outX, roomMinX + halfW, roomMinX + worldW - halfW);
            }
        
            if (worldH <= viewH)
            {
                outY = roomMinY + (worldH * 0.5f);
            }
            else
            {
                outY = std::clamp(outY, roomMinY + halfH, roomMinY + worldH - halfH);
            }
        };
        
        // ---------------------------------------------------------
        // Helper lambda: smoothstep easing for room camera transitions
        // ---------------------------------------------------------
        auto smoothStep = [](float t)
        {
            t = std::clamp(t, 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        };

        // ---------------------------------------------------------
        // 2. If no player found, keep camera on current center (don't snap to world center)
        // ---------------------------------------------------------
        if (!found)
        {
            float safeX = 0.0f;
            float safeY = 0.0f;
        
            calculateSafeCenter(m_camera->GetCenterX(),
                                m_camera->GetCenterY(),
                                safeX,
                                safeY);
        
            m_camera->SetCenter(safeX, safeY);
            return;
        }

        // ---------------------------------------------------------
        // 3. Read player's transform
        // ---------------------------------------------------------
        auto& transform = components.Get<ECS::TransformComponent>(player);

        const Game::WorldNode* activeNode = nullptr;
        if (m_roomGraph && !m_roomGraph->IsEmpty())
            activeNode = m_roomGraph->GetActiveNode();

        if (activeNode && m_worldGrid)
        {
            const Game::Tilemap* activeMap =
                m_worldGrid->GetTilemapForNode(*activeNode);

            if (activeMap &&
                activeMap->GetTileWidth() > 0 &&
                activeMap->GetTileHeight() > 0)
            {
                const float roomWorldMinX = static_cast<float>(activeMap->worldX);

                roomMinX = roomWorldMinX;
                roomMinY = static_cast<float>(activeMap->worldY);

                worldW =
                    static_cast<float>(activeMap->GetWidth() *
                                       activeMap->GetTileWidth());

                worldH =
                    static_cast<float>(activeMap->GetHeight() *
                                       activeMap->GetTileHeight());

                if (activeNode->worldTileZ != 0)
                {
                    const float zLayerX =
                        static_cast<float>(activeNode->worldTileZ *
                                           kZLayerStrideTiles *
                                           activeMap->GetTileWidth());

                    roomMinX = zLayerX;
                }
            }
        }

    float desiredCenterX = transform.x;
    float desiredCenterY = transform.y;

    if (activeNode && activeNode->worldTileZ != 0 &&
        m_worldGrid && m_tilemap && m_tilemap->GetTileWidth() > 0)
    {
        const Game::Tilemap* activeMap = m_worldGrid->GetTilemapForNode(*activeNode);
        if (activeMap)
        {
            const float roomWorldMinX = static_cast<float>(activeMap->worldX);
            const float localX = transform.x - roomWorldMinX;
            desiredCenterX = roomMinX + localX;
            desiredCenterY = transform.y;
        }
    }
    
    float targetX = 0.0f;
    float targetY = 0.0f;
    
    calculateSafeCenter(desiredCenterX,
                        desiredCenterY,
                        targetX,
                        targetY);
    
    // ---------------------------------------------------------
    // Detect active room change.
    // RoomTransitionSystem owns changing the active RoomGraph node.
    // CameraSystem only reacts visually when that active node changes.
    // ---------------------------------------------------------
    int activeRoomId = 0;
    if (m_roomGraph && !m_roomGraph->IsEmpty())
    {
        activeRoomId = m_roomGraph->GetActiveNodeId();
    }
    
    if (activeRoomId != 0 && activeRoomId != m_lastActiveRoomId)
    {
        m_lastActiveRoomId = activeRoomId;
    
        m_roomTransitionActive = true;
        m_roomTransitionTimer = 0.0f;
    
        m_transitionStartX = m_camera->GetCenterX();
        m_transitionStartY = m_camera->GetCenterY();
    
        m_transitionTargetX = targetX;
        m_transitionTargetY = targetY;
    }
    
    // ---------------------------------------------------------
    // Smooth camera transition between room centers.
    // After the transition finishes, return to normal player follow.
    // ---------------------------------------------------------
    if (m_roomTransitionActive)
    {
        m_roomTransitionTimer += deltaTime;
    
        const float duration =
            (m_roomTransitionDuration > 0.0f)
                ? m_roomTransitionDuration
                : 0.01f;
    
        const float t = smoothStep(m_roomTransitionTimer / duration);
    
        const float cx =
            m_transitionStartX +
            (m_transitionTargetX - m_transitionStartX) * t;
    
        const float cy =
            m_transitionStartY +
            (m_transitionTargetY - m_transitionStartY) * t;
    
        m_camera->SetCenter(cx, cy);
    
        if (m_roomTransitionTimer >= duration)
        {
            m_roomTransitionActive = false;
            m_camera->SetCenter(targetX, targetY);
        }
    
        return;
    }
    
    m_camera->SetCenter(targetX, targetY);
    }
} // namespace Game