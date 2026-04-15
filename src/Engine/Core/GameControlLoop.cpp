/**
 * ============================================================================
 * @file GameControlLoop.cpp
 * @brief Central runtime loop for the DungeonGame engine.
 *
 * RESPONSIBILITIES
 * ----------------
 * GameControlLoop owns and orchestrates ALL runtime systems:
 *
 *   • ECS registry + component manager
 *   • Fixed-step physics loop
 *   • Variable-step logic loop
 *   • Rendering pipeline
 *   • Runtime entity spawning (SpawnConductor)
 *   • Future: event-driven systems (triggers, timers, scripts)
 *   • Future: audio system
 *   • Future: UI system + game menus
 *
 * GameLoader performs static world construction and produces a LoadedGame.
 * GameControlLoop consumes that LoadedGame and becomes the authoritative
 * runtime owner of the world.
 *
 * ============================================================================
 *
 * ============================================================================
 * RUNTIME SYSTEM ARCHITECTURE — FUTURE EXPANSION MAP
 * ============================================================================
 *
 * This section documents not only the systems that exist today, but also
 * the systems that WILL exist as the engine evolves. This ensures that
 * future contributors understand the intended architecture and avoid
 * introducing drift or ad-hoc subsystems.
 *
 * ---------------------------------------------------------------------------
 * 1. LIGHTING SYSTEM (FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * Dynamic lighting belongs in the rendering pipeline. It will:
 *   • Read LightComponent + TransformComponent
 *   • Generate a lightmap (tile-based or pixel-based)
 *   • Apply flicker, attenuation, occlusion
 *   • Support torches, lava, fire, spells, emissive tiles
 *   • Run AFTER animation, BEFORE final render composite
 *
 * SystemOrder::Lighting will be added between Animation and Renderer.
 *
 * ---------------------------------------------------------------------------
 * 2. AUDIO SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Audio is a runtime system that:
 *   • Plays footsteps, ambient loops, UI sounds
 *   • Supports positional audio (listener = camera)
 *   • Reacts to ECS events (attacks, hits, pickups)
 *
 * AudioSystem will run in Update() before rendering.
 *
 * ---------------------------------------------------------------------------
 * 3. UI SYSTEM (FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * UI is a runtime overlay system:
 *   • HUD (health, mana, stamina)
 *   • Inventory UI
 *   • Dialogue boxes
 *   • Quest log
 *
 * Runs AFTER world rendering, BEFORE DebugOverlay.
 *
 * ---------------------------------------------------------------------------
 * 4. MENU / GAME STATE SYSTEM (FUTURE — LOGIC + RENDER)
 * ---------------------------------------------------------------------------
 * Handles:
 *   • Pause menu
 *   • Settings menu
 *   • Save/load screens
 *   • Game state transitions (loading, paused, running)
 *
 * Integrates with input + rendering.
 *
 * ---------------------------------------------------------------------------
 * 5. EVENT SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Central dispatcher for:
 *   • Room triggers
 *   • Timers
 *   • Scripted events
 *   • Area entry/exit
 *   • Quest triggers
 *
 * EventSystem will enqueue SpawnRequests into g_Spawner.
 *
 * ---------------------------------------------------------------------------
 * 6. SCRIPTING SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Provides high-level control:
 *   • Lua/Python/custom DSL
 *   • Cutscenes
 *   • Quest logic
 *   • AI behaviors
 *
 * Runs early in Update() to enqueue actions/spawns.
 *
 * ---------------------------------------------------------------------------
 * 7. PARTICLE SYSTEM (FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * Handles:
 *   • Fire embers
 *   • Smoke
 *   • Sparks
 *   • Magic effects
 *   • Weather particles
 *
 * Runs AFTER lighting, BEFORE UI.
 *
 * ---------------------------------------------------------------------------
 * 8. WEATHER SYSTEM (FUTURE — LOGIC + RENDER)
 * ---------------------------------------------------------------------------
 * Controls:
 *   • Rain, snow, fog, wind
 *   • Ambient light color shifts
 *   • Weather-based particle emitters
 *
 * Logic updates in Update(), rendering in Render().
 *
 * ---------------------------------------------------------------------------
 * 9. POST-PROCESSING SYSTEM (FUTURE — FINAL RENDER PASS)
 * ---------------------------------------------------------------------------
 * Applies screen-space effects:
 *   • Bloom
 *   • Vignette
 *   • CRT filters
 *   • Color grading
 *
 * Runs AFTER RendererSystem, BEFORE UI.
 *
 * ---------------------------------------------------------------------------
 * 10. SAVE/LOAD SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Serializes:
 *   • ECS registry
 *   • Components
 *   • World state
 *   • Player state
 *
 * Triggered by menu or script events.
 *
 * ---------------------------------------------------------------------------
 * 11. SPAWN SYSTEM (CURRENT + FUTURE)
 * ---------------------------------------------------------------------------
 * SpawnConductor is called:
 *   • In Init() for static spawns
 *   • In Update() for dynamic spawns
 *
 * Future event systems will enqueue SpawnRequests into g_Spawner.
 *
 * ---------------------------------------------------------------------------
 * SUMMARY
 * ---------------------------------------------------------------------------
 * GameControlLoop is the central conductor of the runtime engine.
 * ALL runtime systems — logic, physics, rendering, audio, UI, events,
 * scripting, particles, lighting, post-processing — belong here.
 *
 * This documentation ensures that future contributors understand not only
 * the current architecture, but the intended long-term structure.
 *
 * ============================================================================
 */

