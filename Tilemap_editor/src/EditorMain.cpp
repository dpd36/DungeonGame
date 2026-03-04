#include <SDL2/SDL.h>
#include <iostream>
#include "TileRegistry.h"

int main(int argc, char** argv)
{
    // Initialize tile metadata (SCRUM-92)
    TileRegistry::Initialize();
    std::cout << "Tilemap Editor starting...\n";

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
        return 1;
    }

    // Create a simple window
    SDL_Window* window = SDL_CreateWindow(
        "Tilemap Editor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    // Placeholder loop (SCRUM-95 will replace this with ImGui)
    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        SDL_Delay(16); // ~60 FPS placeholder
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}