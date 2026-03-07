#pragma once

/**
 * @file MenuBarPanel.h
 * @brief Declares the top‑level menu bar panel for the Tilemap Editor.
 *
 * The MenuBarPanel renders the global editor menu bar and exposes
 * application‑wide actions, including:
 *
 *   - Visual toggles (grid, chunk boundaries)
 *   - Theme selection
 *   - Opening the Layout Manager panel
 *   - Future global commands (file operations, tools, etc.)
 *
 * This panel acts as the user's primary entry point for global actions.
 * It also manages lightweight toast notifications for user feedback.
 */

#include <string>
#include "EditorPanel.h"

class EditorApp;
class LayoutManagerPanel;

/**
 * @class MenuBarPanel
 * @brief Implements the editor's main menu bar.
 *
 * Drawn once per frame, this panel provides access to:
 *   - Editor‑wide settings (grid, theme, viewport)
 *   - The Layout Manager panel
 *   - Toast notifications confirming user actions
 *
 * IMPORTANT:
 *   This panel does not dock like other panels — it uses ImGui's
 *   BeginMainMenuBar(), which anchors it to the top of the viewport.
 */
class MenuBarPanel : public EditorPanel
{
public:
    /**
     * @brief Construct the menu bar panel.
     * @param app Reference to the main EditorApp instance.
     */
    explicit MenuBarPanel(EditorApp& app);

    /**
     * @brief Returns the panel's display name.
     *
     * Not used for docking (menu bar is not a dockable window),
     * but required by the EditorPanel interface.
     */
    const char* name() const override { return "Menu Bar"; }

    /**
     * @brief Draws the top‑level menu bar.
     *
     * Builds the menu hierarchy, handles user interactions, and
     * triggers toast notifications for layout actions.
     */
    void draw() override;

    /**
     * @brief Pointer to the Layout Manager panel.
     *
     * This is assigned externally (typically in EditorApp) so that
     * the menu bar can toggle the panel open.
     */
    LayoutManagerPanel* layoutManagerPanel = nullptr;

private:
    /* -------------------------------------------------------------
       Toast Notification System
       -------------------------------------------------------------
       Toasts are lightweight, non‑modal messages that appear briefly
       in the corner of the screen. They are used to confirm actions
       such as:
         - "Layout saved"
         - "Layout restored"
         - "Default layout applied"
         - "Layout changes discarded"
    ------------------------------------------------------------- */

    /**
     * @brief Activates a toast notification with the given message.
     */
    void showToast(const char* message);

    /**
     * @brief Renders the toast notification if active.
     *
     * Called automatically from draw(). Handles fade‑out timing.
     */
    void drawToast();

private:
    EditorApp& app; ///< Reference to the main editor application.

    /* Toast state */
    const float toastDuration = 2.0f; ///< Duration each toast remains visible.
    float toastTimer = 0.0f;          ///< Countdown timer for active toast.
    std::string toastMessage;         ///< Message currently being displayed.

    /* -------------------------------------------------------------
       Layout Manager Panel Toggle
       -------------------------------------------------------------
       When true, the Layout Manager panel will be drawn.
    ------------------------------------------------------------- */
    bool showLayoutManagerPanel = false;
};


