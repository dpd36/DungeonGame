#include "Engine/Rendering/Camera.h"

/**
 * ============================================================================
 * @file Camera.cpp
 * @brief Implementation of the 2D world‑space camera.
 *
 * Camera computes the world‑space top‑left offset used by RendererSystem to
 * convert world coordinates into screen coordinates.
 *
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
