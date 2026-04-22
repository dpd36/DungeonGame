#include "Game/UI/PauseMenuScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Game/UI/UITextCache.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include <SDL.h>

// ============================================================================
// Constructor / Destructor
// ============================================================================
PauseMenuScreen::PauseMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("PauseMenuScreen", "PauseMenuScreen created");
}

PauseMenuScreen::~PauseMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("PauseMenuScreen", "PauseMenuScreen destroyed");
}

// ============================================================================
// Lifecycle: Enter
// ============================================================================
void PauseMenuScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("PauseMenuScreen", "PauseMenuScreen entered");
    // Buttons are built lazily in OnRender() once the screen size is known.
}

// ============================================================================
// Lifecycle: Exit
// ============================================================================
void PauseMenuScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("PauseMenuScreen", "PauseMenuScreen exiting");
}

// ============================================================================
// Update
// ============================================================================
void PauseMenuScreen::OnUpdate(float /*dT*/)
{
    // No per-frame logic needed yet
}

// ============================================================================
// Rendering
// ============================================================================
void PauseMenuScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // ---------------------------------------------------------------------
    // Lazy initialization: build buttons AFTER we know screen size
    // ---------------------------------------------------------------------
    if (!m_initialized)
    {
        const int itemW = 300;
        const int itemH = 60;

        int startX = (screenW - itemW) / 2;
        int startY = 300;

        AddButton(std::make_shared<MenuUIButton>(
            "Resume",
            SDL_Rect{ startX, startY +   0, itemW, itemH },
            [this]{ if (m_onResume) m_onResume(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Settings",
            SDL_Rect{ startX, startY +  80, itemW, itemH },
            [this]{ if (m_onSettings) m_onSettings(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Quit to Main Menu",
            SDL_Rect{ startX, startY + 160, itemW, itemH },
            [this]{ if (m_onQuitToMain) m_onQuitToMain(); }
        ));

        m_initialized = true;
    }

    // ---------------------------------------------------------------------
    // Dim the background (pause overlay effect)
    // ---------------------------------------------------------------------
    SDL_Rect full = { 0, 0, screenW, screenH };
    SDL_Color dim = { 0, 0, 0, 150 };
    rendererSystem->DrawFilledRect(full, dim);

    // ---------------------------------------------------------------------
    // Draw Title (via UITextCache)
    // ---------------------------------------------------------------------
    SDL_Color titleColor = {200, 200, 200, 255};

    SDL_Texture* titleTex = UITextCache::Get().GetTexture(
        "pause_title",
        "title",
        "Paused",
        titleColor
    );

    SDL_Rect titleRect = { 0, 150, screenW, 80 };
    rendererSystem->DrawTextureCentered(titleTex, titleRect);

    // ---------------------------------------------------------------------
    // Draw Buttons
    // ---------------------------------------------------------------------
    RenderButtons(rendererSystem);
}
