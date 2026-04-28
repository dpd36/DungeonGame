#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <SDL2/SDL.h>

class CreditsMenu : public UIScreen
{
public:
    CreditsMenu();
    ~CreditsMenu() override;

    void OnEnter()  override;
    void OnExit()   override;
    void OnUpdate(float dT) override;
    void OnInput(ECS::UIInputSystem* inputSystem) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;
    bool OnEvent(const SDL_Event& e) override;

    // Wire before pushing the screen
    std::function<void()> m_onBack;

private:
    bool m_initialized = false;
    int  m_scrollY     = 0;
};