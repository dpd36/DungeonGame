#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <SDL2/SDL.h>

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
    void OnInput(ECS::UIInputSystem* inputSystem) override;
    bool OnEvent(const SDL_Event& e) override;

    // Master volume 0–100. Stored here; wire m_onVolumeChanged to AudioManager when ready.
    int m_masterVolume = 75;
    std::function<void(int)> m_onVolumeChanged;

    // Callbacks
    std::function<void()> m_onBack;

private:
    bool m_initialized = false;
    SDL_Rect m_sliderTrack = {};   // Recomputed each frame; used for mouse hit-testing.

    void SetVolume(int v);
};