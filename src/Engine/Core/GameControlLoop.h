#pragma once

#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
// Makes TTF_Font visible in the class definition
#include "Engine/Rendering/Renderer.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"
#include "Engine/Resources/DebugConfigLoader.h"

// Game systems
#include "Game/World/Tilemap.h"

// Player
#include "Game/Player/Player.h"

// Enemy system
#include "Game/Systems/Enemy/Enemy.h"

// Item drop system
#include "Game/Systems/Item/ItemDropSystem.h"

/**
 * @class GameControlLoop
 * @brief Central controller for the entire game loop.
 *
 * Responsibilities:
 *  - Initialize core systems and resources
 *  - Run the main loop (input → physics → update → render)
 *  - Maintain deterministic physics via fixed timestep
 *  - Manage player, enemies, and item systems
 *  - Delegate all rendering to Renderer
 *
 * Architectural Notes:
 *  - Physics uses float-based AABB (no SDL_Rect)
 *  - Rendering uses SDL_Rect (converted from AABB)
 *  - Player, Enemy, and Item are pure game-logic classes
 *  - Renderer owns all SDL resources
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
     * Loads tilesets, initializes gameplay systems, and spawns enemies.
     *
     * @return true if initialization succeeded, false otherwise.
     */
    bool Init();

    /**
     * @brief Runs the main game loop until shutdown is requested.
     *
     * Loop:
     *  - ProcessInput()
     *  - FixedUpdate() (0..N times)
     *  - Update()
     *  - Render()
     */
    void Run();

    /**
     * @brief Performs cleanup after the main loop exits.
     */
    void Shutdown();

private:
    // ---------------------------------------------------------------------
    // Core Loop Stages
    // ---------------------------------------------------------------------

    /**
     * @brief Handles SDL events (quit, debug logging).
     */
    void ProcessInput();

    /**
     * @brief Variable‑step update for non‑physics systems.
     *
     * Handles:
     *  - Player FSM + timers
     *  - Enemy AI
     *  - Item updates
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt);

    /**
     * @brief Fixed‑step update for deterministic physics.
     *
     * Handles:
     *  - Player physics (gravity, movement, tile collisions)
     *  - Enemy physics (horizontal movement)
     *
     * @param fixedDt Fixed timestep in seconds.
     */
    void FixedUpdate(float fixedDt);

    /**
     * @brief Renders the entire frame.
     *
     * Draws:
     *  - Tilemap (future)
     *  - Player
     *  - Enemies
     *  - Items
     *  - Debug overlay
     */
    void Render() const;

private:
    // ---------------------------------------------------------------------
    // Engine Systems
    // ---------------------------------------------------------------------
    SDL_Window* window = nullptr;   ///< SDL window (owned by Renderer)
    Renderer* renderer = nullptr;   ///< Central rendering system

    // ---------------------------------------------------------------------
    // Game Entities
    // ---------------------------------------------------------------------
    Player* player = nullptr;               ///< Player (float-based physics)
    std::vector<Enemy> enemies;             ///< Enemy list (pure logic)
    ItemDropSystem dropSystem;              ///< Item spawning + management

    // ---------------------------------------------------------------------
    // Timing (fixed timestep)
    // ---------------------------------------------------------------------
    const float PHYSICS_STEP = 1.0f / 60.0f; ///< 60 Hz physics
    float accumulator = 0.0f;                ///< Accumulates leftover dt
    Uint64 prevCounter = 0;                  ///< Last frame timestamp
    double freq = 0.0;                       ///< Performance counter frequency
    
    // ---------------------------------------------------------------------
    // Tilemap
    // ---------------------------------------------------------------------
    Tilemap tilemap;

    bool running = true;                     ///< Main loop flag

bool isPaused = false; 
// Tracks pause state globally → single source of truth (SRP)

int pauseSelection = 0; 
// Tracks which menu option is selected → keeps UI logic isolated

bool prevPausePressed = false;
bool prevUpPressed = false;
bool prevDownPressed = false;
bool prevConfirmPressed = false;
// Input edge detection → prevents repeated inputs when holding keys

TTF_Font* pauseFont = nullptr;
// Holds font for pause menu text → keeps UI self-contained in GameControlLoop
bool prevMouseLeftPressed = false;
// Tracks left mouse button edge state,
// which prevents one click from triggering the same menu action multiple times.
};


