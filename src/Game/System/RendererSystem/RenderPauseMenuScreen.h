#pragma once

#include <SDL2/SDL.h>
#include <string>

namespace Game
{
    class RendererSystem;

    struct PauseMenuScreenRenderData
    {
        SDL_Rect titleBounds{};
        std::string titleText;
        SDL_Color titleColor{ 200, 200, 200, 255 };
        SDL_Color dimColor{ 0, 0, 0, 150 };
    };

    void RenderPauseMenuScreenHelper(const RendererSystem& rendererSystem,
                                     const PauseMenuScreenRenderData& data);
}
