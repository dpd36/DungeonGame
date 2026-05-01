#include "Game/UI/DeathPopupScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/System/RendererSystem/RenderDeathPopupScreen.h"
#include "Game/UI/MenuUIButton.h"

#include <SDL.h>

DeathPopupScreen::DeathPopupScreen()
{
    Game::DebugOverlay::Get().LogInfo("DeathPopupScreen", "DeathPopupScreen created");
}

DeathPopupScreen::~DeathPopupScreen()
{
    Game::DebugOverlay::Get().LogInfo("DeathPopupScreen", "DeathPopupScreen destroyed");
}

void DeathPopupScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("DeathPopupScreen", "DeathPopupScreen entered");
}

void DeathPopupScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("DeathPopupScreen", "DeathPopupScreen exiting");
}

void DeathPopupScreen::OnUpdate(float /*dT*/)
{
}

void DeathPopupScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0;
    int screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    if (!m_initialized)
    {
        const int itemW = 300;
        const int itemH = 60;

        const int startX = (screenW - itemW) / 2;
        const int startY = 300;

        AddButton(std::make_shared<MenuUIButton>(
            "Respawn",
            SDL_Rect{ startX, startY + 0, itemW, itemH },
            [this]
            {
                if (m_onRespawn)
                    m_onRespawn();
            }
        ));

        AddButton(std::make_shared<MenuUIButton>(
            "Quit to Main Menu",
            SDL_Rect{ startX, startY + 80, itemW, itemH },
            [this]
            {
                if (m_onQuitToMain)
                    m_onQuitToMain();
            }
        ));

        m_initialized = true;
    }

    Game::DeathPopupScreenRenderData renderData{};
    renderData.titleBounds = SDL_Rect{ 0, 150, screenW, 80 };
    renderData.titleText = "YOU DIED";
    renderData.titleColor = SDL_Color{ 220, 50, 50, 255 };
    renderData.dimColor = SDL_Color{ 0, 0, 0, 180 };
    rendererSystem->RenderDeathPopupScreen(renderData);

    RenderButtons(rendererSystem);
}
