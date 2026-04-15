#include "Engine/UI/UIManager.h"
#include "Engine/Rendering/Renderer.h"

namespace Game
{
    bool UIManager::HandleEvent(const SDL_Event& e)
    {
        // If ESC is pressed while in UI mode, return true.
        // GameControlLoop uses this to switch back to gameplay mode.
        if (e.type == SDL_KEYDOWN &&
            e.key.repeat == 0 &&
            e.key.keysym.sym == SDLK_ESCAPE)
        {
            return true;
        }

        return false;
    }

    void UIManager::Render(Engine::Renderer* renderer, int screenWidth, int screenHeight) const
    {
        // Safety check:
        // If renderer is missing, do nothing instead of crashing.
        if (!renderer)
            return;

        SDL_Renderer* sdl = renderer->GetSDLRenderer();

        // Safety check:
        // If the SDL renderer is missing, do nothing instead of crashing.
        if (!sdl)
            return;

        // Turn on transparency so the overlay is see-through.
        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);

        // Draw a dark transparent layer over the whole screen.
        // This makes it obvious that the game is in UI mode.
        SDL_SetRenderDrawColor(sdl, 0, 0, 0, 120);

        SDL_Rect fullScreenRect{ 0, 0, screenWidth, screenHeight };
        SDL_RenderFillRect(sdl, &fullScreenRect);
    }
}