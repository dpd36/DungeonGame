#include "Game/UI/MainMenuScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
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
    std::string msg = "MainMenuScreen rendering";
    Game::DebugOverlay::Get().LogInfo("MainMenuScreen", msg.c_str());
}

void MainMenuScreen::SelectPrevious()
{
    if (selectedItem == MenuItem::StartGame)
        selectedItem = MenuItem::Credits;
    else
        selectedItem = static_cast<MenuItem>(static_cast<int>(selectedItem) - 1);
}

void MainMenuScreen::SelectNext()
{
    if (selectedItem == MenuItem::Exit)
        selectedItem = MenuItem::StartGame;
    else
        selectedItem = static_cast<MenuItem>(static_cast<int>(selectedItem) + 1);
}

void MainMenuScreen::ActivateSelected()
{
    switch (selectedItem)
    {
        case MenuItem::StartGame:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Start Game selected");
            break;
        case MenuItem::Settings:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Settings selected");
            break;
        case MenuItem::Exit:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Exit selected");
            break;
        case MenuItem::Credits:
            Game::DebugOverlay::Get().LogInfo("MainMenuScreen", "Credits selected");
            break;
    }
}