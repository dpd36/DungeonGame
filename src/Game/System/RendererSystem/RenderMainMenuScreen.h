#pragma once

#include <SDL2/SDL.h>
#include <string>

namespace Game
{
    class RendererSystem;

    struct MainMenuScreenRenderData
    {
        SDL_Rect titleBounds{};
        std::string titleText;
        SDL_Color titleColor{ 148, 177, 67, 255 };
    };

    void RenderMainMenuScreenHelper(const RendererSystem& rendererSystem,
                                    const MainMenuScreenRenderData& data);
}
