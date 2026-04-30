#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>

class MainMenuScreen : public UIScreen
{
public:
    explicit MainMenuScreen(const char* screenName);
    ~MainMenuScreen() override;

    bool m_initialized = false;

    bool IsEscDismissible() const override { return false; }

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    // Unified Save/Load manager
    std::function<void()> m_onOpenSaveLoad;

    // Create new game
    std::function<void()> m_onCreateNewGame;

    // Callbacks for UIManager or Game to hook into
    std::function<void()> m_onSettings;
    std::function<void()> m_onCredits;
    std::function<void()> m_onExit;

private:
    static constexpr float k_fadeDuration = 2.4f;  // seconds
    float m_fadeTimer = k_fadeDuration;             // counts down to 0
};

