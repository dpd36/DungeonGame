#include "Engine/Rendering/Camera.h"

/**
 * ============================================================================
 * @file Camera.cpp
 * @brief 2D world‑space camera used by RendererSystem and TileRenderer.
 *
 * CAMERA COORDINATE CONTRACT
 * --------------------------
 * Internally:
 *   • Camera stores its position as a CENTER point in world space (pixels).
 *
 * Externally (GetX/GetY):
 *   • Camera exposes the TOP‑LEFT corner of the viewport in world space.
 *   • This is the value that RendererSystem and TileRenderer subtract from
 *     world‑space coordinates to convert them into screen‑space.
 *
 * Why this design?
 *   • Game code (CameraSystem) naturally wants to follow the player by
 *     setting the camera CENTER to the player's world position.
 *   • Rendering code needs the TOP‑LEFT to project world → screen.
 *
 * Therefore:
 *   SetCenter(x, y) sets the camera CENTER.
 *   GetX() / GetY() return the TOP‑LEFT = center − half viewport.
 *
 * This keeps camera‑follow logic intuitive and rendering math consistent.
 * ============================================================================
 */


 namespace Engine
 {
    void Camera::SetCenter(float x, float y)
    {
        m_centerX = x;
        m_centerY = y;
    }

    void Camera::SetViewportSize(int width, int height)
    {
        m_viewWidth  = width;
        m_viewHeight = height;
    }

    float Camera::GetX() const
    {
        // world‑space left edge = center − half viewport
        return m_centerX - (m_viewWidth * 0.5f);
    }

    float Camera::GetY() const
    {
        // world‑space top edge = center − half viewport
        return m_centerY - (m_viewHeight * 0.5f);
    }

    void Camera::ClampToWorld(int worldWidthPx, int worldHeightPx)
    {
        const float halfW = m_viewWidth  * 0.5f;
        const float halfH = m_viewHeight * 0.5f;

        // Clamp horizontally
        if (worldWidthPx > m_viewWidth)
        {
            if (m_centerX < halfW) m_centerX = halfW;
            if (m_centerX > worldWidthPx - halfW) m_centerX = worldWidthPx - halfW;
        }

        // Clamp vertically
        if (worldHeightPx > m_viewHeight)
        {
            if (m_centerY < halfH) m_centerY = halfH;
            if (m_centerY > worldHeightPx - halfH) m_centerY = worldHeightPx - halfH;
        }
    }
} // namespace Engine
