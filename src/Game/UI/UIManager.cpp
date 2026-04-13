#include "Game/UI/UIManager.h"
#include "Game/UI/UIScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <string>

UIManager::UIManager()
{
    Game::DebugOverlay::Get().LogInfo("UIManager", "UIManager initialized");
}

UIManager::~UIManager()
{
    screenStack.clear();
    Game::DebugOverlay::Get().LogInfo("UIManager", "UIManager destroyed");
}

void UIManager::PushScreen(std::shared_ptr<UIScreen> screen)
{
    if (!screen)
        return;
    
    screenStack.push_back(screen);
    Game::DebugOverlay::Get().LogInfo("UIManager", "Screen pushed. Stack size: " + std::to_string(screenStack.size()));
}

void UIManager::PopScreen()
{
    if (!screenStack.empty())
    {
        screenStack.pop_back();
        Game::DebugOverlay::Get().LogInfo("UIManager", "Screen popped. Stack size: " + std::to_string(screenStack.size()));
    }
}

void UIManager::Update(float dT)
{
    if (!screenStack.empty())
    {
        screenStack.back()->Update(dT);
    }
}

void UIManager::Render(SDL_Renderer* renderer)
{
    if (!screenStack.empty())
    {
        screenStack.back()->Render(renderer);
    }
}

bool UIManager::HandleInput(const SDL_Event& event)
{
    if (!screenStack.empty())
    {
        return screenStack.back()->HandleInput(event);
    }
    return false;
}