#include "GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
#include "ECS/SystemOrder.h"
#include "ECS/ComponentManager.h"

#include "ECS/Systems/AISystem.h"
#include "ECS/Systems/AnimationSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/InputSystem.h"
#include "ECS/Systems/NetworkSystem.h"
#include "ECS/Systems/CameraSystem.h"
#include "ECS/Systems/CollisionSystem.h"
#include "ECS/Systems/CombatSystem.h"
#include "ECS/Systems/DamageSystem.h"
#include "ECS/Systems/EntityStateSystem.h"
#include "ECS/Systems/FacingSystem.h"
#include "ECS/Systems/AnimationSelectionSystem.h"
#include "ECS/Systems/MovementSystem.h"
#include "ECS/Systems/PhysicsPostSystem.h"
#include "ECS/Systems/PhysicsMovementSystem.h"

#include "Game/World/SpawnConductor.h"
#include "Game/World/Spawner.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "Game/World/EntityLoader.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

using namespace ECS;

namespace
{
    constexpr float PHYSICS_STEP = 1.0f / 60.0f;
}

namespace Game
{
    ECS::EntityRegistry   g_EntityRegistry;
    ECS::ComponentManager g_ComponentManager;
    ECS::SystemManager    systemManager;

    static SystemLoader*  g_SystemLoader = nullptr;
    static Spawner        g_Spawner;

    GameControlLoop::GameControlLoop(Engine::Renderer* renderer)
        : renderer(renderer)
        , tilemap()
    {
        prevCounter = SDL_GetPerformanceCounter();
        freq        = static_cast<double>(SDL_GetPerformanceFrequency());
    }

    // ============================================================================
    // INITIALIZATION -  Game Control Loop 
    // ============================================================================
    bool GameControlLoop::Init(LoadedGame game,
                               SystemLoader* systemLoader)
    {
        g_SystemLoader = systemLoader;
        entityLoader = std::make_unique<Game::EntityLoader>(
            g_EntityRegistry,
            g_ComponentManager,
            renderer->GetTextureManager()
        );
                uiManager = std::make_unique<Game::UIManager>();

        // Starts the UI system used only for UI mode.



        Log::Info("GameLoop","[GameLoop] Entering game loop init...");
        DebugOverlay::Get().ApplyConfig(DebugConfig::Get());

        tilemap         = std::move(game.tilemap);
        worldGrid       = std::move(game.worldGrid);
        collisionOracle = std::make_unique<TilemapCollision>(&worldGrid);

        int screenW = renderer->GetLogicalWidth();
        int screenH = renderer->GetLogicalHeight();

        systemManager.AddSystem<InputSystem>(SystemOrder::Input);
        systemManager.AddSystem<NetworkSystem>(SystemOrder::Network);
        systemManager.AddSystem<AISystem>(SystemOrder::AI);
        systemManager.AddSystem<PhysicsMovementSystem>(SystemOrder::PhysicsMovement);

        auto& collisionSystem =
            systemManager.AddSystem<CollisionSystem>(SystemOrder::Collision);
        collisionSystem.SetCollisionOracle(collisionOracle.get());

        systemManager.AddSystem<PhysicsPostSystem>(SystemOrder::PhysicsPost);
        systemManager.AddSystem<CombatSystem>(SystemOrder::Combat);
        systemManager.AddSystem<DamageSystem>(SystemOrder::Damage);
        systemManager.AddSystem<FacingSystem>(SystemOrder::Facing);
        systemManager.AddSystem<MovementSystem>(SystemOrder::Movement);
        systemManager.AddSystem<EntityStateSystem>(SystemOrder::EntityState);
        systemManager.AddSystem<AnimationSelectionSystem>(SystemOrder::AnimationSelect);
        systemManager.AddSystem<AnimationSystem>(SystemOrder::Animation);

        auto& cameraSystem =
            systemManager.AddSystem<CameraSystem>(
                SystemOrder::Camera,
                &tilemap,
                static_cast<float>(screenW),
                static_cast<float>(screenH));
        cameraSystem.SetCamera(&camera);

        cameraSystem.SetViewportSource(renderer);

        auto& rendererSystem =
            systemManager.AddSystem<RendererSystem>(SystemOrder::Renderer);
        rendererSystem.SetCamera(&camera);
        rendererSystem.SetRenderer(renderer);
        rendererSystem.SetWorld(&worldGrid);
        rendererSystem.SetTileRenderer(renderer->GetTileRenderer());

        Log::Debug("GameControlLoop::Init - ECS systems registered with pre-loaded world");

        // STATIC SPAWNS
        Log::Info("GameLoop", "Processing static spawns from LoadedGame...");
        for (const auto& req : game.pendingSpawns)
        {
            SpawnConductor::Execute(req,
                                    g_EntityRegistry,
                                    g_ComponentManager,
                                    *entityLoader,
                                    *g_SystemLoader,
                                    tilemap);
        }
//EnterUIMode(); 


        return true;
    }

