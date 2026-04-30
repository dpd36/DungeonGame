#pragma once

#include <SDL2/SDL.h>
#include <string>
#include <vector>

namespace Game
{
    class RendererSystem;

    struct SaveLoadScreenRenderData
    {
        SDL_Rect titleBounds{};
        std::string titleText;
        SDL_Color backdropColor{ 16, 16, 24, 220 };
        SDL_Rect listBounds{};

        std::vector<std::string> saveFiles;
        int selectedIndex = -1;
        int maxVisibleRows = 6;
    };

    void RenderSaveLoadScreenHelper(const RendererSystem& rendererSystem,
                                    const SaveLoadScreenRenderData& data);
}
