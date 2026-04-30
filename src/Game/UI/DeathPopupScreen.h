#pragma once

#include "Game/UI/UIScreen.h"

#include <functional>

class DeathPopupScreen : public UIScreen
{
public:
    DeathPopupScreen();
    ~DeathPopupScreen() override;

    bool IsEscDismissible() const override { return false; }
    bool IsModal() const override { return true; }

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    std::function<void()> m_onRespawn;
    std::function<void()> m_onQuitToMain;

private:
    bool m_initialized = false;
};
