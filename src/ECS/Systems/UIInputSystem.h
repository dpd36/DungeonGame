#pragma once

#include <SDL2/SDL.h>

namespace ECS
{
    class UIInputSystem
    {
    public:
        void BeginFrame();
        void Update();

        bool IsKeyPressed(SDL_Scancode key) const;
        bool IsKeyHeld(SDL_Scancode key) const;

    private:
        const Uint8* keys = nullptr;
        Uint8 prevKeys[SDL_NUM_SCANCODES]{};
    };
}