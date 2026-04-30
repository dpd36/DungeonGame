#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <string>
#include <vector>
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
//    • Biomes         (multi-select: Dungeon, Forest, Desert, Cave)
//    • Seed           (random or custom — placeholder text input)
//
//  Callbacks to wire:
//    m_onConfirm  — called with the populated NewGameOptions struct
//    m_onBack     — called when the player cancels
// ============================================================================

struct NewGameOptions
{
    std::vector<std::string> selectedBiomes;  // "Dungeon", "Forest", "Desert", "Cave"

    // Placeholder fields for future tasks
    std::string difficulty    = "Normal";
    std::string worldSize     = "Medium";
    std::string playerClass   = "Knight";  // "Knight" | "Rogue"
    bool        useRandomSeed = true;
    int         seed          = 0;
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
    NewGameOptions m_options;

    // -------------------------------------------------------------------------
    // Callbacks — wire these before pushing the screen
    // -------------------------------------------------------------------------
    std::function<void(const NewGameOptions&)> m_onConfirm;
    std::function<void()>                       m_onBack;

private:
    // Lazy-init guard
    bool m_initialized = false;

    // ---- World size dropdown ----
    bool     m_sizeDropdownOpen = false;
    SDL_Rect m_sizeDropdownRect = {};
    int      m_sizeHoverIndex   = -1;
    int      m_sizeSelIndex     = 1;    // 0=Small 1=Medium 2=Large

    // ---- Difficulty dropdown ----
    bool     m_diffDropdownOpen = false;
    SDL_Rect m_diffDropdownRect = {};
    int      m_diffHoverIndex   = -1;
    int      m_diffSelIndex     = 1;    // 0=Easy 1=Normal 2=Hard 3=Nightmare

    // ---- Biome multi-select toggles ----
    bool     m_dungeonSelected     = false;
    bool     m_forestSelected      = false;
    bool     m_desertSelected      = false;
    bool     m_caveSelected        = false;
    SDL_Rect m_biomeToggleRects[4] = {};

    // ---- Player Class toggles ----
    int      m_classSelIndex       = 0;    // 0=Knight  1=Rogue
    SDL_Rect m_classToggleRects[2] = {};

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
