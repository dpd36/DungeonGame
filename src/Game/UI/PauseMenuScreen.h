#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>

class PauseMenuScreen : public UIScreen
{
public:
    PauseMenuScreen();
    ~PauseMenuScreen() override;

    bool IsEscDismissible() const override { return true; }
    bool IsModal() const override { return true; }

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    // Callbacks
    std::function<void()> m_onResume;

    // Unified Save/Load manager
    std::function<void()> m_onOpenSaveLoad;

    std::function<void()> m_onSettings;
    std::function<void()> m_onQuitToMain;

private:
    bool m_initialized = false;
};
