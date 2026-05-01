#pragma once

#include <SDL2/SDL.h>
#include <string>

namespace Game
{
    class RendererSystem;

    struct DeathPopupScreenRenderData
    {
        SDL_Rect titleBounds{};
        std::string titleText;
        SDL_Color titleColor{ 220, 50, 50, 255 };
        SDL_Color dimColor{ 0, 0, 0, 180 };
    };

    void RenderDeathPopupScreenHelper(const RendererSystem& rendererSystem,
                                      const DeathPopupScreenRenderData& data);
}
