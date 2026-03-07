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

    if (ImGui::Button("Load"))
    {
        if (!current.empty())
            layoutManager->loadLayout(current);
    }

    ImGui::SameLine();

    if (ImGui::Button("Save As"))
    {
        memset(saveNameBuffer, 0, sizeof(saveNameBuffer));
        showSaveAsModal = true;
        ImGui::OpenPopup("Save Layout As");
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset"))
    {
        ImGui::LoadIniSettingsFromMemory("");
    }

    if (ImGui::Button("Load Default Layout"))
    {
        layoutManager->loadDefaultLayout();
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

    if (ImGui::Button("Load Selected"))
    {
        if (selectedIndex >= 0 && selectedIndex < layouts.size())
        {
            layoutManager->loadLayout(layouts[selectedIndex]);
        }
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

            if (name == "default" || name == "default_editor_layout")
            {
                ImGui::OpenPopup("DefaultBlocked");
            }
            else if (layoutManager->layoutExists(name))
            {
                pendingOverwriteName = name;
                showOverwriteModal = true;
                ImGui::OpenPopup("Overwrite?");
            }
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



