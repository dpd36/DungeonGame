#include "Game/UI/MenuUIButton.h"
#include "Game/UI/UITextCache.h"
#include "ECS/Systems/RendererSystem.h"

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

    // Background
    const SDL_Color& bg = isSelected ? m_highlightedColor : m_normalColor;
    SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(sdl, &m_bounds);

    // Border
    SDL_SetRenderDrawColor(sdl, 200, 200, 255, 255);
    SDL_RenderDrawRect(sdl, &m_bounds);

    // ---------------------------------------------------------------------
    // TEXT RENDERING (via UITextCache)
    // ---------------------------------------------------------------------
    SDL_Color textColor = isSelected
        ? SDL_Color{255, 255, 255, 255}
        : SDL_Color{220, 220, 220, 255};

    // Unique cache key per button + state
    std::string key = GetLabel();
    key += isSelected ? "_sel" : "_norm";

    SDL_Texture* tex = UITextCache::Get().GetTexture(
        key,
        m_fontId,
        GetLabel(),
        textColor
    );

    if (tex)
        rendererSystem->DrawTextureCentered(tex, m_bounds);
}
