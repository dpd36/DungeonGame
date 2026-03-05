#include "EditorApp.h"
#include "Panels/TileRegistryPanel.h"

/*
    EditorApp.cpp
    -------------
    This file contains the core editor application logic.

    Responsibilities:
      - Register all editor panels.
      - Update/draw all panels each frame.
      - (Later) Hold shared editor state such as:
            * selected tile
            * active tool
            * camera position
            * loaded tilemap
            * undo/redo stack
*/

EditorApp::EditorApp() {
    // Register all editor panels here.
    // This keeps panel creation centralized and predictable.

    panels.push_back(std::make_unique<TileRegistryPanel>());

    // Future panels will be added here:
    // panels.push_back(std::make_unique<TilePalettePanel>());
    // panels.push_back(std::make_unique<TilemapViewportPanel>());
}

EditorApp::~EditorApp() {
    // Nothing to clean up yet.
    // This will address GPU resources, textures, etc. as they are added.
}

void EditorApp::update() {
    // Called once per frame from EditorMain.cpp.
    // Each panel draws its own ImGui window.
    for (auto& panel : panels) {
        panel->draw();
    }
}
