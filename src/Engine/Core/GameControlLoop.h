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

/**
 * @brief Controls the main game loop, including initialization, updates,
 *        rendering, and shutdown.
 *
 * Responsibilities:
 *  - Initialize core systems and resources
 *  - Run the main loop (input → physics → update → render)
 *  - Maintain deterministic physics via fixed timestep
 *  - Manage player, enemies, and item systems
 *  - Delegate rendering to Renderer
 *
 * Non‑Responsibilities:
 *  - Loading textures (TextureManager handles that)
 *  - Rendering tiles (TileRenderer handles that)
 *  - Loading tilemaps (TilemapLoader handles that)
 *  - Low‑level SDL window or renderer creation
 */
class GameControlLoop
{
public:
    /**
     * @brief Constructs the game loop controller.
     *
     * @param renderer Pointer to the Renderer responsible for all drawing.
     */
    GameControlLoop(Renderer* renderer);

    /**
     * @brief Performs one‑time initialization before the main loop starts.
     *
     * @return true if initialization succeeded, false otherwise.
     */
    bool Init();

    /**
     * @brief Runs the main game loop until shutdown is requested.
     */
    void Run();

    /**
     * @brief Performs cleanup after the main loop exits.
     */
    void Shutdown();

private:
    /**
     * @brief Handles user input and dispatches events.
     */
    void ProcessInput();

    /**
     * @brief Variable‑step update for non‑physics systems.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt);

    /**
     * @brief Fixed‑step update for physics and movement.
     *
     * @param fixedDt Fixed timestep in seconds.
     */
    void FixedUpdate(float fixedDt);

    /**
     * @brief Temporary ground collision logic.
     *
     * @param player Reference to the player object.
     */
    void ApplyGroundCollision(Player& player);

    /**
     * @brief Renders the entire frame.
     */
    void Render() const;

private:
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

