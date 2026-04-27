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

    // Invert X axis. Wire m_onInvertXChanged to your input/camera system when ready.
    bool m_invertX = false;
    std::function<void(bool)> m_onInvertXChanged;

    // Difficulty: 0 = Easy  1 = Normal  2 = Hard  3 = Nightmare
    int m_difficultyIndex = 1;

    // Callbacks
    std::function<void()> m_onBack;

private:
    bool     m_initialized  = false;
    int      m_scrollY      = 0;
    bool     m_isDraggingScroll        = false;
    int      m_scrollDragAnchorY       = 0;
    int      m_scrollDragAnchorScrollY = 0;
    SDL_Rect m_scrollTrack  = {};
    SDL_Rect m_scrollThumb  = {};
    SDL_Rect m_sliderTrack  = {};
    SDL_Rect m_toggleRect   = {};
    bool     m_dropdownOpen = false;
    SDL_Rect m_dropdownRect = {};   // The main dropdown bar; used for hit-testing.
    // Option rects are computed inline from m_dropdownRect when open.

    void SetVolume(int v);
    void ToggleInvertX();
    void ResetToDefaults();
    void DifficultyChange();
};