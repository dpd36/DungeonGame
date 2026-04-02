/**
 * @file GameControlLoop.cpp
 * @brief Central game loop, fixed-step physics, variable-step logic, and rendering.
 *
 * GameControlLoop orchestrates input, physics, AI, collision resolution,
 * rendering, and subsystem coordination. It owns the Player instance and
 * manages all active enemies and items. This module is the highest-level
 * runtime controller in the engine.
 *
 * @note 2026-03-10 (SCRUM‑130)
 *       - Integrated TilesetLoader validation.
 *       - Added temporary test tilemap generation.
 *       - Introduced SpawnSafetySystem for safe entity spawning.
 *
 * @note 2026-03-13 (SCRUM‑132)
 *       - Updated player spawn logic to use TextureManager for collision box sizing.
 *       - Added enemy spawning with spawn safety.
 *       - Improved logging and initialization order.
 *
 * @note 2026-03-16 (Runtime Validation Cleanup)
 *       - Removed all std::cout debug output from input and initialization.
 *       - Standardized physics update order (input → fixed physics → variable logic → render).
 *       - Updated enemy integration to use temporary Enemy::Update(dt, player) signature.
 *       - Prepared GameControlLoop for upcoming ECS migration and unified collision layer.
 */
#include "Game/World/Generation/Levelgenerator.h" // NEW: temporary test hook for procedural generation
#include "Engine/Core/GameControlLoop.h"
#include "Engine/Resources/TilesetLoader.h"
#include "Game/World/TilemapLoader.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Physics/CollisionSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/World/SpawnSafetySystem.h"
#include "Engine/Rendering/TextureManager.h"
#include <format>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL.h>
// Enables use of TTF_Font, TTF_OpenFont, TTF_RenderText_Solid, etc.

// ============================================================================
// Constructor
// ----------------------------------------------------------------------------
// Initializes timing counters and creates the player.
// ============================================================================
GameControlLoop::GameControlLoop(Renderer* renderer)
    : renderer(renderer), tilemap(0, 0, 0, 0), // init with placeholder values.
      currentState(nullptr),
      currentGameState(GameState::MENU)
{
    prevCounter = SDL_GetPerformanceCounter();
    freq = static_cast<double>(SDL_GetPerformanceFrequency());
    window = renderer->GetWindow();
}

// ============================================================================
// Init
// ----------------------------------------------------------------------------
// Loads essential resources and starts with the main menu state.
// ============================================================================
bool GameControlLoop::Init()
{
    // SCRUM‑130: Validate tileset loading
    {
        TilesetLoader loader;
        auto tileset = loader.Load("assets/Tiles/tileset_basic.json");

        if (!tileset)
        {
            Log::Error("GameControlLoop::Init - Failed to load default tileset");
            return false;
        }

        Log::Debug("GameControlLoop::Init - Default tileset loaded successfully");
    }

    // Initialize the tilemap (will be used by gameplay states)
    {
        tilemap = Tilemap(50, 40, 16, 16); // width, height, tile size

        // Ensure everything starts non-solid
        for (int y = 0; y < tilemap.GetHeight(); ++y)
        {
            for (int x = 0; x < tilemap.GetWidth(); ++x)
            {
                tilemap.GetTile(x, y).isSolid = false;
            }
        }

        // Make tileY = 35 the ground row 
        int groundRow = 35;

        for (int x = 0; x < tilemap.GetWidth(); ++x)
        {
            tilemap.GetTile(x, groundRow).isSolid = true;
        }

        Log::Debug("GameControlLoop::Init - Tilemap initialized");
    }

    // Create and enter the main menu state
    currentState = new MainMenuState(window, renderer);
    if (!currentState)
    {
        Log::Error("GameControlLoop::Init - Failed to create MainMenuState");
        return false;
    }

    currentState->OnEnter();
    Log::Debug("GameControlLoop::Init - Main menu state created and entered");

    return true;
}

