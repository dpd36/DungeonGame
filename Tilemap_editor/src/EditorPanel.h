#pragma once

/*
    EditorPanel
    -----------
    This is the base interface for all editor UI modules.

    Every panel in the editor (Tile Palette, Tile Registry, Viewport,
    Properties, Tools, etc.) will inherit from this class.

    Responsibilities:
      - Provide a name for the ImGui window.
      - Draw its own UI each frame.

    Panels do NOT:
      - Know about each other.
      - Manage shared editor state (EditorApp will handle that later).
      - Handle input routing or rendering outside ImGui.
*/

class EditorPanel {
public:
    virtual ~EditorPanel() = default;

    // The label shown in the ImGui window title bar.
    virtual const char* name() const = 0;

    // Called once per frame to draw the panel's UI.
    virtual void draw() = 0;
};
