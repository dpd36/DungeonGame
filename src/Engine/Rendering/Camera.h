#pragma once

/**
 * ============================================================================
 * @file Camera.h
 * @brief 2D world‑space camera used by RendererSystem and gameplay systems.
 *
 * OVERVIEW
 * --------
 * Camera stores a world‑space center position and a viewport size (screen
 * resolution). RendererSystem uses the camera to convert world coordinates
 * into screen coordinates by subtracting the camera’s top‑left offset.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store world‑space center position
 * • Store viewport dimensions
 * • Convert world → screen coordinates
 * • Provide top‑left offset for rendering
 * • Optionally clamp camera to world bounds
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Rendering (RendererSystem handles that)
 * • Zoom, shake, smoothing (future‑ready)
 * • Entity following logic (gameplay layer)
 *
 * FUTURE EXTENSIONS
 * -----------------
 * • Zoom factor
 * • Camera shake
 * • Smooth follow (lerp)
 * • Parallax layers
 *
 * ============================================================================
 */
namespace Engine
{
    class Camera
    {
    public:
        Camera() = default;
        virtual ~Camera() = default;

        // ---------------------------------------------------------------------
        // Position (world‑space center)
        // ---------------------------------------------------------------------
        void SetCenter(float x, float y);
        void SetPosition(float x, float y) { SetCenter(x, y); }

        float GetCenterX() const { return m_centerX; }
        float GetCenterY() const { return m_centerY; }

        // ---------------------------------------------------------------------
        // Derived offsets (world‑space top‑left)
        // ---------------------------------------------------------------------
        float GetX() const;  ///< world‑space left edge of the viewport
        float GetY() const;  ///< world‑space top edge of the viewport

        // ---------------------------------------------------------------------
        // Viewport (screen resolution)
        // ---------------------------------------------------------------------
        void SetViewportSize(int width, int height);

        int GetViewportWidth()  const { return m_viewWidth; }
        int GetViewportHeight() const { return m_viewHeight; }

        // ---------------------------------------------------------------------
        // Helpers
        // ---------------------------------------------------------------------
        float WorldToScreenX(float worldX) const { return worldX - GetX(); }
        float WorldToScreenY(float worldY) const { return worldY - GetY(); }

        /**
         * @brief Clamp camera center to world bounds.
         *
         * @param worldWidthPx  Total world width in pixels
         * @param worldHeightPx Total world height in pixels
         *
         * Behavior:
         *   • Prevents camera from showing outside the world
         *   • No effect if world is smaller than the viewport
         */
        void ClampToWorld(int worldWidthPx, int worldHeightPx);

    private:
        float m_centerX = 0.0f;  ///< world‑space camera center X
        float m_centerY = 0.0f;  ///< world‑space camera center Y

        int m_viewWidth  = 1280; ///< viewport width in pixels
        int m_viewHeight = 720;  ///< viewport height in pixels
    };
} // namespace Engine