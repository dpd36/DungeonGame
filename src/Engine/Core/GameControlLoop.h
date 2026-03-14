#pragma once

#include <vector>
#include <SDL2/SDL.h>

#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"
#include "Engine/Resources/DebugConfigLoader.h"

// Player
#include "Game/Player/Player.h"

// Enemy system
#include "Game/Systems/Enemy/Enemy.h"

// Item drop system
#include "Game/Systems/Item/ItemDropSystem.h"

class GameControlLoop
{
public:
    // Constructor (DECLARATION ONLY)
    GameControlLoop(Renderer* renderer);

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
    Renderer* renderer = nullptr;

    // Player requires (float, float), so we store a pointer
    Player* player = nullptr;

    std::vector<Enemy> enemies;
    ItemDropSystem dropSystem;

    // Timing
    const float PHYSICS_STEP = 1.0f / 60.0f;
    float accumulator = 0.0f;
    Uint64 prevCounter = 0;
    double freq = 0.0;

    bool running = true;
};

