#pragma once

#include "Game/UI/UIScreen.h"
#include <functional>
#include <string>
#include <vector>
#include <SDL2/SDL.h>
#include "Game/System/NewGameOptions.h"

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

<<<<<<< Updated upstream
// Keep ScreenNewGameWorld outside namespace Game,
// but reuse the shared Game::NewGameOptions struct.
using NewGameOptions = Game::NewGameOptions;
=======
struct NewGameOptions
{
    std::vector<std::string> selectedBiomes;  // "Dungeon", "Forest", "Desert", "Cave"

    // Biome weights used by procedural chunk selection.
    // Dungeon is always fixed to 5.
    int dungeonScore = 5;
    int forestScore  = 3;
    int desertScore  = 3;
    int caveScore    = 3;

    // Placeholder fields for future tasks
    std::string difficulty    = "Normal";
    std::string worldSize     = "Medium";
    std::string playerClass   = "Knight";  // "Knight" | "Rogue"
    bool        useRandomSeed = true;
    int         seed          = 0;

    // Runtime world expansion cap (clamped to [50, 200] when applied).
    int         worldNodeCap  = 200;

    // Chest spawn chance per chunk player-spawn point (0-100).
    int         chestSpawnChancePercent = 15;
};
>>>>>>> Stashed changes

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
    // Applies saved/default NewGameOptions to the visible UI controls.
    // This helps the Create World screen display the previously saved selections.
    void ApplyOptionsToUI(const NewGameOptions& opts);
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

    // ---- Chest chance cycle button ----
    SDL_Rect m_chestChanceRect = {};
    int      m_chestChanceIndex = 2;    // default 15%

    // ---- Biome score sliders (0-5); dungeon stays fixed at 5 ----
    int      m_biomeScores[4] = { 5, 3, 3, 3 }; // Dungeon, Forest, Desert, Cave
    SDL_Rect m_biomeSliderRects[4] = {};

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
