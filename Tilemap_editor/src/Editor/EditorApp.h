#pragma once

/**
 * @file EditorApp.h
 * @brief Declares the core Tilemap Editor application class.
 *
 * The EditorApp orchestrates the entire editor environment:
 *   - Loads persistent settings (JSON)
 *   - Creates and manages editor panels
 *   - Owns the GridRenderer subsystem
 *   - Owns the LayoutManager subsystem
 *   - Drives per-frame UI updates
 *   - Saves settings on shutdown
 *
 * IMPORTANT:
 *   Layout editing mode is no longer used.
 *   All layout loading/saving/resetting is handled by LayoutManager
 *   and the LayoutManagerPanel.
 */

#include <vector>
#include <memory>

#include "Editor/Settings/EditorSettings.h"
#include "Editor/Grid/GridRenderer.h"

class EditorPanel;
class LayoutManager;
class LayoutManagerPanel;

class EditorApp
{
public:
    EditorApp();
    ~EditorApp();

    // Initialization / Shutdown
    void initialize();
    void update();
    void shutdown();

    // Subsystem accessors
    GridRenderer& getGridRenderer() { return *gridRenderer; }
    EditorSettings& getSettings()   { return settings; }
    LayoutManager& getLayoutManager() { return *layoutManager; }

private:
    void createPanels();

private:
    bool initialized = false;

    EditorSettings settings;
    std::unique_ptr<GridRenderer> gridRenderer;
    std::unique_ptr<LayoutManager> layoutManager;

    std::vector<std::unique_ptr<EditorPanel>> panels;
};



