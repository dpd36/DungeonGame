/**
 * @file EditorApp.cpp
 * @brief Implements the core Tilemap Editor application.
 */

#include "EditorApp.h"
#include "Editor/Settings/EditorSettings.h"
#include "Editor/Grid/GridRenderer.h"
#include "Editor/Panels/MenuBarPanel.h"
#include "Editor/Panels/ToolsPanel.h"
#include "Editor/Panels/TilemapViewportPanel.h"
#include "Editor/Panels/TileRegistryPanel.h"
#include "Editor/Panels/LayoutManagerPanel.h"
#include "Editor/LayoutManager.h"

#include <imgui.h>
#include <filesystem>

/* -------------------------------------------------------------
   Constructor / Destructor
------------------------------------------------------------- */

EditorApp::EditorApp() = default;

EditorApp::~EditorApp()
{
    shutdown();
}

/* -------------------------------------------------------------
   Initialization
------------------------------------------------------------- */
void EditorApp::initialize()
{
    // Grid renderer subsystem
    gridRenderer = std::make_unique<GridRenderer>();

    // LayoutManager subsystem
    layoutManager = std::make_unique<LayoutManager>();

    // Disable ImGui's automatic .ini saving/loading
    ImGui::GetIO().IniFilename = nullptr;

    // Load persistent editor settings
    settings.load();

    // Construct all editor panels
    createPanels();

    // Initialize layout system (loads default or existing layout)
    layoutManager->initialize();

    initialized = true;
}

/* -------------------------------------------------------------
   Per-frame update
------------------------------------------------------------- */
void EditorApp::update()
{
    ImGuiIO& io = ImGui::GetIO();

    // Docking is always enabled
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Draw all registered panels
    for (auto& panel : panels)
        panel->draw();
}

/* -------------------------------------------------------------
   Shutdown
------------------------------------------------------------- */
void EditorApp::shutdown()
{
    if (!initialized)
        return;

    settings.save();
    initialized = false;
}

/* -------------------------------------------------------------
   Panel Construction
------------------------------------------------------------- */
void EditorApp::createPanels()
{
    panels.clear();

    // Create Menu Bar
    auto menuBar = std::make_unique<MenuBarPanel>(*this);
    MenuBarPanel* menuBarPtr = menuBar.get();
    panels.emplace_back(std::move(menuBar));

    // Create other panels
    panels.emplace_back(std::make_unique<ToolsPanel>(*this));
    panels.emplace_back(std::make_unique<TilemapViewportPanel>(*this));
    panels.emplace_back(std::make_unique<TileRegistryPanel>(*this));

    // Create Layout Manager Panel
    auto layoutPanel = std::make_unique<LayoutManagerPanel>(layoutManager.get());
    LayoutManagerPanel* layoutPanelPtr = layoutPanel.get();
    panels.emplace_back(std::move(layoutPanel));

    // Wire Layout Manager Panel into MenuBarPanel
    menuBarPtr->layoutManagerPanel = layoutPanelPtr;
}
