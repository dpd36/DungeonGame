#include "LayoutManagerPanel.h"
#include "../LayoutManager.h"
#include <imgui.h>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
LayoutManagerPanel::LayoutManagerPanel(LayoutManager* manager)
    : layoutManager(manager)
{
}

/* -------------------------------------------------------------
   EditorPanel::draw() override (intentionally empty)
------------------------------------------------------------- */
void LayoutManagerPanel::draw()
{
    // Intentionally empty — MenuBarPanel controls visibility
}

/* -------------------------------------------------------------
   Main draw function (used by MenuBarPanel)
------------------------------------------------------------- */
void LayoutManagerPanel::draw(bool* isOpen)
{
    if (!ImGui::Begin("Layout Manager", isOpen))
    {
        ImGui::End();
        return;
    }

    drawCurrentLayoutSection();
    ImGui::Separator();
    drawLayoutList();

    drawSaveAsModal();
    drawOverwriteModal();

    ImGui::End();
}

/* -------------------------------------------------------------
   Current Layout Section
------------------------------------------------------------- */
void LayoutManagerPanel::drawCurrentLayoutSection()
{
    std::string current = layoutManager->getCurrentLayout();
    if (current.empty())
        current = "(none)";

    ImGui::Text("Current Layout: %s", current.c_str());

    if (ImGui::Button("Save As"))
    {
        memset(saveNameBuffer, 0, sizeof(saveNameBuffer));
        showSaveAsModal = true;
        ImGui::OpenPopup("Save Layout As");
    }
}


/* -------------------------------------------------------------
   Layout List
------------------------------------------------------------- */
void LayoutManagerPanel::drawLayoutList()
{
    ImGui::Text("Available Layouts:");

    auto layouts = layoutManager->listLayouts();

    ImGui::BeginChild("layout_list", ImVec2(0, 200), true);

    for (int i = 0; i < layouts.size(); i++)
    {
        bool selected = (selectedIndex == i);
        if (ImGui::Selectable(layouts[i].c_str(), selected))
        {
            selectedIndex = i;
        }
    }
    ImGui::EndChild();

    //-------------------------------------------------------------
    // Load Selected Button
    //-------------------------------------------------------------
    bool hasSelection = (selectedIndex >= 0 && selectedIndex < layouts.size());

    // Load Selected
    if (ImGui::Button("Load Selected"))
    {
        if (hasSelection)
        {
            layoutManager->loadLayout(layouts[selectedIndex]);
        }
    }

    ImGui::SameLine();

    //-------------------------------------------------------------
    // Save Selected Button (disabled when no selection)
    //-------------------------------------------------------------
    if (!hasSelection)
        ImGui::BeginDisabled();

    if (ImGui::Button("Save Selected"))
    {
        std::string name = layouts[selectedIndex];

        if (name == "default" || name == "default_editor_layout")
        {
            ImGui::OpenPopup("DefaultBlocked");
        }
        else
        {
            layoutManager->saveLayoutAs(name, true); // overwrite
            showSaveConfirmation = true;             // <-- NEW
        }
    }

    if (!hasSelection)
        ImGui::EndDisabled();

    //-------------------------------------------------------------
    // Confirmation Popup (after saving)
    //-------------------------------------------------------------
    if (showSaveConfirmation)
    {
        ImGui::OpenPopup("LayoutSaved");
    }

    if (ImGui::BeginPopupModal("LayoutSaved", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Layout saved successfully.");

        if (ImGui::Button("OK"))
        {
            showSaveConfirmation = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }


}

/* -------------------------------------------------------------
   Save As Modal
------------------------------------------------------------- */
void LayoutManagerPanel::drawSaveAsModal()
{
    if (!showSaveAsModal)
        return;

    if (ImGui::BeginPopupModal("Save Layout As", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::InputText("Name", saveNameBuffer, sizeof(saveNameBuffer));

        if (ImGui::Button("Save"))
        {
            std::string name = saveNameBuffer;

            // Block reserved names
            if (name == "default" || name == "default_editor_layout")
            {
                ImGui::OpenPopup("DefaultBlocked");
            }
            // If layout already exists → ask for overwrite
            else if (layoutManager->layoutExists(name))
            {
                pendingOverwriteName = name;
                showOverwriteModal = true;
                ImGui::OpenPopup("Overwrite?");
            }
            // Otherwise → save immediately
            else
            {
                layoutManager->saveLayoutAs(name, false);
                showSaveAsModal = false;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            showSaveAsModal = false;
            ImGui::CloseCurrentPopup();
        }

        // Default-blocked popup
        if (ImGui::BeginPopup("DefaultBlocked"))
        {
            ImGui::Text("The default layout cannot be overwritten.");
            if (ImGui::Button("OK"))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::EndPopup();
    }
}


/* -------------------------------------------------------------
   Overwrite Modal
------------------------------------------------------------- */
void LayoutManagerPanel::drawOverwriteModal()
{
    if (!showOverwriteModal)
        return;

    if (ImGui::BeginPopupModal("Overwrite?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("A layout named \"%s\" already exists.", pendingOverwriteName.c_str());
        ImGui::Text("Overwrite it?");

        if (ImGui::Button("Yes"))
        {
            layoutManager->saveLayoutAs(pendingOverwriteName, true);
            showOverwriteModal = false;
            showSaveAsModal = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        if (ImGui::Button("No"))
        {
            showOverwriteModal = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

