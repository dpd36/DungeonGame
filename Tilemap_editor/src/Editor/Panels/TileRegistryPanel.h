#pragma once

/**
 * @file TileRegistryPanel.h
 * @brief Panel that displays all tile definitions from TileRegistry.
 *
 * This panel is intentionally simple:
 *   - It reads from TileRegistry (static global registry)
 *   - It displays tile metadata (ID, name, sprite index, collision, animation)
 *   - It has no internal state of its own
 *
 * IMPORTANT:
 *   The window title ("Tile Registry") must match the name stored in the
 *   ImGui layout .ini file. This ensures the panel docks correctly and
 *   does not spawn in the top‑left corner.
 *
 *   Movement/resizing of this panel is controlled by:
 *      EditorApp::getPanelWindowFlags()
 *   which locks the panel unless the editor is in layout‑edit mode.
 */

#include "EditorPanel.h"

class EditorApp; // Forward declaration

class TileRegistryPanel : public EditorPanel
{
public:
    /**
     * @brief Constructs the Tile Registry panel.
     * @param app Reference to the main EditorApp.
     */
    TileRegistryPanel(EditorApp& app);

    /**
     * @brief Returns the panel's display name.
     *
     * MUST match the name used in the ImGui layout .ini file.
     */
    const char* name() const override { return "Tile Registry"; }

    /**
     * @brief Draws the tile registry UI.
     *
     * Called once per frame by EditorApp::update().
     */
    void draw() override;

private:
    EditorApp& app; ///< Reference to the main editor application.
};

