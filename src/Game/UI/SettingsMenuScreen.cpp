#include "Game/UI/SettingsMenuScreen.h"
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
}
