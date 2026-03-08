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
    void draw() override;
    void draw(bool* isOpen);
    void renameLayout(const std::string& oldName, const std::string& newName);
    void deleteLayout(const std::string& name);

private:
    LayoutManager* layoutManager;

    int selectedIndex = -1;
    bool showSaveConfirmation = false;
    bool showSaveAsModal = false;
    bool showOverwriteModal = false;
    bool showRenameModal = false;
    bool showDeleteModal = false;

    char saveNameBuffer[256] = {0};
    char renameBuffer[256] = {0};

    std::string pendingOverwriteName;
    std::string pendingRenameName;
    std::string pendingDeleteName;

    void drawCurrentLayoutSection();
    void drawLayoutList();
    void drawSaveAsModal();
    void drawOverwriteModal();
    void drawRenameModal();
    void drawDeleteModal();
};
