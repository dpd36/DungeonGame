#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include <SDL.h>

// ============================================================================
// Constructor / Destructor
// ============================================================================
SettingsMenuScreen::SettingsMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen created");
}

SettingsMenuScreen::~SettingsMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen destroyed");
}

// ============================================================================
// Lifecycle: Enter
// ============================================================================
void SettingsMenuScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen entered");
}

// ============================================================================
// Lifecycle: Exit
// ============================================================================
void SettingsMenuScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("SettingsMenuScreen", "SettingsMenuScreen exiting");
}

// ============================================================================
// Update
// ============================================================================
void SettingsMenuScreen::OnUpdate(float /*dT*/)
{
    // No per-frame logic yet
}

// ============================================================================
// Render
// ============================================================================
void SettingsMenuScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // Black background
    SDL_Rect full = { 0, 0, screenW, screenH };
    SDL_Color black = { 0, 0, 0, 255 };
    rendererSystem->DrawFilledRect(full, black);

    // -------------------------------------------------------------------------
    // Lazy init: build Back button once screen size is known
    // -------------------------------------------------------------------------
    if (!m_initialized)
    {
        const int btnW = 200;
        const int btnH = 50;
        AddButton(std::make_shared<MenuUIButton>(
            "Back",
            SDL_Rect{ (screenW - btnW) / 2, screenH - 80, btnW, btnH },
            [this]{ if (m_onBack) m_onBack(); }
        ));
        m_initialized = true;
    }

    // -------------------------------------------------------------------------
    // Title
    // -------------------------------------------------------------------------
    SDL_Color titleColor = { 200, 200, 200, 255 };
    SDL_Rect titleRect = { 0, 40, screenW, 60 };
    rendererSystem->DrawTextCentered("title", "Controls", titleRect, titleColor);

    // -------------------------------------------------------------------------
    // Controls list
    // -------------------------------------------------------------------------
    struct ControlEntry { const char* action; const char* keys; };
    static constexpr ControlEntry k_controls[] =
    {
        { "Move",   "A / D  or  Left / Right Arrow" },
        { "Attack", "J / X / C / K"                 },
        { "Pause",  "Escape"                        },
        { "Dash",   "Left Shift"                    },
    };

    SDL_Color labelColor  = { 180, 180, 180, 255 };
    SDL_Color valueColor  = { 120, 200, 120, 255 };

    const int rowH      = 50;
    const int startY    = 140;
    const int colLabel  = screenW / 2 - 280;
    const int colValue  = screenW / 2 + 20;
    const int colW      = 260;

    for (int i = 0; i < 4; ++i)
    {
        SDL_Rect labelRect = { colLabel, startY + i * rowH, colW, rowH - 8 };
        SDL_Rect valueRect = { colValue, startY + i * rowH, colW + 60, rowH - 8 };
        rendererSystem->DrawTextCentered("default", k_controls[i].action, labelRect, labelColor);
        rendererSystem->DrawTextCentered("default", k_controls[i].keys,   valueRect, valueColor);
    }

    // -------------------------------------------------------------------------
    // Back button
    // -------------------------------------------------------------------------
    RenderButtons(rendererSystem);
}
