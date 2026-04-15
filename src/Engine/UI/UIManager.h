#pragma once

#include <SDL.h>

namespace Engine
{
    class Renderer;
}

namespace Game
{
    class UIManager
    {
    public:
        // Handles input while the game is in UI mode.
        // Right now, pressing ESC tells the game to leave UI mode.
        // This helps the task by giving UI mode its own input path.
        bool HandleEvent(const SDL_Event& e);

        // Draws a simple dark overlay on top of the world.
        // This helps the task by keeping the game visible while showing UI mode.
        void Render(Engine::Renderer* renderer, int screenWidth, int screenHeight) const;
    };
}