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
//    • Positioned rectangle with normal + highlighted background colors.
//    • Activation callback (std::function<void()>) provided at construction.
//    • Text rendering via UITextCache (pre-rendered, cached SDL_Texture*).
//    • No SDL ownership — RendererSystem handles drawing.
//
//  Usage Example:
//    AddButton(std::make_shared<MenuUIButton>(
//        "Start Game",
//        SDL_Rect{200, 150, 200, 40},
//        [this]{ StartGame(); }
//    ));
//
//  Architectural Notes:
//    • MenuUIButton does NOT own RendererSystem or FontSystem.
//    • MenuUIButton does NOT destroy textures — UITextCache owns them.
//    • UIScreen handles selection state and navigation.
// ============================================================================
class MenuUIButton : public UIButton
{
public:
    // Default background colors
    static constexpr SDL_Color DefaultNormal      = {50,  50,  50,  220};
    static constexpr SDL_Color DefaultHighlighted = {100, 100, 180, 255};

    MenuUIButton(std::string          label,
                 SDL_Rect             bounds,
                 std::function<void()> onActivate,
                 SDL_Color             normalColor      = DefaultNormal,
                 SDL_Color             highlightedColor = DefaultHighlighted);

    // Called when the user confirms this button (Enter/Return).
    void OnActivate() override;

    // Draws the button rectangle and cached label text.
    void OnRender(Game::RendererSystem* rendererSystem, bool isSelected) override;

    // Font ID used for text rendering (must be loaded in FontSystem).
    void SetFontId(const std::string& fontId) { m_fontId = fontId; }
    const std::string& GetFontId() const      { return m_fontId; }

    // Button bounds (layout access).
    const SDL_Rect& GetBounds() const { return m_bounds; }

    // Returns the hit rect for mouse interaction (UIButtonMouseHandler).
    const SDL_Rect* GetHitRect() const override { return &m_bounds; }

private:
    SDL_Rect              m_bounds;
    std::function<void()> m_onActivate;
    SDL_Color             m_normalColor;
    SDL_Color             m_highlightedColor;
    std::string           m_fontId = "default";
};
