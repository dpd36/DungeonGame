#pragma once

#include "Game/UI/UIScreen.h"

namespace Game
{
    class RendererSystem;
}

class SettingsMenuScreen : public Game::UIScreen
{
public:
    SettingsMenuScreen();
    ~SettingsMenuScreen() override;

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;
};