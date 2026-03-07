/**
 * @file TilemapViewportPanel.cpp
 * @brief Implements the tilemap viewport panel.
 *
 * This panel displays the main editing viewport for the tilemap.
 * Responsibilities:
 *   - Provide a dockable ImGui window for the viewport
 *   - Expose a drawing region for the GridRenderer
 *   - Render grid overlays based on editor settings
 *
 * IMPORTANT:
 *   The window title **must match exactly** the name used in the
 *   saved ImGui layout (.ini). This ensures the viewport docks
 *   correctly and does not spawn in the top-left corner.
 */

#include "TilemapViewportPanel.h"
#include "Editor/EditorApp.h"
#include "Editor/Grid/GridRenderer.h"
#include "Editor/Settings/EditorSettings.h"

#include <imgui.h>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
TilemapViewportPanel::TilemapViewportPanel(EditorApp& app)
    : app(app)
{
}

/* -------------------------------------------------------------
   Draw tilemap viewport
   Called every frame. Provides a dockable window containing the
   tilemap editing viewport and grid overlay.
------------------------------------------------------------- */
void TilemapViewportPanel::draw()
{
    // IMPORTANT:
    // Window name must match the name used in layout .ini files.
    // "Tilemap Viewport" (with a space) is the canonical name.
    ImGui::Begin("Tilemap Viewport", nullptr, 0);

    // Position and size of the viewport region inside the window
    ImVec2 viewportPos  = ImGui::GetCursorScreenPos();
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();

    // Reserve the viewport area (invisible button = interaction blocker)
    ImGui::InvisibleButton("viewport_bg", viewportSize);

    // Access editor settings and grid renderer
    auto& settings = app.getSettings();
    auto& grid     = app.getGridRenderer();

    // Draw grid overlay (snap lines, chunk boundaries, etc.)
    grid.draw(settings, viewportPos, viewportSize);

    ImGui::End();
}
