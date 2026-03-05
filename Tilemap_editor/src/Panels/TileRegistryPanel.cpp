#include "TileRegistryPanel.h"
#include "TileRegistry.h"
#include "imgui.h"

/*
    draw()
    ------
    Renders the Tile Registry panel.

    This panel is intentionally simple:
      - It reads from TileRegistry.
      - It displays metadata.
      - It has no state of its own.

    Later panels (TilePalette, Viewport) will be more interactive.
*/
void TileRegistryPanel::draw() {
    ImGui::Begin(name());  // Begin window with panel name

    for (const auto& tile : TileRegistry::all()) {
        ImGui::Text("ID %d | %s | sprite=%d | collision=%d | animated=%s",
            tile.id,
            tile.name.c_str(),
            tile.spriteIndex,
            tile.collision,
            tile.isAnimated ? "true" : "false"
        );
    }

    ImGui::End();  // End window
}