/**
 * @file ToolsPanel.cpp
 * @brief Implements the editor's tools/settings sidebar.
 *
 * This panel exposes editor-wide configuration options:
 *   - Grid rendering settings
 *   - Theme settings
 *   - Viewport settings
 *   - Performance toggles
 *
 * IMPORTANT:
 *   The window title **must match exactly** the name used in the
 *   ImGui layout .ini file ("Tools"). This ensures the panel docks
 *   correctly and does not spawn in the top-left corner.
 */

#include "ToolsPanel.h"
#include "Editor/EditorApp.h"
#include "Editor/Settings/EditorSettings.h"

#include <imgui.h>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
ToolsPanel::ToolsPanel(EditorApp& app)
    : app(app)
{
}

/* -------------------------------------------------------------
   Draw Tools Panel
   Called every frame. Displays editor configuration controls.
------------------------------------------------------------- */
void ToolsPanel::draw()
{
    // IMPORTANT:
    // Window name must match the name used in layout .ini files.
    // app.getPanelWindowFlags() locks/unlocks movement based on
    // whether the editor is in layout-edit mode.
    ImGui::Begin("Tools", nullptr, 0);

    auto& settings = app.getSettings();

    /* ---------------------------------------------------------
       GRID SETTINGS
       Controls for grid visibility, color, thickness, and chunks.
    --------------------------------------------------------- */
    if (ImGui::CollapsingHeader("Grid"))
    {
        ImGui::Checkbox("Show Grid", &settings.grid.showGrid);
        ImGui::ColorEdit4("Grid Color", (float*)&settings.grid.gridColor);
        ImGui::SliderFloat("Grid Thickness", &settings.grid.gridThickness, 0.5f, 4.0f);

        ImGui::Separator();

        ImGui::Checkbox("Show Chunk Boundaries", &settings.grid.showChunkBoundaries);
        ImGui::ColorEdit4("Chunk Color", (float*)&settings.grid.chunkColor);
        ImGui::SliderInt("Chunk Size", &settings.grid.chunkSize, 4, 64);

        ImGui::Separator();

        ImGui::Checkbox("Zoom Affects Thickness", &settings.grid.zoomAffectsThickness);
    }

    /* ---------------------------------------------------------
       THEME SETTINGS
       Controls for editor theme and grid color presets.
    --------------------------------------------------------- */
    if (ImGui::CollapsingHeader("Theme"))
    {
        bool dark  = (settings.theme.themeName == "dark");
        bool light = (settings.theme.themeName == "light");

        if (ImGui::RadioButton("Dark Theme", dark))
            settings.theme.themeName = "dark";

        if (ImGui::RadioButton("Light Theme", light))
            settings.theme.themeName = "light";

        ImGui::ColorEdit4("Light Grid Color", (float*)&settings.theme.gridColorLight);
        ImGui::ColorEdit4("Dark Grid Color",  (float*)&settings.theme.gridColorDark);
    }

    /* ---------------------------------------------------------
       VIEWPORT SETTINGS
       Controls for zoom and viewport behavior.
    --------------------------------------------------------- */
    if (ImGui::CollapsingHeader("Viewport"))
    {
        ImGui::SliderFloat("Zoom", &settings.viewport.zoom, 0.25f, 4.0f);
    }

    /* ---------------------------------------------------------
       PERFORMANCE SETTINGS
       Controls for grid culling and caching.
    --------------------------------------------------------- */
    if (ImGui::CollapsingHeader("Performance"))
    {
        ImGui::Checkbox("Cull Offscreen Grid Lines", &settings.performance.cullOffscreenGridLines);
        ImGui::Checkbox("Cache Grid Lines", &settings.performance.cacheGridLines);
    }

    ImGui::End();
}

