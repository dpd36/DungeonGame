#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <string>

class ConfirmationDialogScreen : public UIScreen
{
public:
    ConfirmationDialogScreen(const std::string& message);
    ~ConfirmationDialogScreen() override;

    bool IsModal() const override { return true; }
    bool IsEscDismissible() const override { return true; }

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;

    // Callbacks
    std::function<void()> m_onYes;
    std::function<void()> m_onNo;

private:
    std::string m_message;
    bool m_initialized = false;
};