// ============================================================================
// Run
// ----------------------------------------------------------------------------
// Main game loop using accumulator-based fixed timestep.
// ============================================================================
void GameControlLoop::Run()
{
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

        // Fixed-step physics (only during gameplay)
        if (currentGameState == GameState::PLAYING)
        {
            while (accumulator >= PHYSICS_STEP)
            {
                FixedUpdate(PHYSICS_STEP);
                accumulator -= PHYSICS_STEP;
            }
        }

        // Variable-step logic
        Update(dt);

        // Render
        Render();

        // Handle state transitions
        if (currentState)
        {
            GameState nextState = currentState->GetNextState();
            StateAction requestedAction = currentState->GetRequestedAction();

            if (nextState != GameState::NO_CHANGE)
            {
                // Transition to a new state
                currentState->OnExit();
                
                IGameState* oldState = currentState;
                currentState = nullptr;

                // Special handling for resuming from pause
                if (nextState == GameState::PLAYING && 
                    currentGameState == GameState::PAUSED && 
                    requestedAction == StateAction::RESUME_GAME && 
                    previousState != nullptr)
                {
                    // Resume the previous playing state without reinitializing
                    currentState = previousState;
                    previousState = nullptr;
                    delete oldState;  // Delete the pause state
                    currentState->OnEnter();
                    continue;  // Skip to next loop iteration to avoid reinitializing gameplay
                }

                currentGameState = nextState;

                switch (nextState)
                {
                    case GameState::MENU:
                        currentState = new MainMenuState(window, renderer);
                        break;
                    case GameState::PLAYING:
                    {
                        // Initialize player
                        if (player)
                        {
                            delete player;
                            player = nullptr;
                        }

                        float spawnX = 100.0f;
                        float spawnY = 560.0f;

                        int spriteW = 0;
                        int spriteH = 0;
                        renderer->GetTextureManager().QueryTextureSize("player", spriteW, spriteH);

                        constexpr float COLLISION_SCALE = 0.55f;
                        float collisionW = spriteW * COLLISION_SCALE;
                        float collisionH = spriteH * COLLISION_SCALE;

                        float safeY = SpawnSafetySystem::AdjustSpawnY(spawnX, spawnY, collisionH, tilemap);
                        player = new Player(spawnX, safeY, collisionW, collisionH);

                        // Initialize enemies
                        enemies.clear();
                        enemies.emplace_back(Enemy(300.0f, SpawnSafetySystem::AdjustSpawnY(300.0f, 560.0f, 32.0f, tilemap)));
                        enemies.emplace_back(Enemy(450.0f, SpawnSafetySystem::AdjustSpawnY(450.0f, 560.0f, 32.0f, tilemap)));

                        // Clear any previous loot
                        dropSystem.Clear();

                        // Create playing state with game systems
                        currentState = new PlayingState(player, &enemies, &tilemap, &dropSystem, renderer);
                        
                        // Clean up old state
                        if (previousState)
                        {
                            delete previousState;
                            previousState = nullptr;
                        }
                        break;
                    }
                    case GameState::PAUSED:
                        // Save the current playing state before transitioning to pause
                        if (previousState)
                        {
                            delete previousState;
                        }
                        previousState = oldState;
                        oldState = nullptr;
                        currentState = new PauseState(renderer->GetSDLRenderer());
                        break;
                    default:
                        break;
                }

                if (currentState)
                {
                    currentState->OnEnter();
                }

                delete oldState;  // Delete any remaining old state
            }

            // Handle state actions (like quit)
            if (requestedAction == StateAction::QUIT_APPLICATION)
            {
                running = false;
            }
        }
    }

    Shutdown();
}

// ============================================================================
// Shutdown
// ----------------------------------------------------------------------------
// Cleans up dynamically allocated resources.
// ============================================================================
void GameControlLoop::Shutdown()
{
    running = false;

    delete player;
    player = nullptr;

    if (currentState)
    {
        delete currentState;
        currentState = nullptr;
    }

    if (previousState)
    {
        delete previousState;
        previousState = nullptr;
    }
}

// ============================================================================
// ProcessInput
// ----------------------------------------------------------------------------
// Handles SDL events (quit, debug logging).
// ============================================================================
void GameControlLoop::ProcessInput()
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
        if (e.type == SDL_QUIT)
            running = false;

        if (e.type == SDL_KEYDOWN)
        {
            Log::Debug(
                std::string("Input: Key pressed: ") +
                SDL_GetKeyName(e.key.keysym.sym)
            );
        }

        if (e.type == SDL_MOUSEBUTTONDOWN)
        {
            Log::Debug("Input: Mouse click");
        }
    }

    // Get keyboard state and delegate to current state
    const Uint8* keys = SDL_GetKeyboardState(NULL);
    if (currentState)
    {
        currentState->HandleEvents(keys);
    }
}

