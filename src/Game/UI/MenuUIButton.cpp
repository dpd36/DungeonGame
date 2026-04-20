#include "Game/UI/MenuUIButton.h"
#include "ECS/Systems/RendererSystem.h"
#include "Engine/Rendering/FontSystem.h"

MenuUIButton::MenuUIButton(std::string           label,
                           SDL_Rect              bounds,
                           std::function<void()> onActivate,
                           SDL_Color             normalColor,
                           SDL_Color             highlightedColor)
    : UIButton(std::move(label))
    , m_bounds(bounds)
    , m_onActivate(std::move(onActivate))
    , m_normalColor(normalColor)
    , m_highlightedColor(highlightedColor)
{
}

void MenuUIButton::OnActivate()
{
    if (m_onActivate)
        m_onActivate();
}

void MenuUIButton::OnRender(Game::RendererSystem* rendererSystem, bool isSelected)
{
    if (!rendererSystem)
        return;

    SDL_Renderer* sdl = rendererSystem->GetSDLRenderer();
    if (!sdl)
        return;

    const SDL_Color& color = isSelected ? m_highlightedColor : m_normalColor;

    SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(sdl, &m_bounds);

    // Draw a border when selected
    if (isSelected)
    {
        SDL_SetRenderDrawColor(sdl, 200, 200, 255, 255);
        SDL_RenderDrawRect(sdl, &m_bounds);
    }

    // Draw label text via FontSystem if available.
    Engine::FontSystem* fonts = rendererSystem->GetFontSystem();
    if (fonts && fonts->HasFont(m_fontId))
    {
        SDL_Color textColor{255, 255, 255, 255};
        fonts->DrawTextCentered(m_fontId, GetLabel(), m_bounds, textColor);
    }
}
