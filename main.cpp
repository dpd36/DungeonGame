#include <SDL.h>
#include <iostream>
#include "Player.h"
#include "TilemapLoader.h"
#include "Collision.h"

int main(int argc, char* argv[])
{
    // ---------------------------------------------------------
    // SDL Initialization
    // ---------------------------------------------------------
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cout << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Dungeon Game",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!window)
    {
        std::cout << "Window could not be created! SDL_Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer)
    {
        std::cout << "Renderer could not be created! SDL_Error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // ---------------------------------------------------------
    // Load Tilemap
    // ---------------------------------------------------------
    Tilemap map = TilemapLoader::LoadTestMap();
    map.PrintDebug();

    // ---------------------------------------------------------
    // Create Player
    // ---------------------------------------------------------
    Player player;
    player.SetPosition(100, 100);

    bool running = true;
    SDL_Event e;

    Uint64 NOW = SDL_GetPerformanceCounter();
    Uint64 LAST = 0;
    double deltaTime = 0;

    // ---------------------------------------------------------
    // Main Game Loop
    // ---------------------------------------------------------
    while (running)
    {
        LAST = NOW;
        NOW = SDL_GetPerformanceCounter();
        deltaTime = (double)((NOW - LAST) * 1000 / (double)SDL_GetPerformanceFrequency());
        deltaTime /= 1000.0;

        // -----------------------------------------------------
        // Input
        // -----------------------------------------------------
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                running = false;
        }

        const Uint8* keys = SDL_GetKeyboardState(NULL);
        player.HandleInput(keys);

        // -----------------------------------------------------
        // Player Update
        // -----------------------------------------------------
        player.Update(deltaTime);
        
        if (player.GetY() < 550) {
            player.SetOnGround(false);
        }
        
        if (player.GetY() >= 550) {
            player.SetY(550);
            player.SetVelocityY(0.0f);
            player.SetOnGround(true);
        }

        // Full collision resolution
        float velX = player.GetVelocityX();
        float velY = player.GetVelocityY();
        bool onGround = false;

        ResolveTileCollisions(playerRect, velX, velY, onGround, map);

        // Push corrected values back into player
        player.SetAABB(playerRect);
        player.SetVelocityX(velX);
        player.SetVelocityY(velY);
        player.SetOnGround(onGround);

        // -----------------------------------------------------
        // Rendering
        // -----------------------------------------------------
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Draw tilemap (solid tiles)
        for (int y = 0; y < map.height; y++)
        {
            for (int x = 0; x < map.width; x++)
            {
                const Tile& t = map.GetTile(x, y);

                if (t.isSolid)
                {
                    SDL_Rect tileRect;
                    tileRect.x = x * 32;
                    tileRect.y = y * 32;
                    tileRect.w = 32;
                    tileRect.h = 32;

                    SDL_SetRenderDrawColor(renderer, 100, 100, 255, 255);
                    SDL_RenderFillRect(renderer, &tileRect);
                }
            }
        }

        // Draw player
        player.Render(renderer);

        SDL_RenderPresent(renderer);
    }

    // ---------------------------------------------------------
    // Cleanup
    // ---------------------------------------------------------
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}