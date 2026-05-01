#pragma once

#include "Game/UI/UIScreen.h"

#include <functional>
#include <string>
#include <vector>

namespace Game { class RendererSystem; }

class SaveLoadScreen : public UIScreen
{
public:
    explicit SaveLoadScreen(const char* screenName);
    ~SaveLoadScreen() override;

    void OnEnter() override;
    void OnExit() override;
    void OnUpdate(float dT) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;
    bool OnEvent(const SDL_Event& e) override;

    // Callbacks wired by GameControlLoop.
    std::function<std::vector<std::string>()> m_onListFiles;
    std::function<void(const std::string&)> m_onLoad;
    std::function<void(const std::string&)> m_onSave;
    std::function<void(const std::string&)> m_onDelete;
    std::function<void()> m_onBack;

private:
    bool m_initialized = false;

    std::vector<std::string> m_saveFiles;
    int m_selectedIndex = -1;

    void RefreshSaveFiles();
};
