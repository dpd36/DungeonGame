#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>

namespace Game
{
    class RendererSystem;
}

class SettingsMenuScreen : public UIScreen
{
public:
    SettingsMenuScreen();
    ~SettingsMenuScreen() override;

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    // Callbacks
    std::function<void()> m_onBack;

private:
    bool m_initialized = false;
};