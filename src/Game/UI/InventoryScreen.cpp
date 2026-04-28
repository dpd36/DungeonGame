#include "InventoryScreen.h"

#include "Game/UI/UITextCache.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <string>
#include <SDL.h>

/**
 * ============================================================================
 * @file InventoryScreen.cpp
 * @brief Renders the inventory overlay.
 * ============================================================================
 */

InventoryScreen::InventoryScreen()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen created");
}

InventoryScreen::~InventoryScreen()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen destroyed");
}

void InventoryScreen::OnEnter()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen entered");
}

void InventoryScreen::OnExit()
{
    Game::DebugOverlay::Get().LogInfo("InventoryScreen", "InventoryScreen exiting");
}

void InventoryScreen::OnUpdate(float /*dt*/)
{
}

void InventoryScreen::OnInput(ECS::UIInputSystem* inputSystem)
{
    if (!inputSystem)
        return;

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_ESCAPE))
    {
        if (m_onClose)
            m_onClose();
    
        return;
    }

    UIScreen::OnInput(inputSystem);
}

void InventoryScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    if (!rendererSystem)
        return;

    int screenW = 0;
    int screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    SDL_Rect panel{
        screenW / 2 - 220,
        screenH / 2 - 180,
        440,
        360
    };

    rendererSystem->DrawFilledRect(
        panel,
        SDL_Color{18, 16, 14, 235}
    );

    rendererSystem->DrawRect(
        panel,
        SDL_Color{120, 96, 58, 255}
    );

    SDL_Color titleColor{235, 214, 184, 255};

    SDL_Texture* titleTex = UITextCache::Get().GetTexture(
        "inventory_title",
        "title",
        "Inventory",
        titleColor
    );

    rendererSystem->DrawTextureCentered(
        titleTex,
        SDL_Rect{panel.x, panel.y + 20, panel.w, 70}
    );

    SDL_Color textColor{220, 205, 180, 255};

    InventoryViewData data{};

    if (m_getInventoryData)
        data = m_getInventoryData();

    rendererSystem->DrawTextCentered(
        "hud",
        "Gold: " + std::to_string(data.gold),
        SDL_Rect{panel.x, panel.y + 120, panel.w, 28},
        textColor
    );

    rendererSystem->DrawTextCentered(
        "hud",
        "Potion of Lesser Healing: " + std::to_string(data.lesserHealingPotions),
        SDL_Rect{panel.x, panel.y + 160, panel.w, 28},
        textColor
    );

    rendererSystem->DrawTextCentered(
        "hud",
        "Potion of Moderate Healing: " + std::to_string(data.healingPotions),
        SDL_Rect{panel.x, panel.y + 200, panel.w, 28},
        textColor
    );

    rendererSystem->DrawTextCentered(
        "hud",
        "Potion of Greater Healing: " + std::to_string(data.greaterHealingPotions),
        SDL_Rect{panel.x, panel.y + 240, panel.w, 28},
        textColor
    );

    rendererSystem->DrawTextCentered(
        "hud",
        "ESC / I: Close",
        SDL_Rect{panel.x, panel.y + 310, panel.w, 28},
        SDL_Color{160, 145, 120, 255}
    );
}