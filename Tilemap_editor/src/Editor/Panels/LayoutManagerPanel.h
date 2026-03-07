#pragma once
#include <string>
#include <vector>

#include "EditorPanel.h"

class LayoutManager;

class LayoutManagerPanel : public EditorPanel
{
public:
    explicit LayoutManagerPanel(LayoutManager* manager);

    const char* name() const override { return "Layout Manager"; }

    // Declaration only — NO BODY HERE
    void draw() override;

    // Actual draw function used by MenuBarPanel
    void draw(bool* isOpen);

private:
    LayoutManager* layoutManager;

    int selectedIndex = -1;
    bool showSaveAsModal = false;
    bool showOverwriteModal = false;

    char saveNameBuffer[256] = {0};
    std::string pendingOverwriteName;

    void drawLayoutList();
    void drawCurrentLayoutSection();
    void drawSaveAsModal();
    void drawOverwriteModal();
};


