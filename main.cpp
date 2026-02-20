#include <SDL2/SDL.h>
#include <iostream>
#include "Player/Player.h"

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    
    SDL_Window* window = SDL_CreateWindow(
        "Dungeon Game",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN
    );
    
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    
    Player player(400.0f, 300.0f);
    
    Uint32 lastTime = SDL_GetTicks();
    bool running = true;
    SDL_Event event;
    
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;
        
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }
        
        // Only one call — all input and physics now inside Player
        player.Update(deltaTime);
        
        if (player.GetY() < 550) {
            player.SetOnGround(false);
        }
        
        if (player.GetY() >= 550) {
            player.SetY(550);
            player.SetVelocityY(0.0f);
            player.SetOnGround(true);
        }
        
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_Rect ground = {0, 570, 800, 30};
        SDL_RenderFillRect(renderer, &ground);
        
        player.Render(renderer);
        
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}