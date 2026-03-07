/**
 * @file MenuBarPanel.cpp
 * @brief Implements the editor's top‑level menu bar.
 *
 * This panel is responsible for:
 *   - Rendering the global menu bar at the top of the editor
 *   - Exposing editor-wide toggles (grid, chunk boundaries, themes)
 *   - Displaying non‑modal toast notifications for user feedback
 *
 * IMPORTANT:
 *   Layout editing is no longer handled here.
 *   All layout management is now done inside the Layout Manager panel.
 */

#include "MenuBarPanel.h"
#include "../EditorApp.h"
#include "../Settings/EditorSettings.h"
#include "LayoutManagerPanel.h"

#include <imgui.h>
#include <iostream>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
MenuBarPanel::MenuBarPanel(EditorApp& app)
    : app(app)
{
}

/* -------------------------------------------------------------
   Draw menu bar
------------------------------------------------------------- */
void MenuBarPanel::draw()
{
    if (ImGui::BeginMainMenuBar())
    {
        auto& settings = app.getSettings();

        /* ---------------------------------------------------------
           VIEW MENU
        --------------------------------------------------------- */
        if (ImGui::BeginMenu("View"))
        {
            ImGui::MenuItem("Show Grid", nullptr, &settings.grid.showGrid);
            ImGui::MenuItem("Show Chunk Boundaries", nullptr, &settings.grid.showChunkBoundaries);

            ImGui::Separator();

            if (ImGui::BeginMenu("Theme"))
            {
                bool dark  = (settings.theme.themeName == "dark");
                bool light = (settings.theme.themeName == "light");

                if (ImGui::MenuItem("Dark", nullptr, dark))
                    settings.theme.themeName = "dark";

                if (ImGui::MenuItem("Light", nullptr, light))
                    settings.theme.themeName = "light";

                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }

        /* ---------------------------------------------------------
           LAYOUT MENU
           Toggle the Layout Manager panel
        --------------------------------------------------------- */
        if (ImGui::BeginMenu("Layout"))
        {
            // Proper ImGui toggle — checked when visible
            if (ImGui::MenuItem("Layout Manager", nullptr, showLayoutManagerPanel))
            {
                showLayoutManagerPanel = !showLayoutManagerPanel;

                if (showLayoutManagerPanel)
                    showToast("Opened Layout Manager");
            }

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    /* -------------------------------------------------------------
       DRAW LAYOUT MANAGER PANEL (if open)
    ------------------------------------------------------------- */
    if (showLayoutManagerPanel && layoutManagerPanel)
    {
        layoutManagerPanel->draw(&showLayoutManagerPanel);
    }

    /* -------------------------------------------------------------
       TOAST NOTIFICATIONS
    ------------------------------------------------------------- */
    drawToast();
}

/* -------------------------------------------------------------
   Toast Handling
------------------------------------------------------------- */

void MenuBarPanel::showToast(const char* message)
{
    toastMessage = message;
    toastTimer   = toastDuration;
}

void MenuBarPanel::drawToast()
{
    if (toastTimer <= 0.0f)
        return;

    const ImVec2 windowPos = ImVec2(ImGui::GetIO().DisplaySize.x - 10.0f, 40.0f);
    const ImVec2 pivot     = ImVec2(1.0f, 0.0f);

    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always, pivot);
    ImGui::SetNextWindowBgAlpha(0.75f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;

    if (ImGui::Begin("##toast", nullptr, flags))
    {
        ImGui::TextUnformatted(toastMessage.c_str());
    }
    ImGui::End();

    toastTimer -= ImGui::GetIO().DeltaTime;
}






