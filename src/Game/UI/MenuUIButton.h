#pragma once

#include "Game/UI/UIButton.h"
#include <SDL2/SDL.h>
#include <functional>
#include <string>

// ============================================================================
//  MenuUIButton
// ----------------------------------------------------------------------------
//  Concrete UIButton implementation for menu screens (main menu, pause, etc.).
//
//  Features:
//    - Positioned rectangle drawn with a normal/highlighted color pair.
//    - Activation callback (std::function<void()>) set at construction.
//    - No external dependencies beyond SDL and UIButton.
//
//  Text rendering is a TODO pending a FontSystem implementation.
//
//  Usage:
//    auto btn = std::make_shared<MenuUIButton>(
//        "Start Game",
//        SDL_Rect{200, 150, 200, 40},
//        []{ /* handle activation */ }
//    );
// ============================================================================
class MenuUIButton : public UIButton
{
public:
    // Normal color: dark grey. Highlighted color: lighter grey.
    static constexpr SDL_Color DefaultNormal      = {50,  50,  50,  220};
    static constexpr SDL_Color DefaultHighlighted = {100, 100, 180, 255};

    MenuUIButton(std::string          label,
                 SDL_Rect             bounds,
                 std::function<void()> onActivate,
                 SDL_Color             normalColor      = DefaultNormal,
                 SDL_Color             highlightedColor = DefaultHighlighted);

    // Called when the user confirms this button (Enter/Return).
    void OnActivate() override;

    // Draws the button rectangle. isSelected controls highlight color.
    // TODO: draw label text once a FontSystem is available.
    void OnRender(Game::RendererSystem* rendererSystem, bool isSelected) override;

    // The font ID to use for label text (must be loaded in FontSystem before rendering).
    // Defaults to "default". Change via SetFontId().
    void SetFontId(const std::string& fontId) { m_fontId = fontId; }
    const std::string& GetFontId() const      { return m_fontId; }

    const SDL_Rect& GetBounds() const { return m_bounds; }

private:
    SDL_Rect              m_bounds;
    std::function<void()> m_onActivate;
    SDL_Color             m_normalColor;
    SDL_Color             m_highlightedColor;
    std::string           m_fontId = "default";
};
