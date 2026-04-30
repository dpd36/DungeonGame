#pragma once

#include <SDL2/SDL.h>
#include <string>

namespace Game
{
    class RendererSystem;

    struct ConfirmationDialogScreenRenderData
    {
        SDL_Rect dialogBounds{};
        SDL_Rect titleBounds{};
        SDL_Rect messageBounds{};

        std::string titleText;
        std::string messageText;
    };

    void RenderConfirmationDialogScreenHelper(
        const RendererSystem& rendererSystem,
        const ConfirmationDialogScreenRenderData& data);
}
