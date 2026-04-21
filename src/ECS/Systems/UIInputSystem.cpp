#include "UIInputSystem.h"
#include <cstring>

namespace ECS
{
    void UIInputSystem::BeginFrame()
    {
        if (!keys)
        {
            // First call: seed both buffers to the current SDL state so that
            // keys held before the window opened (e.g. Enter from launching
            // the build) are NOT reported as "just pressed" on frame 1.
            keys = SDL_GetKeyboardState(nullptr);
        }
        std::memcpy(prevKeys, keys, SDL_NUM_SCANCODES);
    }

    void UIInputSystem::Update()
    {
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