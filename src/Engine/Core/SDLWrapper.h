#pragma once
#include <SDL2/SDL.h>
#include <string>

/**
 * SDLWrapper.h
 * ------------
 * Placeholder for the SDL initialization/shutdown wrapper.
 *
 * Purpose:
 *   - Will encapsulate SDL_Init, SDL_Quit, window creation, and renderer creation.
 *   - Will centralize SDL error handling and subsystem setup.
 *
 * Implementation Target:
 *   - This will be fully implemented in a future SCRUM task:
 *       SCRUM-??? (SDL Initialization & Window Management)
 */
namespace Engine
{
    class SDLWrapper
    {
    public:
        SDLWrapper() = default;
        ~SDLWrapper() = default;

        // Placeholder API
        bool Initialize();
        void Shutdown();
    };
} // namespace Engine