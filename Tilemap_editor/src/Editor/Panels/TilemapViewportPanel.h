#pragma once

/**
 * @file TilemapViewportPanel.h
 * @brief Dockable panel that renders the tilemap viewport and grid overlay.
 *
 * This panel integrates with GridRenderer and EditorSettings to draw:
 *   - The tilemap (future feature)
 *   - Grid lines
 *   - Chunk boundaries
 *   - Zoomed/panned viewport region
 *
 * IMPORTANT:
 *   The window title ("Tilemap Viewport") must match the name stored in the
 *   ImGui layout .ini file. This ensures the panel docks correctly and does
 *   not spawn in the top‑left corner.
 *
 *   Movement/resizing of this panel is controlled by:
 *      EditorApp::getPanelWindowFlags()
 *   which locks the panel unless the editor is in layout‑edit mode.
 */

#include "EditorPanel.h"

class EditorApp; // Forward declaration

class TilemapViewportPanel : public EditorPanel
{
public:
    /**
     * @brief Constructs the Tilemap Viewport panel.
     * @param app Reference to the main EditorApp.
     */
    TilemapViewportPanel(EditorApp& app);

    /**
     * @brief Returns the panel's display name.
     *
     * MUST match the name used in the ImGui layout .ini file.
     */
    const char* name() const override { return "Tilemap Viewport"; }

    /**
     * @brief Draws the viewport and grid overlay.
     *
     * Called once per frame by EditorApp::update().
     */
    void draw() override;

private:
    EditorApp& app; ///< Reference to the main editor application.

    // Future expansion:
    //   - Camera position
    //   - Tilemap texture rendering
    //   - Selection tools
    //   - Interaction handlers
};