// ============================================================================
// Update (variable timestep)
// ----------------------------------------------------------------------------
// Handles non-physics logic: player FSM, enemy AI, item updates.
// ============================================================================
void GameControlLoop::Update(float dt)
{
    // Delegate to current state
    if (currentState)
    {
        currentState->Update(dt);
    }

    // Only run gameplay logic for PLAYING state
    if (currentGameState != GameState::PLAYING)
        return;

    // Enemy AI runs in variable timestep (uses player position for decisions)
    if (player)
    {
        for (auto& enemy : enemies)
            enemy.Update(dt, *player);
    }
}

// ============================================================================
// FixedUpdate (fixed timestep)
// ----------------------------------------------------------------------------
// Handles deterministic physics: movement + tile collisions.
// ============================================================================
void GameControlLoop::FixedUpdate(float fixedDt)
{
    // Only run physics during PLAYING state
    if (currentGameState != GameState::PLAYING)
        return;

    // ----------------------------
    // Player Physics + Collision
    // ----------------------------
    if (player)
    {
        // --------------------------------------------------------------------
        // 1. Player physics (gravity + FSM + movement)
        // --------------------------------------------------------------------
        player->UpdatePhysics(fixedDt);

        // --------------------------------------------------------------------
        // 2. FINAL VELOCITY CLAMP (CRITICAL)
        // --------------------------------------------------------------------
        // The FSM overwrites fall speed inside Player::UpdatePhysics.
        // If we do not clamp here, collision sees an unclamped velocity
        // (e.g., 700), causing tunneling through the floor.
        player->velocityY = std::min(player->velocityY, player->MAX_FALL_SPEED);

        // --------------------------------------------------------------------
        // 3. Build AABB from updated position
        // --------------------------------------------------------------------
        AABB box = player->GetAABB();

        // --------------------------------------------------------------------
        // 4. Reset grounded state (collision resolver will set it)
        // --------------------------------------------------------------------
        bool grounded = false;

        // --------------------------------------------------------------------
        // 5. Resolve collisions (writes into box, vx, vy, grounded)
        // --------------------------------------------------------------------
        float vx = player->velocityX;
        float vy = player->velocityY;

        ResolveTileCollisionsFloat(box, vx, vy, fixedDt, grounded, tilemap);

        // --------------------------------------------------------------------
        // 6. Apply corrected physics back to player
        // --------------------------------------------------------------------
        player->positionX = box.x + box.w * 0.5f; // feet-centered X
        player->positionY = box.y + box.h;        // feet Y
        player->velocityX = vx;
        player->velocityY = vy;
        player->SetOnGround(grounded);
    }

    // ----------------------------
    // Combat Resolution
    // ----------------------------
    if (player)
    {
        for (auto it = enemies.begin(); it != enemies.end(); )
        {
            AABB e = it->GetAABB();

            if (player->combat.CheckAndApplyDamageToEnemy(e.x, e.y, e.w, e.h))
            {
                bool fromRight = player->GetX() > it->GetX();
                it->ApplyKnockback(fromRight);
                it->TakeDamage(player->combat.ATTACK_DAMAGE);

                if (it->IsDead())
                {
                    auto loot = it->GenerateLoot();
                    for (auto& item : loot)
                        dropSystem.AddItem(std::move(item));

                    it = enemies.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }
}

// ============================================================================
// Render
// ----------------------------------------------------------------------------
// Draws world, player, enemies, items, and debug overlay.
// ============================================================================
void GameControlLoop::Render() const
{
    renderer->Clear();

    // Delegate to current state for rendering
    if (currentState)
    {
        currentState->Render(renderer->GetSDLRenderer());
    }
    else if (currentGameState == GameState::PLAYING)
    {
        // TEMPORARY GROUND (until tilemap rendering is complete)
        SDL_Rect ground = {0, 560, 800, 40};
        SDL_SetRenderDrawColor(renderer->GetSDLRenderer(), 0, 255, 0, 255);
        SDL_RenderFillRect(renderer->GetSDLRenderer(), &ground);

        // Player
        if (player)
            renderer->RenderPlayer(*player);

        // Enemies
        renderer->RenderEnemies(enemies);

        // Items
        renderer->RenderItems(dropSystem.GetItems());
    }

    // Debug overlay
    DebugOverlay::Get().Draw(renderer->GetSDLRenderer());

    renderer->Present();
}
