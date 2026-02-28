#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include "Player/Player.h"
#include "Player/PlayerFSM.h" 
#include "Enemy/Enemy.h"

// "This checks if the player is standing on the ground and snaps them onto it."
static void ApplyGroundCollision(Player& player)
{
    // If player is above the ground line, they are in the air
    if (player.GetY() < 570.0f) {
        player.SetOnGround(false);
    }

    // If player fell through or touched the ground, snap them back up
    if (player.GetY() >= 570.0f) {
        player.SetY(570.0f);        // place feet on ground
        player.SetVelocityY(0.0f);  // stop falling
        player.SetOnGround(true);   // now player is grounded
    }
}

int main(int argc, char* argv[])
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Dungeon Game",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // treat rendering as if window is always 800×600
    // → SDL automatically scales + adds letterbox/pillarbox if needed
    SDL_RenderSetLogicalSize(renderer, 800, 600);

    // smooth scaling instead of pixelated
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "2");   // 0 = nearest, 1 = linear, 2 = best/anisotropic

    Player player(400.0f, 300.0f);
        // create one enemy on the ground
    Enemy enemy(150.0f, 550.0f);

    // Example enemy rectangles for testing combat hitboxes
    std::vector<SDL_Rect> enemies;
    enemies.push_back({100, 510, 40, 60});  // Enemy 1 - left of player
    enemies.push_back({650, 510, 40, 60});  // Enemy 2 - right of player

    // Fixed timestep setup (Task 3)
    const float PHYSICS_STEP = 1.0f / 60.0f; // "We do physics 60 times per second"
    float accumulator = 0.0f;

    Uint64 prevCounter = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();
    bool running = true;
    SDL_Event event;

    while (running)
    {
        // Measure how much time passed
       
        Uint64 nowCounter = SDL_GetPerformanceCounter();
        float frameTime = (float)((nowCounter - prevCounter) / freq);
        prevCounter = nowCounter;

        // Safety clamp (prevents giant jumps if you alt-tab)
        if (frameTime > 0.1f) frameTime = 0.1f;

        accumulator += frameTime;

        // Handle events (quit, etc.)

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

            
        // Input should be updated ONCE per frame (not inside physics loop),
        // so we don't "double count" button presses.
        player.UpdateInput();

        // -----------------------------
        // Physics runs in fixed steps
        // -----------------------------
        while (accumulator >= PHYSICS_STEP)
        {
            player.UpdatePhysics(PHYSICS_STEP);

            // Apply ground collision AFTER physics movement each step
            ApplyGroundCollision(player);

            //enemy updates using player position
            enemy.Update(PHYSICS_STEP, player);

            accumulator -= PHYSICS_STEP;
        }

        // Example of checking combat hitbox against enemies (you would expand this with actual enemy objects and health)
        for (auto it = enemies.begin(); it != enemies.end(); )
        {
            if (player.combat.CheckAndApplyDamageToEnemy(*it))
            {
                // For now, just "kill" the enemy by removing it
                // Later replace with enemy health system
                std::cout << "Enemy hit and defeated!" << std::endl;
                it = enemies.erase(it);
                continue;
            }
            ++it;
        }

        // Rendering now happens in logical 800×600 coordinates
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Ground — drawn in logical coordinates (still goes to bottom)
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_Rect ground = {0, 570, 800, 30};
        SDL_RenderFillRect(renderer, &ground);

        player.Render(renderer);

        // draw enemy
        enemy.Render(renderer);

        SDL_RenderPresent(renderer);

        SDL_Delay(16);  // consider removing if using vsync
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}