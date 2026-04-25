#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>

class MainMenuScreen : public UIScreen
{
public:
    explicit MainMenuScreen(const char* screenName);
    ~MainMenuScreen() override;

    bool m_initialized = false;

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    // The main menu must not be dismissed with ESC.
    bool IsEscDismissible() const override { return false; }

    // Callbacks for UIManager or Game to hook into
    std::function<void()> m_onStartGame;
    std::function<void()> m_onSettings;
    std::function<void()> m_onCredits;
    std::function<void()> m_onExit;

protected:
    // Constructs and registers all four menu buttons using the given logical
    // screen dimensions. Called lazily from OnRender(), and exposed for testing.
    void BuildButtons(int screenW, int screenH);
};

