#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <SDL2/SDL.h>

namespace Game { class RendererSystem; }

// ============================================================================
//  ScreenNewGameWorld
// ----------------------------------------------------------------------------
//  UI screen that lets the player configure options before generating a new
//  world. Collects selections and passes them via m_onConfirm when the player
//  confirms. Does NOT perform world generation itself.
//
//  Options collected:
//    • World size     (Small / Medium / Large)
//    • Difficulty     (Easy / Normal / Hard / Nightmare)
//    • Seed           (random or custom — placeholder text input)
//    • Biome          (Cave / Forest / Dungeon)
//
//  Callbacks to wire:
//    m_onConfirm  — called with the populated NewWorldOptions struct
//    m_onBack     — called when the player cancels
// ============================================================================

struct NewWorldOptions
{
    int  worldSizeIndex  = 1;   // 0=Small  1=Medium  2=Large
    int  difficultyIndex = 1;   // 0=Easy   1=Normal  2=Hard  3=Nightmare
    int  biomeIndex      = 0;   // 0=Cave   1=Forest  2=Dungeon
    int  playerClassIndex = 0;  // 0=Knight  1=Rogue
    bool useRandomSeed   = true;
    int  seed            = 0;   // ignored when useRandomSeed == true
};

class ScreenNewGameWorld : public UIScreen
{
public:
    ScreenNewGameWorld();
    ~ScreenNewGameWorld() override;

    void OnEnter()  override;
    void OnExit()   override;
    void OnUpdate(float dT) override;
    void OnInput(ECS::UIInputSystem* inputSystem) override;
    void OnRender(Game::RendererSystem* rendererSystem) override;
    bool OnEvent(const SDL_Event& e) override;

    // -------------------------------------------------------------------------
    // Public state — read after m_onConfirm fires
    // -------------------------------------------------------------------------
    NewWorldOptions m_options;

    // -------------------------------------------------------------------------
    // Callbacks — wire these before pushing the screen
    // -------------------------------------------------------------------------
    std::function<void(const NewWorldOptions&)> m_onConfirm;
    std::function<void()>                       m_onBack;

private:
    // Lazy-init guard
    bool m_initialized = false;

    // ---- World size dropdown ----
    bool     m_sizeDropdownOpen = false;
    SDL_Rect m_sizeDropdownRect = {};
    int      m_sizeHoverIndex   = -1;

    // ---- Difficulty dropdown ----
    bool     m_diffDropdownOpen = false;
    SDL_Rect m_diffDropdownRect = {};
    int      m_diffHoverIndex   = -1;

    // ---- Biome dropdown ----
    bool     m_biomeDropdownOpen = false;
    SDL_Rect m_biomeDropdownRect = {};
    int      m_biomeHoverIndex   = -1;

    // ---- Player Class radio buttons ----
    SDL_Rect m_classRadioRects[2]     = {{}, {}};

    // ---- Scroll ----
    int      m_scrollY               = 0;
    bool     m_isDraggingScroll      = false;
    int      m_scrollDragAnchorY     = 0;
    int      m_scrollDragAnchorScrollY = 0;
    SDL_Rect m_scrollTrack           = {};
    SDL_Rect m_scrollThumb           = {};

    // ---- Helpers ----
    void CloseAllDropdowns();
    void Confirm();
};
