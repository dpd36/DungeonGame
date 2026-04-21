#include "Game/UI/MainMenuScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/Rendering/FontSystem.h"
#include <string>

MainMenuScreen::MainMenuScreen(const char* screenName)
    : selectedItem(MenuItem::StartGame)
{
    std::string msg = "MainMenuScreen[" + std::string(screenName) + "] created";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

MainMenuScreen::~MainMenuScreen()
{
    std::string msg = "MainMenuScreen destroyed";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

void MainMenuScreen::OnEnter()
{
    std::string msg = "MainMenuScreen entered";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

void MainMenuScreen::OnExit()
{
    std::string msg = "MainMenuScreen exiting";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

void MainMenuScreen::OnUpdate(float dT)
{
    std::string msg = "MainMenuScreen updating: dT = " + std::to_string(dT);
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

void MainMenuScreen::OnInput(ECS::UIInputSystem* inputSystem)
{
    std::string msg = "MainMenuScreen received input event";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());

    if (inputSystem->IsKeyPressed(SDL_SCANCODE_UP))
    {
        SelectPrevious();
        Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Up key pressed");
    }
    else if (inputSystem->IsKeyPressed(SDL_SCANCODE_DOWN))
    {
        SelectNext();
        Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Down key pressed");
    }
    else if (inputSystem->IsKeyPressed(SDL_SCANCODE_RETURN))
    {
        ActivateSelected();
        Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Enter key pressed");
    }
}

void MainMenuScreen::OnRender(Game::RendererSystem* rendererSystem)
{
    int screenW = 0, screenH = 0;
    rendererSystem->GetLogicalSize(screenW, screenH);

    static const char* labels[] = { "Start Game", "Settings", "Credits", "Exit" };
    constexpr int itemCount = static_cast<int>(MenuItem::Count);

    const int itemW   = 300;
    const int itemH   = 60;
    const int startX  = screenW / 2 - itemW / 2;
    const int startY  = screenH / 2 - 100;

    // Per-button Y positions — adjust individually as needed
    const int itemY[itemCount] = {
        startY + 20,        // Start Game
        startY + 90,        // Settings
        startY + 160,       // Credits
        startY + 230,       // Exit
    };

    // Title
    SDL_Rect titleBounds = { 0, startY - 80, screenW, 60 };
    rendererSystem->DrawTextCentered("title", "Dungeon Game", titleBounds, {148, 177, 67, 255});

    for (int i = 0; i < itemCount; ++i)
    {
        bool selected = (static_cast<int>(selectedItem) == i);
        SDL_Rect rect = { startX, itemY[i], itemW, itemH };

        // Background
        SDL_Color bgColor = selected ? SDL_Color{232, 166, 85, 220}
                                     : SDL_Color{40,  40,  60, 200};
        rendererSystem->DrawFilledRect(rect, bgColor);

        // Border
        SDL_Color borderColor = selected ? SDL_Color{255, 210, 80, 255}
                                         : SDL_Color{100, 100, 120, 255};
        rendererSystem->DrawRect(rect, borderColor);

        // Label
        SDL_Color textColor = selected ? SDL_Color{132, 57, 46, 255}
                                       : SDL_Color{200, 200, 200, 255};
        rendererSystem->DrawTextCentered("default", labels[i], rect, textColor);
    }
}

void MainMenuScreen::SelectPrevious()
{
    if (selectedItem == MenuItem::StartGame)
        selectedItem = MenuItem::Exit;
    else
        selectedItem = static_cast<MenuItem>(static_cast<int>(selectedItem) - 1);
}

void MainMenuScreen::SelectNext()
{
    int next = static_cast<int>(selectedItem) + 1;
    if (next >= static_cast<int>(MenuItem::Count))
        next = 0;
    selectedItem = static_cast<MenuItem>(next);
}

void MainMenuScreen::SetOnStartGame(std::function<void()> callback)
{
    m_onStartGame = std::move(callback);
}

void MainMenuScreen::SetOnSettings(std::function<void()> callback)
{
    m_onSettings = std::move(callback);
}

void MainMenuScreen::SetOnCredits(std::function<void()> callback)
{
    m_onCredits = std::move(callback);
}

void MainMenuScreen::SetOnExit(std::function<void()> callback)
{
    m_onExit = std::move(callback);
}

void MainMenuScreen::ActivateSelected()
{
    switch (selectedItem)
    {
        case MenuItem::StartGame:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Start Game selected");
            if (m_onStartGame)
                m_onStartGame();
            break;
        case MenuItem::Settings:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Settings selected");
            if (m_onSettings)
                m_onSettings();
            break;
        case MenuItem::Exit:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Exit selected");
            if (m_onExit)
                m_onExit();
            break;
        case MenuItem::Credits:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Credits selected");
            if (m_onCredits)
                m_onCredits();
            break;
        case MenuItem::Count:
            break;
    }
}