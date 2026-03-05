#pragma once
#include "EditorPanel.h"

/*
    TileRegistryPanel
    -----------------
    A simple panel that displays all tile definitions from TileRegistry.

    This is the first example of a real editor panel.
    It proves the EditorApp → Panel architecture works.
*/

class TileRegistryPanel : public EditorPanel {
public:
    const char* name() const override { return "Tile Registry"; }
    void draw() override;
};
