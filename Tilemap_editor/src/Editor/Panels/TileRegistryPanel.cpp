/**
 * @file TileRegistryPanel.cpp
 * @brief Implements the Tile Registry panel.
 *
 * This panel displays metadata for all registered tiles.
 * It is intentionally simple:
 *   - Reads from TileRegistry
 *   - Displays tile metadata
 *   - Has no internal state
 *
 * IMPORTANT:
 *   The window title **must match exactly** the name used in the
 *   ImGui layout .ini file. This ensures the panel docks correctly
 *   and does not spawn in the top-left corner.
 */

#include "TileRegistryPanel.h"
#include "TileRegistry.h"
#include "Editor/EditorApp.h"

#include <imgui.h>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
TileRegistryPanel::TileRegistryPanel(EditorApp& app)
    : app(app)
{
}

/* -------------------------------------------------------------
   Draw Tile Registry Panel
   Called every frame. Displays all tile metadata.
------------------------------------------------------------- */
void TileRegistryPanel::draw()
{
    // IMPORTANT:
    // Window name must match the name used in layout .ini files.
    ImGui::Begin("Tile Registry", nullptr, 0);

    // Iterate through all registered tiles and display metadata.
    for (const auto& tile : TileRegistry::all())
    {
        ImGui::Text(
            "ID %d | %s | sprite=%d | collision=%d | animated=%s",
            tile.id,
            tile.name.c_str(),
            tile.spriteIndex,
            tile.collision,
            tile.isAnimated ? "true" : "false"
        );
    }

    ImGui::End();
}

    

    