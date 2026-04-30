#include "Game/UI/ConfirmationDialogScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Game/System/RendererSystem/RenderConfirmationDialogScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include <SDL.h>

// ============================================================================
// Constructor / Destructor
// ============================================================================
ConfirmationDialogScreen::ConfirmationDialogScreen(const std::string& message)
    : m_message(message)
{
    Game::DebugOverlay::Get().LogInfo("ConfirmDialog", "Created");
}

ConfirmationDialogScreen::~ConfirmationDialogScreen()
{
    Game::DebugOverlay::Get().LogInfo("ConfirmDialog", "Destroyed");
}

// ============================================================================
// Lifecycle: Enter
// ============================================================================
void ConfirmationDialogScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("ConfirmDialog", "Entered");
    // Buttons are built lazily in OnRender() once the screen size is known.
}

// ============================================================================
// Lifecycle: Exit
// ============================================================================
void ConfirmationDialogScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("ConfirmDialog", "Exiting");
}

// ============================================================================
// Update
// ============================================================================
void ConfirmationDialogScreen::OnUpdate(float /*dT*/)
{
    // No per-frame logic needed
}

// ============================================================================
// Rendering
// ============================================================================
void ConfirmationDialogScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // ---------------------------------------------------------------------
    // Lazy initialization: build buttons once we know screen size
    // ---------------------------------------------------------------------
    if (!m_initialized)
    {
        const int btnW = 160;
        const int btnH = 50;

        int startX = screenW / 2 - btnW - 20;
        int startY = screenH / 2 + 50;

        AddButton(std::make_shared<MenuUIButton>(
            "Yes",
            SDL_Rect{ startX, startY, btnW, btnH },
            [this]{ if (m_onYes) m_onYes(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "No",
            SDL_Rect{ startX + btnW + 40, startY, btnW, btnH },
            [this]{ if (m_onNo) m_onNo(); }
        ));

        m_initialized = true;
    }

    // ---------------------------------------------------------------------
    // Dialog box
    // ---------------------------------------------------------------------
    const int dialogW = 500;
    const int dialogH = 260;

    SDL_Rect dialogRect = {
        screenW / 2 - dialogW / 2,
        screenH / 2 - dialogH / 2,
        dialogW,
        dialogH
    };

    SDL_Rect titleRect = {
        dialogRect.x,
        dialogRect.y + 20,
        dialogRect.w,
        50
    };
    SDL_Rect msgRect = {
        dialogRect.x,
        dialogRect.y + 90,
        dialogRect.w,
        40
    };

    Game::ConfirmationDialogScreenRenderData renderData{};
    renderData.dialogBounds = dialogRect;
    renderData.titleBounds = titleRect;
    renderData.messageBounds = msgRect;
    renderData.titleText = "Confirm";
    renderData.messageText = m_message;
    rendererSystem->RenderConfirmationDialogScreen(renderData);

    // ---------------------------------------------------------------------
    // Buttons
    // ---------------------------------------------------------------------
    RenderButtons(rendererSystem);
}
