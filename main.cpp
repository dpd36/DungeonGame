#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include "Player/Player.h"
#include "Player/PlayerFSM.h" 
#include "Enemy/Enemy.h"
#include "Item/ItemDropSystem.h"

// "This checks if the player is standing on the ground and snaps them onto it."
static void ApplyGroundCollision(Player& player)
{
    // If player is above the ground line, they are in the air
    if (player.GetY() < 550.0f) {
        player.SetOnGround(false);
    }

    // If player fell through or touched the ground, snap them back up
    if (player.GetY() >= 550.0f) {
        player.SetY(550.0f);        // place feet on ground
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
    
    // Placeholder enemies with health
    std::vector<Enemy> enemies;
    enemies.emplace_back(550.0f, 550.0f);  // Enemy 1
    enemies.emplace_back(650.0f, 550.0f);  // Enemy 2

    ItemDropSystem itemDropSystem;
    std::cout << "[Main] ItemDropSystem initialized" << std::endl;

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

            // Update enemies in fixed timestep
            for (auto& enemy : enemies) {
                enemy.Update(PHYSICS_STEP, player);
            }

            // Apply ground collision AFTER physics movement each step
            ApplyGroundCollision(player);

            accumulator -= PHYSICS_STEP;
        }

        // Check player attack hitbox vs enemies
        for (auto it = enemies.begin(); it != enemies.end(); )
        {
            if (player.combat.CheckAndApplyDamageToEnemy(it->GetRect()))
            {
                it->TakeDamage(player.combat.ATTACK_DAMAGE);

                if (it->IsDead()) {
                    std::cout << "Enemy defeated!" << std::endl;
                    
                    auto loot = it->GenerateLoot();
                    std::cout << "[Main] Enemy dropped " << loot.size() << " items" << std::endl;
                    
                    for (auto& item : loot) {
                        itemDropSystem.AddItem(std::move(item));
                    }
                    
                    it = enemies.erase(it);
                    continue;
                }
            }
            ++it;
        }

        itemDropSystem.CheckPlayerCollisions(player);

        // Rendering now happens in logical 800×600 coordinates
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Ground — drawn in logical coordinates (still goes to bottom)
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_Rect ground = {0, 570, 800, 30};
        SDL_RenderFillRect(renderer, &ground);

        // Player
        player.Render(renderer);

        // Enemies
        for (const auto& enemy : enemies) {
            enemy.Render(renderer);
        }

        itemDropSystem.Render(renderer);

        SDL_RenderPresent(renderer);

        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}