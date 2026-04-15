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

void UIManager::SetInputSystem(ECS::InputSystem* inputSys)
{
    inputSystem = inputSys;
    if (inputSystem)
    {
        Game::DebugOverlay::Get().LogInfo("UIManager", "InputSystem injected");
    }
}

void UIManager::SetRendererSystem(Game::RendererSystem* rendererSys)
{
    rendererSystem = rendererSys;
    if (rendererSystem)
    {
        Game::DebugOverlay::Get().LogInfo("UIManager", "RendererSystem injected");
    }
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

void UIManager::Update(ECS::EntityRegistry& registry,
                       ECS::ComponentManager& components,
                       float dt)
{
    if (screenStack.empty())
        return;

    auto& activeScreen = screenStack.back();
    
    // Update screen logic
    activeScreen->OnUpdate(dt);
    
    // Process input
    if (inputSystem)
    {
        activeScreen->OnInput(inputSystem);
    }
    
    // Render screen
    if (rendererSystem)
    {
        activeScreen->OnRender(rendererSystem);
    }
}