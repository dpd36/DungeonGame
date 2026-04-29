#include "CameraSystem.h"
#include "Engine/Rendering/Camera.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"

#include <algorithm>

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
    void CameraSystem::Update(ECS::EntityRegistry& registry,
                            ECS::ComponentManager& components,
                            float /*deltaTime*/)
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
        // Helper lambda: safely set camera center with small-world handling
        // ---------------------------------------------------------
        auto setSafeCenter = [&](float desiredCenterX, float desiredCenterY)
        {
            float cx = desiredCenterX;
            float cy = desiredCenterY;

            // If world is smaller than viewport in a dimension,
            // just lock to world center in that dimension (no clamp).
            if (worldW <= viewW)
            {
                cx = roomMinX + (worldW * 0.5f);
            }
            else
            {
                cx = std::clamp(cx, roomMinX + halfW, roomMinX + worldW - halfW);
            }

            if (worldH <= viewH)
            {
                cy = roomMinY + (worldH * 0.5f);
            }
            else
            {
                cy = std::clamp(cy, roomMinY + halfH, roomMinY + worldH - halfH);
            }

            m_camera->SetCenter(cx, cy);
        };

        // ---------------------------------------------------------
        // 2. If no player found, keep camera on current center (don't snap to world center)
        // ---------------------------------------------------------
        if (!found)
        {
            setSafeCenter(m_camera->GetCenterX(), m_camera->GetCenterY());
            return;
        }

        // ---------------------------------------------------------
        // 3. Read player's transform
        // ---------------------------------------------------------
        auto& transform = components.Get<ECS::TransformComponent>(player);

        // ---------------------------------------------------------
        // 4. Update active RoomGraph node from player position
        // ---------------------------------------------------------
        if (m_roomGraph && !m_roomGraph->IsEmpty() &&
            m_tilemap->GetTileWidth() > 0 &&
            m_tilemap->GetTileHeight() > 0)
        {
            const int playerTileX =
                static_cast<int>(transform.x) / m_tilemap->GetTileWidth();

            const int playerTileY =
                static_cast<int>(transform.y) / m_tilemap->GetTileHeight();

            if (const Game::WorldNode* containingNode =
                    m_roomGraph->FindNodeContainingTile(playerTileX, playerTileY))
            {
                m_roomGraph->SetActiveNode(containingNode->nodeId);

                roomMinX =
                    static_cast<float>(containingNode->worldTileX *
                                       m_tilemap->GetTileWidth());

                roomMinY =
                    static_cast<float>(containingNode->worldTileY *
                                       m_tilemap->GetTileHeight());

                worldW =
                    static_cast<float>(containingNode->widthTiles *
                                       m_tilemap->GetTileWidth());

                worldH =
                    static_cast<float>(containingNode->heightTiles *
                                       m_tilemap->GetTileHeight());
            }
        }

        const float desiredCenterX = transform.x;
        const float desiredCenterY = transform.y;

        setSafeCenter(desiredCenterX, desiredCenterY);
    }
} // namespace Game