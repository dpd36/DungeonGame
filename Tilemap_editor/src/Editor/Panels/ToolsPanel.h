#pragma once

/**
 * @file ToolsPanel.h
 * @brief Sidebar panel providing editor tools and settings controls.
 *
 * This panel exposes editor‑wide configuration options:
 *   - Grid rendering settings
 *   - Chunk boundary visualization
 *   - Theme selection and color overrides
 *   - Viewport zoom controls
 *   - Performance toggles
 *
 * IMPORTANT:
 *   The panel window title ("Tools") must match the name used in the
 *   ImGui layout .ini file. This ensures the panel docks correctly
 *   and does not spawn in the top‑left corner.
 *
 *   Movement/resizing of this panel is controlled by:
 *      EditorApp::getPanelWindowFlags()
 *   which locks the panel unless the editor is in layout‑edit mode.
 */

#include "EditorPanel.h"

class EditorApp; // Forward declaration

class ToolsPanel : public EditorPanel
{
public:
    /**
     * @brief Constructs the ToolsPanel.
     * @param app Reference to the main EditorApp for accessing settings.
     */
    ToolsPanel(EditorApp& app);

    /**
     * @brief Returns the panel's display name.
     *
     * This MUST match the name used in the ImGui layout .ini file.
     */
    const char* name() const override { return "Tools"; }

    /**
     * @brief Draws the tools/settings UI.
     *
     * Called once per frame by EditorApp::update().
     */
    void draw() override;

private:
    EditorApp& app; ///< Reference to the main editor application.
};

