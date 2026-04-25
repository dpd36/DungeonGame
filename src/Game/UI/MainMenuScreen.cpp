#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Game/UI/UITextCache.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include <SDL.h>
#include <string>

// ============================================================================
// Constructor / Destructor
// ============================================================================
MainMenuScreen::MainMenuScreen(const char* screenName)
{
    std::string msg = "MainMenuScreen[" + std::string(screenName) + "] created";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

MainMenuScreen::~MainMenuScreen()
{
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "MainMenuScreen destroyed");
}

// ============================================================================
// Lifecycle: Enter
// ============================================================================
void MainMenuScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "MainMenuScreen entered");
    // IMPORTANT: DO NOT CREATE BUTTONS HERE ANYMORE.
    // Screen size is unknown here.
}

// ============================================================================
// Lifecycle: Exit
// ============================================================================
void MainMenuScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "MainMenuScreen exiting");
}

// ============================================================================
// Update
// ============================================================================
void MainMenuScreen::OnUpdate(float /*dt*/)
{
    // No per-frame logic needed yet
}

// ============================================================================
// ============================================================================
// Button Construction
// ============================================================================
void MainMenuScreen::BuildButtons(int screenW, int screenH)
{
    const int itemW = 300;
    const int itemH = 60;

    int startX = (screenW - itemW) / 2;
    int startY = 250;

    AddButton(std::make_shared<MenuUIButton>(
        "Start Game",
        SDL_Rect{ startX, startY +   0, itemW, itemH },
        [this]{ if (m_onStartGame) m_onStartGame(); }
    ));

    AddButton(std::make_shared<MenuUIButton>(
        "Settings",
        SDL_Rect{ startX, startY +  70, itemW, itemH },
        [this]{ if (m_onSettings) m_onSettings(); }
    ));

    AddButton(std::make_shared<MenuUIButton>(
        "Credits",
        SDL_Rect{ startX, startY + 140, itemW, itemH },
        [this]{ if (m_onCredits) m_onCredits(); }
    ));

    AddButton(std::make_shared<MenuUIButton>(
        "Exit",
        SDL_Rect{ startX, startY + 210, itemW, itemH },
        [this]{ if (m_onExit) m_onExit(); }
    ));

    m_initialized = true;
}

// ============================================================================
// Rendering
// ============================================================================
void MainMenuScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    // ------------------------------------------------------------
    // Lazy initialization: build buttons AFTER we know screen size
    // ------------------------------------------------------------
    if (!m_initialized)
    {
        BuildButtons(screenW, screenH);
    }

    // ------------------------------------------------------------
    // Draw Title
    // ------------------------------------------------------------
    SDL_Color titleColor = {148, 177, 67, 255};

    SDL_Texture* titleTex = UITextCache::Get().GetTexture(
        "mainmenu_title",
        "title",
        "Dungeon Game",
        titleColor
    );

    SDL_Rect titleRect = { 0, 120, screenW, 80 };
    rendererSystem->DrawTextureCentered(titleTex, titleRect);

    // ------------------------------------------------------------
    // Draw Buttons
    // ------------------------------------------------------------
    RenderButtons(rendererSystem);
}