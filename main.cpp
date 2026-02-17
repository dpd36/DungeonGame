#include <SDL2/SDL.h>
#include <iostream>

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
    
    // Player position
    float playerX = 400;
    float playerY = 300;
    float velocityY = 0;
    bool onGround = false;
    
    bool running = true;
    SDL_Event event;
    
    while (running) {
        // Handle input
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }
        
        const Uint8* keys = SDL_GetKeyboardState(NULL);
        
        // Move left/right
        if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) {
            playerX -= 5;
        }
        if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) {
            playerX += 5;
        }
        
        // Jump
        if (keys[SDL_SCANCODE_SPACE] && onGround) {
            velocityY = -15;
            onGround = false;
        }
        
        // Apply gravity
        velocityY += 0.8;
        playerY += velocityY;
        
        // Ground collision (floor at y=550)
        if (playerY >= 550) {
            playerY = 550;
            velocityY = 0;
            onGround = true;
        }
        
        // Clear screen (black)
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        // Draw ground (green)
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_Rect ground = {0, 570, 800, 30};
        SDL_RenderFillRect(renderer, &ground);
        
        // Draw player (red square)
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        SDL_Rect player = {(int)playerX - 15, (int)playerY - 30, 30, 30};
        SDL_RenderFillRect(renderer, &player);
        
        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // ~60 FPS
    }
    
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}