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
 *
  * @note 2026-03-18 (SCRUM‑163)
 *       - Integrated ECS SystemManager into GameControlLoop.
 *       - Added SystemOrder.h for centralized system ordering.
 *       - Registered AI, Physics, Animation, and Renderer systems.
 *       - Replaced direct update logic with ECS pipeline execution.
 *       - Updated documentation to reflect ECS integration.
 * */

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
#include "ECS/SystemOrder.h"
#include "ECS/ComponentManager.h"

#include "ECS/Systems/AISystem.h"
#include "ECS/Systems/AnimationSystem.h"
#include "ECS/Systems/PhysicsSystem.h"
#include "ECS/Systems/RendererSystem.h"

#include "Engine/Core/GameControlLoop.h"
#include "Engine/Resources/TilesetLoader.h"
#include "Game/World/TilemapLoader.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Physics/CollisionSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/World/SpawnSafetySystem.h"
#include "Engine/Rendering/TextureManager.h"
#include <format>

using namespace ECS;


// ============================================================================
// Global ECS registry
// ----------------------------------------------------------------------------
// Same pattern as Renderer, TextureManager, etc.
// ============================================================================
ECS::EntityRegistry g_EntityRegistry;
ECS::ComponentManager g_ComponentManager;
ECS::SystemManager systemManager;


// ============================================================================
// Constructor
// ----------------------------------------------------------------------------
// Initializes timing counters and creates the player.
// ============================================================================
GameControlLoop::GameControlLoop(Renderer* renderer)
    : renderer(renderer), tilemap(0, 0, 0, 0) // init with placeholder values.
{
    prevCounter = SDL_GetPerformanceCounter();
    freq = static_cast<double>(SDL_GetPerformanceFrequency());
}

// ============================================================================
// Init
// ----------------------------------------------------------------------------
// Initializes engine subsystems, loads tileset, spawns entities, and registers
// ECS systems into the SystemManager. SCRUM‑163 integrates the ECS execution
// pipeline into the GameControlLoop, enabling modular system updates.
// ============================================================================
bool GameControlLoop::Init()
{
    {
        // ECS registry is now available for systems and component storage

        // InitRenderer();
        // InitTextureManager();
        // InitDebugOverlay();
        // InitTilemapLoader();
        // InitInput();

    }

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

    // ------------------------------------------------------------------------
    // TEMP: Create test tilemap (will be replaced by real map loading)
    // ------------------------------------------------------------------------
    {
        //TilemapLoader mapLoader;
        //tilemap = mapLoader.LoadTestMap();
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
    }

    // ------------------------------------------------------------------------
    // Spawn Player (with spawn safety net)
    // ------------------------------------------------------------------------
    {
        float spawnX = 100.0f;
        float spawnY = 100.0f;

        // Query actual sprite size from TextureManager
        int spriteW = 0;
        int spriteH = 0;
        auto& texMgr = renderer->GetTextureManager();
        texMgr.QueryTextureSize("player", spriteW, spriteH);

        constexpr float COLLISION_SCALE = 0.55f;
        float collisionW = spriteW * COLLISION_SCALE;
        float collisionH = spriteH * COLLISION_SCALE;

        // Adjust spawnY to ensure the player doesn't spawn inside solid tiles
        float safeY = SpawnSafetySystem::AdjustSpawnY(
            spawnX,
            spawnY,
            tilemap
        );

        player = new Player(spawnX, spawnY, collisionW, collisionH);

        if (!player)
        {
            Log::Error("GameControlLoop::Init - Failed to spawn player");
            return false;
        }

        Log::Debug("GameControlLoop::Init - Player spawned at (" +
                   std::to_string(spawnX) + ", " +
                   std::to_string(safeY) + ")");
    }

    // ------------------------------------------------------------------------
    // TEMP: Spawn one enemy (with spawn safety net)
    // ------------------------------------------------------------------------
    {
        float spawnX = 300.0f;
        float spawnY = 560.0f;

        float safeY = SpawnSafetySystem::AdjustSpawnY(
            spawnX,
            spawnY,
            tilemap
        );

        enemies.emplace_back(Enemy(spawnX, safeY));

        Log::Debug("GameControlLoop::Init - Enemy spawned at (" +
                   std::to_string(spawnX) + ", " +
                   std::to_string(safeY) + ")");
    }

    // ------------------------------------------------------------------------
    // SCRUM‑163: Register ECS systems
    // ------------------------------------------------------------------------
    systemManager.AddSystem<AISystem>(SystemOrder::systemOrder_AI);
    systemManager.AddSystem<PhysicsSystem>(SystemOrder::systemOrder_Physics);
    systemManager.AddSystem<AnimationSystem>(SystemOrder::systemOrder_Animation);
    systemManager.AddSystem<RendererSystem>(SystemOrder::systemOrder_Renderer);

    Log::Debug("GameControlLoop::Init - ECS systems registered");

    return true;
}

// ============================================================================
// Run
// ----------------------------------------------------------------------------
// Main game loop using accumulator-based fixed timestep. SCRUM‑163 integrates
// ECS SystemManager execution into the loop, replacing ad-hoc update calls.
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

        // Fixed-step physics
        while (accumulator >= PHYSICS_STEP)
        {
            FixedUpdate(PHYSICS_STEP);
            accumulator -= PHYSICS_STEP;
        }

        // Variable-step logic
        Update(dt);

        // Render
        Render();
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
}

// ============================================================================
// Update (variable timestep)
// ----------------------------------------------------------------------------
// SCRUM‑163: Delegates variable-step logic to ECS systems via SystemManager.
// ============================================================================
void GameControlLoop::Update(float dt)
{
    systemManager.UpdateAll(g_EntityRegistry, g_ComponentManager, dt);

}

// ============================================================================
// FixedUpdate (fixed timestep)
// ----------------------------------------------------------------------------
// SCRUM‑163: Delegates deterministic physics updates to ECS systems.
// ============================================================================
void GameControlLoop::FixedUpdate(float fixedDt)
{
    systemManager.UpdateAll(g_EntityRegistry, g_ComponentManager, fixedDt);

}

// ============================================================================
// Render
// ----------------------------------------------------------------------------
// Draws world, player, enemies, items, and debug overlay. Rendering will be
// migrated into RendererSystem in a future sprint (post SCRUM‑163).
// ============================================================================
void GameControlLoop::Render() const
{
    renderer->Clear();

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

    // Debug overlay
    DebugOverlay::Get().Draw(renderer->GetSDLRenderer());

    renderer->Present();
}
