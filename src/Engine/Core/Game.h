#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <vector>

#include "Game/Player/Player.h"
#include "Game/Systems/Enemy/Enemy.h"
#include "Game/Systems/Item/ItemDropSystem.h"


class Game {
public:
    Game(SDL_Window* window, SDL_Renderer* renderer);
    ~Game();

    bool Init();
    void Run();
    void Shutdown();

private:
    void ProcessInput();
    void Update(float dt);
    void FixedUpdate(float fixedDt);
    void ApplyGroundCollision(Player& player);
    void Render() const;

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    Player player;
    std::vector<Enemy> enemies;
    ItemDropSystem dropSystem;

    // Timing
    const float PHYSICS_STEP = 1.0f / 60.0f;
    float accumulator = 0.0f;
    Uint64 prevCounter = 0;
    const double freq = 0.0;

    bool running = true;
};

#endif // GAME_H