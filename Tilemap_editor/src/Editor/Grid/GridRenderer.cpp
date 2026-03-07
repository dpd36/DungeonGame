/**
 * @file GridRenderer.cpp
 * @brief Implements grid and chunk boundary rendering for the Tilemap Editor.
 *
 * The GridRenderer is responsible for drawing:
 *   - Regular tile grid lines
 *   - Chunk boundaries (every N tiles)
 *
 * It uses ImGui's draw list system to render overlays inside the
 * TilemapViewportPanel. All rendering is purely 2D and screen‑space.
 */

#include "GridRenderer.h"
#include <cmath>

/* -------------------------------------------------------------
   Public draw entry point
   -------------------------------------------------------------
   Called once per frame by TilemapViewportPanel.

   @param settings  EditorSettings containing grid/theme/viewport data
   @param origin    Top‑left corner of the viewport region
   @param size      Size of the viewport region
------------------------------------------------------------- */
void GridRenderer::draw(const EditorSettings& settings,
                        const ImVec2& origin,
                        const ImVec2& size)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList)
        return;

    // Draw regular grid lines
    if (settings.grid.showGrid)
        drawGridLines(settings, drawList, origin, size);

    // Draw chunk boundaries (thicker, colored differently)
    if (settings.grid.showChunkBoundaries)
        drawChunkBoundaries(settings, drawList, origin, size);
}

/* -------------------------------------------------------------
   Draw regular tile grid lines
   -------------------------------------------------------------
   Grid lines are spaced based on tile size and zoom level.

   TODO:
     - Replace hardcoded 32px tile size with actual tilemap metadata.
------------------------------------------------------------- */
void GridRenderer::drawGridLines(const EditorSettings& settings,
                                 ImDrawList* drawList,
                                 const ImVec2& origin,
                                 const ImVec2& size)
{
    const float zoom  = settings.viewport.zoom;
    const float tileW = 32.0f * zoom;   // TODO: replace with actual tile width
    const float tileH = 32.0f * zoom;   // TODO: replace with actual tile height

    // Line thickness may scale with zoom
    const float thickness = settings.grid.zoomAffectsThickness
        ? settings.grid.gridThickness * zoom
        : settings.grid.gridThickness;

    const ImColor color = settings.grid.gridColor;

    // Viewport bounds
    const float x0 = origin.x;
    const float y0 = origin.y;
    const float x1 = origin.x + size.x;
    const float y1 = origin.y + size.y;

    // Number of lines needed to cover the viewport
    const int verticalLines   = static_cast<int>(size.x / tileW) + 2;
    const int horizontalLines = static_cast<int>(size.y / tileH) + 2;

    // Vertical grid lines
    for (int i = 0; i < verticalLines; ++i)
    {
        float x = x0 + i * tileW;

        if (settings.performance.cullOffscreenGridLines &&
            !isLineVisible(x, x0, x1))
            continue;

        drawList->AddLine(ImVec2(x, y0), ImVec2(x, y1), color, thickness);
    }

    // Horizontal grid lines
    for (int j = 0; j < horizontalLines; ++j)
    {
        float y = y0 + j * tileH;

        if (settings.performance.cullOffscreenGridLines &&
            !isLineVisible(y, y0, y1))
            continue;

        drawList->AddLine(ImVec2(x0, y), ImVec2(x1, y), color, thickness);
    }
}

/* -------------------------------------------------------------
   Draw chunk boundaries (every N tiles)
   -------------------------------------------------------------
   Chunk boundaries are thicker and use a different color.
------------------------------------------------------------- */
void GridRenderer::drawChunkBoundaries(const EditorSettings& settings,
                                       ImDrawList* drawList,
                                       const ImVec2& origin,
                                       const ImVec2& size)
{
    const float zoom  = settings.viewport.zoom;
    const float tileW = 32.0f * zoom;   // TODO: replace with actual tile width
    const float tileH = 32.0f * zoom;   // TODO: replace with actual tile height

    const int   chunkSize = settings.grid.chunkSize;
    const float chunkW    = tileW * chunkSize;
    const float chunkH    = tileH * chunkSize;

    // Chunk boundaries are thicker than regular grid lines
    const float thickness = (settings.grid.zoomAffectsThickness
        ? settings.grid.gridThickness * zoom
        : settings.grid.gridThickness) * 1.5f;

    const ImColor color = settings.grid.chunkColor;

    // Viewport bounds
    const float x0 = origin.x;
    const float y0 = origin.y;
    const float x1 = origin.x + size.x;
    const float y1 = origin.y + size.y;

    const int verticalChunks   = static_cast<int>(size.x / chunkW) + 2;
    const int horizontalChunks = static_cast<int>(size.y / chunkH) + 2;

    // Vertical chunk boundaries
    for (int i = 0; i < verticalChunks; ++i)
    {
        float x = x0 + i * chunkW;

        if (settings.performance.cullOffscreenGridLines &&
            !isLineVisible(x, x0, x1))
            continue;

        drawList->AddLine(ImVec2(x, y0), ImVec2(x, y1), color, thickness);
    }

    // Horizontal chunk boundaries
    for (int j = 0; j < horizontalChunks; ++j)
    {
        float y = y0 + j * chunkH;

        if (settings.performance.cullOffscreenGridLines &&
            !isLineVisible(y, y0, y1))
            continue;

        drawList->AddLine(ImVec2(x0, y), ImVec2(x1, y), color, thickness);
    }
}

/* -------------------------------------------------------------
   Utility: check if a line is visible in viewport
------------------------------------------------------------- */
bool GridRenderer::isLineVisible(float pos, float min, float max) const
{
    return pos >= min && pos <= max;
}

