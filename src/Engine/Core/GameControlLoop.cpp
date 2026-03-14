#include "Engine/Core/GameControlLoop.h"
#include "Engine/Resources/TilesetLoader.h"
#include "Tests/TestChunkLoading.h"
#include "Engine/Core/Logging/Log.h"

GameControlLoop::GameControlLoop(Renderer* renderer)
    : renderer(renderer)
{
    prevCounter = SDL_GetPerformanceCounter();
    freq = static_cast<double>(SDL_GetPerformanceFrequency());

    // Construct Player properly
    player = new Player(0.0f, 0.0f);
}

/**
 * @brief Performs one-time initialization before the main loop starts.
 *
 * Responsibilities:
 *  - Load core game resources
 *  - Initialize systems (player, world, items, enemies)
 *  - Validate engine state before entering the main loop
 *
 * Non-Responsibilities:
 *  - Per-frame logic
 *  - Rendering
 *  - Physics updates
 *
 * @return true if initialization succeeded, false otherwise.
 */
bool GameControlLoop::Init()
{
    // Example: TestChunkLoading::RunAllTests();
    // TODO: load player, enemies, items, world, etc.

    // SCRUM-130: Load default tileset for validation
    {
        TilesetLoader loader;
        auto tileset = loader.Load("src/Assets/Tiles/basic_tileset.json");

        if (!tileset)
        {
            Log::Error("GameControlLoop::Init - Failed to load default tileset");
            return false;
        }

        Log::Debug("GameControlLoop::Init - Default tileset loaded successfully");
    }

    return true;
}

/**
 * @brief Main game loop. Runs until `running` becomes false.
 *
 * Loop Structure:
 *  1. Calculate delta time
 *  2. Process input
 *  3. Run fixed-step physics updates
 *  4. Run variable-step game updates
 *  5. Render the frame
 */
void GameControlLoop::Run()
{
    if (!Init())
    {
        Log::Error("GameControlLoop::Run - Initialization failed");
        return;
    }

    running = true;
    prevCounter = SDL_GetPerformanceCounter();

    while (running)
    {
        Uint64 current = SDL_GetPerformanceCounter();
        double deltaSeconds = (current - prevCounter) / freq;
        prevCounter = current;

        float dt = static_cast<float>(deltaSeconds);
        accumulator += dt;

        ProcessInput();

        while (accumulator >= PHYSICS_STEP)
        {
            FixedUpdate(PHYSICS_STEP);
            accumulator -= PHYSICS_STEP;
        }

        Update(dt);
        Render();
    }

    Shutdown();
}

/**
 * @brief Performs cleanup after the main loop exits.
 *
 * Responsibilities:
 *  - Release resources
 *  - Shut down systems
 *  - Prepare engine for safe exit
 */
void GameControlLoop::Shutdown()
{
    running = false;
}

/**
 * @brief Handles user input and dispatches events.
 */
void GameControlLoop::ProcessInput()
{
    // TODO: hook into InputSystem / SDL events
}

/**
 * @brief Variable-step update for non-physics systems.
 *
 * @param dt Delta time in seconds.
 */
void GameControlLoop::Update(float dt)
{
    // TODO: non‑physics updates (AI, animations, etc.)
    (void)dt;
}

/**
 * @brief Fixed-step update for physics and movement.
 *
 * @param fixedDt Fixed timestep in seconds.
 */
void GameControlLoop::FixedUpdate(float fixedDt)
{
    // TODO: physics, movement, collisions
    (void)fixedDt;
}

/**
 * @brief Temporary ground collision logic.
 */
void GameControlLoop::ApplyGroundCollision(Player& player)
{
    // TODO: simple ground clamp / collision
    (void)player;
}

/**
 * @brief Renders the entire frame.
 *
 * Responsibilities:
 *  - Clear screen
 *  - Render world (tilemap, ground, player, enemies, items)
 *  - Render debug overlay
 *  - Present final frame
 */
void GameControlLoop::Render() const
{
    // Begin frame
    renderer->Clear();

    // WORLD RENDERING ---------------------------------------------------------

    // 1. Tilemap (SCRUM‑44 will enable this)
    // renderer->RenderTilemap(world.GetTilemap());

    // 2. Temporary ground (until tilemap fully replaces it)
    SDL_Rect ground = {0, 570, 800, 30};
    SDL_SetRenderDrawColor(renderer->GetSDLRenderer(), 0, 255, 0, 255);
    SDL_RenderFillRect(renderer->GetSDLRenderer(), &ground);

    // 3. Player
    renderer->RenderPlayer(*player);

    // 4. Enemies
    renderer->RenderEnemies(enemies);

    // 5. Dropped items
    renderer->RenderItems(dropSystem.GetItems());

    // DEBUG OVERLAY -----------------------------------------------------------
    DebugOverlay::Get().Draw(renderer->GetSDLRenderer());

    // End frame
    renderer->Present();
}


