#include "Engine/Core/SDLWrapper.h"
#include <SDL2/SDL.h>
#include <iostream>

/**
 * SDLWrapper.cpp
 * --------------
 * Placeholder implementation for SDL initialization wrapper.
 *
 * Implementation Target:
 *   - Will be implemented in a future SCRUM task:
 *       SCRUM-??? (SDL Initialization & Window Management)
 */
namespace Engine
{
    bool SDLWrapper::Initialize()
    {
        // Placeholder only — no real SDL initialization yet.
        std::cout << "[SDLWrapper] Initialize() called (placeholder)\n";
        return true;
    }

    void SDLWrapper::Shutdown()
    {
        // Placeholder only — no real SDL shutdown yet.
        std::cout << "[SDLWrapper] Shutdown() called (placeholder)\n";
    }
} // namespace Engine