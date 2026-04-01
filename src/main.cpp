#include <iostream>
#include <SDL2/SDL_mixer.h>
#include "Engine/Core/GameControlLoop.h"
#include "Engine/Rendering/Renderer.h"
#include "Tests/TestChunkLoading.h"  // Allows the isolated Task 1 validation to run at startup without embedding debug logic into engine data structures.
int main(int argc, char* argv[])
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

if (TTF_Init() < 0)
{
    std::cerr << "TTF_Init failed: " << TTF_GetError() << "\n";
    return 1;
}
// Initializes font system → required before using SDL_ttf


    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "Mix_OpenAudio failed: " << Mix_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    Mix_AllocateChannels(16);

    // ---------------------------------------------------------
    // ENGINE Renderer (creates SDL, window, renderer)
    // ---------------------------------------------------------
    Renderer engineRenderer;
    if (!engineRenderer.Init("Dungeon Game", 800, 600)) {
        std::cerr << "Renderer initialization failed\n";
        Mix_CloseAudio();
        return 1;
    }

    // ---------------------------------------------------------
    // GameControlLoop owns the game logic and uses the engine renderer
    // ---------------------------------------------------------
    GameControlLoop game(&engineRenderer);
    TestChunkLoading();  // Runs the isolated tilemap validation once at startup so Task 1 can be verified without changing gameplay systems.
    // Main loop
    if (!game.Init()) {
        std::cerr << "Game initialization failed\n";
        Mix_CloseAudio();
        return 1;
    }
    game.Run();

    Mix_CloseAudio();

    TTF_Quit();// Properly shuts down font system → prevents memory issues
    return 0;
}
