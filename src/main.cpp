#include <iostream>
#include "Engine/Core/GameControlLoop.h"
#include "Engine/Rendering/Renderer.h"

int main(int argc, char* argv[])
{
    // ---------------------------------------------------------
    // ENGINE Renderer (creates SDL, window, renderer)
    // ---------------------------------------------------------
    Renderer engineRenderer;
    if (!engineRenderer.Init("Dungeon Game", 800, 600)) {
        std::cerr << "Renderer initialization failed\n";
        return 1;
    }

    // ---------------------------------------------------------
    // GameControlLoop owns the game logic and uses the engine renderer
    // ---------------------------------------------------------
    GameControlLoop game(&engineRenderer);

    if (!game.Init()) {
        std::cerr << "Game initialization failed\n";
        return 1;
    }

    // Main loop
    game.Run();

    return 0;
}
