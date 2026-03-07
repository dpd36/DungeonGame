#pragma once

/**
 * @file GridRenderer.h
 * @brief Renders tile grid lines and chunk boundaries inside the editor viewport.
 *
 * The GridRenderer is responsible for drawing all 2D overlay elements
 * inside the TilemapViewportPanel. It uses ImGui's draw list system
 * to render directly into the viewport region.
 *
 * Features:
 *   - Regular tile grid lines
 *   - Chunk boundaries (every N tiles)
 *   - Theme‑aware colors
 *   - Zoom‑scaled thickness
 *   - Optional viewport culling for performance
 *
 * IMPORTANT:
 *   GridRenderer does NOT know anything about tilemaps, textures,
 *   or world coordinates. It is purely a screen‑space overlay renderer.
 *
 *   All configuration comes from EditorSettings.
 */

#include <imgui.h>
#include "Editor/Settings/EditorSettings.h"

class GridRenderer
{
public:
    GridRenderer() = default;

    /**
     * @brief Draws the grid overlay inside the viewport.
     *
     * Called once per frame by TilemapViewportPanel.
     *
     * @param settings  Reference to persistent editor settings.
     * @param origin    Top‑left screen position of the viewport.
     * @param size      Pixel size of the viewport region.
     */
    void draw(const EditorSettings& settings,
              const ImVec2& origin,
              const ImVec2& size);

private:
    /**
     * @brief Draws regular tile grid lines.
     *
     * Grid spacing is based on tile size (currently 32px) multiplied
     * by the viewport zoom level. Line thickness may also scale with zoom.
     */
    void drawGridLines(const EditorSettings& settings,
                       ImDrawList* drawList,
                       const ImVec2& origin,
                       const ImVec2& size);

    /**
     * @brief Draws chunk boundaries (every N tiles).
     *
     * Chunk boundaries are thicker and use a different color to help
     * visually separate tilemap regions.
     */
    void drawChunkBoundaries(const EditorSettings& settings,
                             ImDrawList* drawList,
                             const ImVec2& origin,
                             const ImVec2& size);

    /**
     * @brief Utility: checks if a line is visible inside the viewport.
     *
     * Used for optional culling to improve performance.
     */
    bool isLineVisible(float pos, float min, float max) const;
};

