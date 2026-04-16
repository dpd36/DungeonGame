#include "Game/UI/UIManager.h"
#include "Game/UI/UIScreen.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <string>

UIManager::~UIManager()
{
    for (auto& screen : screenStack)
    {
        screen->OnExit();
    }
    screenStack.clear();
    Game::DebugOverlay::Get().LogInfo("UIManager", "UIManager destroyed");
}

void UIManager::PushScreen(std::shared_ptr<UIScreen> screen)
{
    if (!screen)
        return;
    
    screen->OnEnter();
    screenStack.push_back(screen);
    Game::DebugOverlay::Get().LogInfo("UIManager", "Screen pushed. Stack size: " + std::to_string(screenStack.size()));
}

void UIManager::PopScreen()
{
    if (!screenStack.empty())
    {
        screenStack.back()->OnExit();
        screenStack.pop_back();
        Game::DebugOverlay::Get().LogInfo("UIManager", "Screen popped. Stack size: " + std::to_string(screenStack.size()));
    }
}

void UIManager::Update(float dt)
{
    if (screenStack.empty())
        return;

    auto& activeScreen = screenStack.back();
    
    // Update screen logic only (no input, no rendering)
    activeScreen->OnUpdate(dt);
}

void UIManager::Render()
{
    if (screenStack.empty())
        return;

    auto& activeScreen = screenStack.back();
    
    // Render through RendererSystem's UI API (screens call it directly)
    activeScreen->OnRender();
}

void UIManager::DeliverInput(const InputSnapshot& input)
{
    if (screenStack.empty())
        return;

    auto& activeScreen = screenStack.back();
    activeScreen->OnInput(input);
}