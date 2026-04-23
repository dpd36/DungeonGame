#pragma once

#include "UIScreen.h"

namespace Game
{
    class RendererSystem;
}

class SettingsMenuScreen : public Game::UIScreen
{
public:
    SettingsMenuScreen();
    ~SettingsMenuScreen() override;
};