    void GameControlLoop::Run()
    {
        running     = true;
        prevCounter = SDL_GetPerformanceCounter();

        while (running)
        {
            Uint64 current      = SDL_GetPerformanceCounter();
            double deltaSeconds = (current - prevCounter) / freq;
            prevCounter         = current;

            float dt = static_cast<float>(deltaSeconds);
            accumulator += dt;

            ProcessInput();

            // Only run physics in gameplay mode
            // Skips physics when in UI mode to freeze gameplay state.
            // Rendering still runs so UI + world remain visible.
         if (m_mode == GameMode::Gameplay)
        {
            while (accumulator >= PHYSICS_STEP)
            {
                FixedUpdate(PHYSICS_STEP);
                accumulator -= PHYSICS_STEP;
            }
        }

            Update(dt);
            Render();
        }

        Shutdown();
    }

    void GameControlLoop::Update(float dt)
    {
        // Only process runtime spawns during gameplay.
        if (m_mode == GameMode::Gameplay)
        {
        // DYNAMIC SPAWNS
        if (g_Spawner.HasPending())
        {
            auto pending = g_Spawner.Consume();
            for (const auto& req : pending)
            {
                SpawnConductor::Execute(req,
                                        g_EntityRegistry,
                                        g_ComponentManager,
                                        *entityLoader,
                                        *g_SystemLoader,
                                        tilemap);
            }
        }

        // FUTURE: EventSystem, ScriptingSystem, AudioSystem, WeatherSystem, etc.
        // Only run gameplay logic in Gameplay mode
        // Prevents AI, combat, movement, etc. from updating in UI mode.
        // ensures gameplay is completely frozen.
        // This supports the task by freezing AI, combat, movement, and similar systems in UI mode.
            systemManager.UpdateLogicSystems(g_EntityRegistry, g_ComponentManager, dt);
        }

        //only removes entities already marked for destruction.
        // This helps keep ECS storage valid and avoids stale component data.
        g_ComponentManager.CleanupDestroyedEntities(g_EntityRegistry);
    }

    void GameControlLoop::FixedUpdate(float fixedDt)
    {
        systemManager.UpdateAll(g_EntityRegistry, g_ComponentManager, fixedDt);
    }

    void GameControlLoop::Render() const
    {
        renderer->Clear();
        
        systemManager.UpdateRenderSystems(g_EntityRegistry, g_ComponentManager, 0.0f);
         // UI is drawn on top of the world only when UI mode is active.
        // This supports the task by keeping rendering active while gameplay is frozen.
        if (m_mode == GameMode::UI && uiManager)
        {
            uiManager->Render(renderer,
                              renderer->GetLogicalWidth(),
                              renderer->GetLogicalHeight());
        }
        DebugOverlay::Get().Draw(renderer->GetSDLRenderer());
        renderer->Present();
    }

    void GameControlLoop::ProcessInput()
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT){
                running = false;
                continue;
            }

            // While in UI mode, input is routed to the UI manager first.
            // This supports the task by giving UI mode its own input path.
            if (m_mode == GameMode::UI)
            {
                if (uiManager && uiManager->HandleEvent(e))
                {
                    ExitUIMode();
                }

                continue;
            }

            // Enter UI mode from gameplay using ESC.
            // repeat == 0 prevents accidental rapid toggling if the key is held down.
            if (e.type == SDL_KEYDOWN &&
                e.key.repeat == 0 &&
                e.key.keysym.sym == SDLK_ESCAPE)
            {
                EnterUIMode();
                continue;
            }

            // Gameplay input still flows normally outside UI mode.
            // ECS gameplay systems remain responsible for actual gameplay behavior.
        }
    }

    void GameControlLoop::DrawSpawnDebugOverlay(SDL_Renderer* /*sdlRenderer*/) const
    {
        // Intentionally left empty.
        // This hook exists for future debugging overlays:
        //   • Visualize spawn points
        //   • Show biome spawn radii
        //   • Show trigger volumes
        //   • Show pending spawn queues
        //
        // The overlay will be drawn AFTER world rendering and BEFORE UI.
    }
    void GameControlLoop::EnterUIMode()
{
    // Switches into UI mode and clears leftover physics time.
    m_mode = GameMode::UI;
    accumulator = 0.0f;
}

// Switches the game into UI mode.
// Freezes gameplay systems but keeps rendering active.

void GameControlLoop::ExitUIMode()
{
    // Returns to gameplay mode and clears leftover physics time.
    m_mode = GameMode::Gameplay;
    accumulator = 0.0f;
}

// Returns the game back to normal gameplay mode.
// Re-enables physics and logic updates.


    void GameControlLoop::Shutdown()
    {
        running = false;
    }

}

