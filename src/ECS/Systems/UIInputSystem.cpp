#include "UIInputSystem.h"
#include <cstring>

namespace ECS
{
    void UIInputSystem::BeginFrame()
    {
        if (keys)
            std::memcpy(prevKeys, keys, SDL_NUM_SCANCODES);
        keys = SDL_GetKeyboardState(nullptr);
    }

    bool UIInputSystem::IsKeyPressed(SDL_Scancode key) const
    {
        return keys[key] && !prevKeys[key];
    }

    bool UIInputSystem::IsKeyHeld(SDL_Scancode key) const
    {
        return keys[key];
    }
}