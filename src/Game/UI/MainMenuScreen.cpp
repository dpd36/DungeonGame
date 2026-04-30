#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/MenuUIButton.h"
#include "Game/System/RendererSystem/RenderMainMenuScreen.h"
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
    m_fadeTimer = k_fadeDuration;   // reset fade every time the screen enters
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
void MainMenuScreen::OnUpdate(float dt)
{
    if (m_fadeTimer > 0.0f)
        m_fadeTimer -= dt;
    if (m_fadeTimer < 0.0f)
        m_fadeTimer = 0.0f;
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
        const int itemW = 300;
        const int itemH = 60;

        int startX = (screenW - itemW) / 2;
        int startY = 250;

        AddButton(std::make_shared<MenuUIButton>(
            "Load Game",
            SDL_Rect{ startX, startY +   0, itemW, itemH },
            [this]{ if (m_onOpenSaveLoad) m_onOpenSaveLoad(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Create New Game",
            SDL_Rect{ startX, startY +  70, itemW, itemH },
            [this]{ if (m_onCreateNewGame) m_onCreateNewGame(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Settings",
            SDL_Rect{ startX, startY + 140, itemW, itemH },
            [this]{ if (m_onSettings) m_onSettings(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Credits",
            SDL_Rect{ startX, startY + 210, itemW, itemH },
            [this]{ if (m_onCredits) m_onCredits(); }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Exit",
            SDL_Rect{ startX, startY + 280, itemW, itemH },
            [this]{ if (m_onExit) m_onExit(); }
        ));

        m_initialized = true;
    }

    Game::MainMenuScreenRenderData renderData{};
    renderData.titleBounds = SDL_Rect{ 0, 120, screenW, 80 };
    renderData.titleText = "Dungeon Game";
    renderData.titleColor = SDL_Color{ 148, 177, 67, 255 };
    rendererSystem->RenderMainMenuScreen(renderData);

    // ------------------------------------------------------------
    // Draw Buttons
    // ------------------------------------------------------------
    RenderButtons(rendererSystem);

    // ------------------------------------------------------------
    // Fade-in overlay: black rect with alpha proportional to timer
    // ------------------------------------------------------------
    if (m_fadeTimer > 0.0f)
    {
        const float t = m_fadeTimer / k_fadeDuration;   // 1.0 → 0.0
        const Uint8 alpha = static_cast<Uint8>(t * 255.0f);
        SDL_Rect full = { 0, 0, screenW, screenH };
        rendererSystem->DrawFilledRect(full, { 0, 0, 0, alpha });
    }
}