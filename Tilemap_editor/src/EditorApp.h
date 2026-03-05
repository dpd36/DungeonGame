#pragma once
#include <vector>
#include <memory>
#include "EditorPanel.h"

/*
    EditorApp
    ---------
    This class represents the "brain" of the editor.

    Responsibilities:
      - Own all editor panels.
      - Update/draw all panels each frame.
      - (Later) Store shared editor state:
            * selected tile
            * active tool
            * camera position
            * loaded tilemap
            * undo/redo stack
            * etc.

    EditorMain.cpp handles SDL/OpenGL/ImGui bootstrapping.
    EditorApp handles editor logic and UI orchestration.
*/

class EditorApp {
public:
    EditorApp();   // Register panels here. Call to add new panels.
    ~EditorApp();  // Cleanup (future use)

    // Called once per frame from EditorMain.cpp
    void update();

private:
    // Owning pointers to all panels.
    // Panels are registered in the constructor.
    std::vector<std::unique_ptr<EditorPanel>> panels;
};
