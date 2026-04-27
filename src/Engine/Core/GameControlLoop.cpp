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
 *   • UI runtime system (UIManager + UIScreens)
 *   • Menu flow (Main Menu, Pause Menu, confirmation dialogs)
 *   • Future: event-driven systems (triggers, timers, scripts)
 *   • Future: audio system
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
 * 3. UI SYSTEM (CURRENT + FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * UI is a runtime overlay system:
 *   • CURRENT:
 *       - UIManager + UIScreen stack
 *       - UIScreen navigation (keyboard-driven selection + activation)
 *       - UIButton-based widgets (MenuUIButton)
 *       - UITextCache-based text rendering (pre-rendered, cached textures)
 *       - MainMenuScreen, PauseMenuScreen, ConfirmationDialogScreen
 *       - UI mode that freezes gameplay logic/physics
 *       - UI overlay rendering after world, before DebugOverlay
 *   • FUTURE:
 *       - HUD (health, mana, stamina)
 *       - Inventory UI
 *       - Dialogue boxes
 *       - Quest log
 *       - More reusable dialog types (text input, multi-option, etc.)
 *
 * Runs AFTER world rendering, BEFORE DebugOverlay.
 *
 * ---------------------------------------------------------------------------
 * 4. MENU / GAME STATE SYSTEM (CURRENT + FUTURE — LOGIC + RENDER)
 * ---------------------------------------------------------------------------
 * Handles:
 *   • Main menu (entry point)
 *   • Pause menu (ESC from gameplay)
 *   • Confirmation dialogs (Quit to Main Menu, Exit Game, etc.)
 *   • Settings menu (future)
 *   • Save/load screens (future)
 *   • Game state transitions (loading, paused, running)
 *
 * Integrates with input + rendering via:
 *   • GameMode (Gameplay vs UI)
 *   • UIManager screen stack
 *   • UIScreen callbacks (std::function-based)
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
 * The UI and menu systems are integrated as first-class runtime systems:
 *   • GameMode controls whether gameplay or UI logic runs.
 *   • UIManager owns a stack of UIScreens (MainMenu, Pause, dialogs, etc.).
 *   • UIScreens expose callbacks (std::function) for game-level actions.
 *   • World rendering continues behind UI to support overlays.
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

#include "ECS/Systems/AI/AISenseSystem.h"
#include "ECS/Systems/AI/AIStateSystem.h"
#include "ECS/Systems/AI/AICombatSystem.h"
#include "ECS/Systems/AI/AIMovementSystem.h"
#include "ECS/Systems/AI/AISeparationSystem.h"
#include "ECS/Systems/SoftSeparationSystem.h"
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
#include "ECS/Systems/CorpseSystem.h"
#include "ECS/Systems/LightingSystem.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/HUDSystem.h"
#include "ECS/Systems/DropSystem.h"
#include "ECS/Systems/PickupSystem.h"
#include "ECS/Systems/PotionUseSystem.h"
#include "ECS/Systems/AudioSystem.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"

#include "Game/UI/UIManager.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/PauseMenuScreen.h"
#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/ConfirmationDialogScreen.h"
#include "Game/UI/InventoryScreen.h"
#include "Game/UI/DebugConsoleUI.h"
#include "Game/Debug/DebugCommandExecutor.h"
#include "Game/UI/UITextCache.h"
#include "Game/World/SpawnConductor.h"
#include "Game/World/Spawner.h"
#include "Game/System/SystemLoader/SystemLoader.h"
#include "Game/World/EntityLoader.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/InventoryComponent.h"
#include "ECS/Components/PotionUseRequestComponent.h"
#include "Game/Debug/DebugCommandExecutor.h"
#include "Game/Debug/DebugContext.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Rendering/TextureManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Paths.h"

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
        , m_mode(GameMode::Gameplay)
        , running(false)
        , accumulator(0.0f)
    {
        prevCounter = SDL_GetPerformanceCounter();
        freq        = static_cast<double>(SDL_GetPerformanceFrequency());
    }

    // ============================================================================
    // Init
    // ----------------------------------------------------------------------------
    // Registers all ECS systems, wires renderer and camera, constructs the
    // UIManager, and processes static spawns from the LoadedGame.
    //
    // UIManager is a GAME-LEVEL runtime system, not an ECS system. It is owned
    // directly by GameControlLoop and updated/rendered explicitly.
    //
    // This method also wires the initial MainMenuScreen using the new UI
    // architecture:
    //   • MainMenuScreen is a UIScreen with MenuUIButton-based entries.
    //   • Callbacks (m_onStartGame, m_onSettings, etc.) are std::function fields.
    //   • GameControlLoop wires these callbacks to game-level actions.
    // ============================================================================
    bool GameControlLoop::Init(LoadedGame game,
                            SystemLoader* systemLoader,
                            Game::AudioManager* audioManager)
    {
        g_SystemLoader = systemLoader;
        m_audioManager = audioManager;

        Log::Info("GameLoop","[GameLoop] Entering game loop init...");
        DebugOverlay::Get().ApplyConfig(DebugConfig::Get());

        LoadWorld(std::move(game));

        int screenW = renderer->GetLogicalWidth();
        int screenH = renderer->GetLogicalHeight();

        auto& inputSystem =
            systemManager.AddSystem<InputSystem>(SystemOrder::Input);
        systemManager.AddSystem<NetworkSystem>(SystemOrder::Network);

        systemManager.AddSystem<AISenseSystem>(SystemOrder::AISense);
        systemManager.AddSystem<AIStateSystem>(SystemOrder::AIState);

        auto& aiCombatSystem =
            systemManager.AddSystem<AICombatSystem>(SystemOrder::AICombat);
        aiCombatSystem.SetSpawner(&g_Spawner);

        auto& aiMovementSystem =
            systemManager.AddSystem<AIMovementSystem>(SystemOrder::AIMovement);
        aiMovementSystem.SetCollisionOracle(collisionOracle.get());

        systemManager.AddSystem<AISeparationSystem>(SystemOrder::AISeparation);

        systemManager.AddSystem<SoftSeparationSystem>(
            SystemOrder::PlayerEnemySeparation
        );

        systemManager.AddSystem<PhysicsMovementSystem>(SystemOrder::PhysicsMovement);

        auto& collisionSystem =
            systemManager.AddSystem<CollisionSystem>(SystemOrder::Collision);
        collisionSystem.SetCollisionOracle(collisionOracle.get());

        systemManager.AddSystem<PhysicsPostSystem>(SystemOrder::PhysicsPost);

        auto& combatSystem =
            systemManager.AddSystem<CombatSystem>(SystemOrder::Combat);

        auto& damageSystem =
            systemManager.AddSystem<DamageSystem>(SystemOrder::Damage);

        auto hitstopCallback =
            [this](float seconds)
            {
                RequestHitstop(seconds);
            };

        combatSystem.SetHitstopCallback(hitstopCallback);
        damageSystem.SetHitstopCallback(hitstopCallback);

        auto& dropSystem =
            systemManager.AddSystem<DropSystem>(SystemOrder::Drop);
        dropSystem.SetSpawner(&g_Spawner);
        
        systemManager.AddSystem<PickupSystem>(SystemOrder::Pickup);
        systemManager.AddSystem<PotionUseSystem>(SystemOrder::PotionUse);
        systemManager.AddSystem<FacingSystem>(SystemOrder::Facing);
        systemManager.AddSystem<ECS::AudioSystem>(SystemOrder::Audio, m_audioManager);
        systemManager.AddSystem<MovementSystem>(SystemOrder::Movement);
        systemManager.AddSystem<EntityStateSystem>(SystemOrder::EntityState);
        systemManager.AddSystem<AnimationSelectionSystem>(SystemOrder::AnimationSelect);
        systemManager.AddSystem<AnimationSystem>(SystemOrder::Animation);
        systemManager.AddSystem<CorpseSystem>(
            SystemOrder::Corpse,
            renderer->GetTextureManager(),
            g_SystemLoader->GetEntityDataIndex()
        );

        auto& cameraSystem =
            systemManager.AddSystem<CameraSystem>(
                SystemOrder::Camera,
                &tilemap,
                static_cast<float>(screenW),
                static_cast<float>(screenH));
        cameraSystem.SetCamera(&camera);
        cameraSystem.SetViewportSource(renderer);

        auto& lightingSystem =
            systemManager.AddSystem<LightingSystem>(SystemOrder::Lighting);
        lightingSystem.SetLightmap(&runtimeLightmap);
        lightingSystem.SetAmbientLight(0.2f);

        if (tilemap.GetTileWidth() > 0 && tilemap.GetTileHeight() > 0)
        {
            lightingSystem.SetTileSize(tilemap.GetTileWidth(),
                                       tilemap.GetTileHeight());
        }

        auto& rendererSystem =
            systemManager.AddSystem<RendererSystem>(SystemOrder::Renderer);
        rendererSystem.SetCamera(&camera);
        rendererSystem.SetRenderer(renderer);
        rendererSystem.SetWorld(&worldGrid);
        rendererSystem.SetTileRenderer(renderer->GetTileRenderer());
        rendererSystem.SetLightmap(&runtimeLightmap);
        rendererSystem.SetBackdropRenderer(renderer->GetBackdropRenderer());

        auto& hudSystem =
            systemManager.AddSystem<HUDSystem>(SystemOrder::HUD);
        hudSystem.SetRenderer(renderer);

        // ------------------------------------------------------------------------
        // UIManager wiring (GAME-LEVEL, not an ECS system)
        // ------------------------------------------------------------------------
        Log::Debug("GameControlLoop::Init - ECS systems registered with pre-loaded world");

        uiManagerInstance = std::make_unique<Game::UIManager>();
        uiManagerInstance->SetInputSystem(&uiInputSystem);
        uiManagerInstance->SetMouseInput(&uiMouseInput);
        uiManagerInstance->SetRendererSystem(&rendererSystem);

        Log::Info("GameLoop", "[GameLoop] UIManager constructed and systems injected");

       /* debugCommandExecutor = std::make_unique<Game::DebugCommandExecutor>();
        debugConsole = std::make_unique<Game::DebugConsoleUI>(*debugCommandExecutor, [](bool isOpen)
        {
        ECS::InputSystem::SetGameplayInputBlocked(isOpen);
        }); */
        debugCommandExecutor = std::make_unique<Game::DebugCommandExecutor>();

        debugCommandExecutor->SetSpawnHandler(
            [this](const std::string& entityType, int count, int level) -> Game::DebugCommandResult
            {
                if (!g_SystemLoader)
                {
                    return { false, "Error: system loader is not available." };
                }

                const auto* entry =
                    g_SystemLoader->GetEntityDataIndex().Get(entityType);

                if (!entry)
                {
                    return {
                        false,
                        "Error: Unknown entity type '" + entityType + "'."
                    };
                }

                bool foundPlayer = false;
                float playerX = 0.0f;
                float playerY = 0.0f;

                g_ComponentManager.ForEach<ECS::PlayerTag>(
                    [&](ECS::Entity e, ECS::PlayerTag&)
                    {
                        if (foundPlayer)
                            return;

                        if (!g_ComponentManager.Has<ECS::TransformComponent>(e))
                            return;

                        const auto& transform =
                            g_ComponentManager.Get<ECS::TransformComponent>(e);

                        playerX = transform.x;
                        playerY = transform.y;
                        foundPlayer = true;
                    }
                );

                if (!foundPlayer)
                {
                    return { false, "Error: Cannot spawn because no player position was found." };
                }

                const int tileW = tilemap.GetTileWidth();
                const int tileH = tilemap.GetTileHeight();

                if (tileW <= 0 || tileH <= 0 ||
                    tilemap.GetWidth() <= 0 || tilemap.GetHeight() <= 0)
                {
                    return { false, "Error: Cannot spawn because world bounds are invalid." };
                }

                int gridX = static_cast<int>(playerX) / tileW;
                int gridY = static_cast<int>(playerY) / tileH;

                const int originalGridX = gridX;
                const int originalGridY = gridY;

                gridX = std::max(0, std::min(gridX, tilemap.GetWidth() - 1));
                gridY = std::max(0, std::min(gridY, tilemap.GetHeight() - 1));

                if (!tilemap.IsInBounds(gridX, gridY))
                {
                    return {
                        false,
                        "Error: Spawn position (" +
                        std::to_string(originalGridX) + "," +
                        std::to_string(originalGridY) +
                        ") is outside world bounds."
                    };
                }

                for (int i = 0; i < count; ++i)
                {
                    Game::SpawnRequest request;
                    request.entityId = entry->id;
                    request.level = level;
                    request.gridX = gridX;
                    request.gridY = gridY;
                    request.source = Game::SpawnSource::Direct;

                    g_Spawner.QueueSpawn(request);
                }

                return {
                    true,
                    "Spawned " + std::to_string(count) + " " + entityType +
                    "(s) at (" + std::to_string(gridX) + "," +
                    std::to_string(gridY) + ") with level " +
                    std::to_string(level) + "."
                };

                // WHAT: Converts a validated console spawn command into SpawnRequests.
                // WHY: Entities are still created later by SpawnConductor -> Factory -> EntityLoader.
            }
        );

        debugConsole = std::make_unique<Game::DebugConsoleUI>(*debugCommandExecutor, [](bool isOpen)
        {
            ECS::InputSystem::SetGameplayInputBlocked(isOpen);
        });

        ECS::InputSystem::SetGameplayInputBlocked(false);
        // Creates the debug console and executor during runtime setup, which
        // keeps the console available without coupling it to gameplay systems.
        
        // ------------------------------------------------------------------------
        // Main Menu wiring (UIScreen-based, callback-driven)
        // ------------------------------------------------------------------------
        auto mainMenu = std::make_shared<MainMenuScreen>("Main Menu");

        mainMenu->m_onStartGame = [this]
        {
            auto newGameScreen = std::make_shared<ScreenNewGameWorld>();
            newGameScreen->m_onBack = [this]
            {
                uiManagerInstance->PopScreen();
            };
            newGameScreen->m_onConfirm = [this](const NewGameOptions& /*opts*/)
            {
                uiManagerInstance->PopScreen(); // pop ScreenNewGameWorld
                uiManagerInstance->PopScreen(); // pop main menu
                ExitUIMode();
            };
            uiManagerInstance->PushScreen(newGameScreen);
        };

        mainMenu->m_onSettings = [this]
        {
            auto settings = std::make_shared<SettingsMenuScreen>();
            settings->m_onBack = [this]
            {
                uiManagerInstance->PopScreen();
            };
            settings->m_onInvertXChanged = [](bool v)
            {
                ECS::InputSystem::SetInvertX(v);
            };
            settings->m_invertX = ECS::InputSystem::IsInvertX();
            uiManagerInstance->PushScreen(settings);
        };

        mainMenu->m_onCredits = [this]
        {
            Log::Info("GameLoop", "[GameLoop] Credits selected — no credits screen yet");
        };

        mainMenu->m_onExit = [this]
        {
            Quit();
        };

        uiManagerInstance->PushScreen(mainMenu);
        m_mode = GameMode::UI;

        Log::Info("GameLoop", "[GameLoop] MainMenuScreen pushed to UIManager; starting in UI mode");

        return true;
    }


    // ============================================================================
    // Run
    // ----------------------------------------------------------------------------
    // Main runtime loop:
    //   - Processes input
    //   - Runs fixed-step physics in Gameplay mode
    //   - Runs logic or UI depending on GameMode
    //   - Renders world + UI + debug overlay
    //
    // UI mode:
    //   - Gameplay logic/physics are frozen.
    //   - UIManager::Update() drives UIScreens (MainMenu, Pause, dialogs).
    //   - World still renders behind UI for overlay-style menus.
    // ============================================================================
    void GameControlLoop::Run()
    {
        running     = true;
        prevCounter = SDL_GetPerformanceCounter();

        while (running)
        {
            Uint64 current      = SDL_GetPerformanceCounter();
            double deltaSeconds = (current - prevCounter) / freq;
            uiInputSystem.BeginFrame();
            uiMouseInput.BeginFrame();
            prevCounter         = current;

            float dt = static_cast<float>(deltaSeconds);

            ProcessInput();

            // ------------------------------------------------------------
            // HITSTOP — freeze gameplay but keep rendering
            // ------------------------------------------------------------
            if (hitstopTimer > 0.0f)
            {
                hitstopTimer -= dt;
                if (hitstopTimer < 0.0f)
                    hitstopTimer = 0.0f;

                Render();
                continue;
            }

            if (m_mode == GameMode::Gameplay)
            {
                accumulator += dt;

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

    // ============================================================================
    // Update
    // ----------------------------------------------------------------------------
    // Gameplay mode:
    //   - Processes dynamic spawns
    //   - Runs ECS logic systems
    //
    // UI mode:
    //   - Skips gameplay logic
    //   - Runs UIManager::Update() to drive UIScreens
    //
    // In both modes:
    //   - Cleans up destroyed entities
    //
    // Note:
    //   UI input is handled via UIInputSystem and UIManager in UI mode.
    //   Gameplay input is handled by InputSystem in ECS during logic update.
    // ============================================================================
    void GameControlLoop::Update(float dt)
    {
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
            systemManager.UpdateLogicSystems(g_EntityRegistry, g_ComponentManager, dt);
        }
        else if (m_mode == GameMode::UI && uiManagerInstance)
        {
            // Only UI logic runs in UI mode; gameplay is frozen.
            uiInputSystem.Update();
            uiMouseInput.Update();
            uiManagerInstance->Update(dt);
        }

        // Cleanup destroyed entities in both modes.
        g_ComponentManager.CleanupDestroyedEntities(g_EntityRegistry);
    }

    // ============================================================================
    // FixedUpdate
    // ----------------------------------------------------------------------------
    // Runs fixed-step systems (physics, etc.). Only called while in Gameplay
    // mode from Run(), never in UI mode.
    // ============================================================================
    void GameControlLoop::FixedUpdate(float fixedDt)
    {
        systemManager.UpdateAll(g_EntityRegistry, g_ComponentManager, fixedDt);
    }

        // ============================================================================
    // Render
    // ----------------------------------------------------------------------------
    // Render order:
    //   1. World (RendererSystem via ECS) — in BOTH Gameplay and UI modes
    //   2. UI overlay + UI screens (UI mode only)
    //   3. DebugOverlay
    //   4. Present
    //
    // UI overlay is drawn using Engine::Renderer directly, while UIScreens
    // render via RendererSystem inside UIManager::Render().
    //
    // This ensures:
    //   - Menus (pause, inventory, dialogue) can show the world behind them.
    //   - Main menu can still be adapted later to show a background world.
    // ============================================================================
    void GameControlLoop::Render() const
    {
        renderer->Clear();

        // World rendering: always in Gameplay mode; in UI mode only after gameplay
        // has started so the pause menu can show the world behind it, but the
        // initial main menu does not reveal spawned entities.
        if (m_mode == GameMode::Gameplay || m_gameplayStarted)
        {
            systemManager.UpdateRenderSystems(g_EntityRegistry, g_ComponentManager, 0.0f);
        }

        // UI overlay + screens on top of world when in UI mode
        if (m_mode == GameMode::UI && uiManagerInstance)
        {
            uiManagerInstance->RenderOverlay(renderer,
                                             renderer->GetLogicalWidth(),
                                             renderer->GetLogicalHeight());
            uiManagerInstance->Render();
        }

            if (debugConsole)
            debugConsole->Render(renderer);
        // Renders the console after world/UI but before DebugOverlay, which
        // keeps it readable without interfering with gameplay rendering.

        DebugOverlay::Get().Draw(renderer->GetSDLRenderer());
        renderer->Present();
    }

    // ============================================================================
    // ProcessInput
    // ----------------------------------------------------------------------------
    // Input routing:
    //   - SDL_QUIT: exits the game loop.
    //   - UI mode:
    //       • Events are routed to UIManager::HandleEvent().
    //       • If UI consumes the event, gameplay does NOT see it.
    //       • UI mode exits only when UIManager has no active screens.
    //   - Gameplay mode:
    //       • ESC enters UI mode and pushes PauseMenuScreen.
    //       • All other input is handled by InputSystem in ECS.
    //
    // UI flow:
    //   - Main menu is pushed during Init() and runs in UI mode.
    //   - ESC from gameplay pushes PauseMenuScreen.
    //   - PauseMenuScreen can:
    //       • Resume → ExitUIMode()
    //       • Settings → placeholder log
    //       • Quit to Main Menu → ConfirmationDialogScreen
    //   - ConfirmationDialogScreen:
    //       • Yes → ClearWorld + push MainMenuScreen + stay in UI mode
    //       • No  → Pop dialog only
    // ============================================================================
    void GameControlLoop::ProcessInput()
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
            {
                running = false;
                continue;
            }
            // ------------------------------------------------------------
            // DEBUG: F1 toggles global debug mode.
            // This gives developers a quick way to enable/disable debug tools.
            // ------------------------------------------------------------
            if (e.type == SDL_KEYDOWN &&
                e.key.repeat == 0 &&
                e.key.keysym.sym == SDLK_F1)
            {
                DebugContext::debugEnabled = !DebugContext::debugEnabled;

                Log::Info("Debug",
                          DebugContext::debugEnabled
                              ? "Debug mode enabled."
                              : "Debug mode disabled.");

                continue;
            }
             if (debugConsole && debugConsole->HandleEvent(e))
            {
                //ECS::InputSystem::SetGameplayInputBlocked(debugConsole->IsOpen());
                continue;
                // Lets the console consume its own events first, which ensures
                // text entry works everywhere and gameplay input is blocked while open.
            }


            // While in UI mode, route input to UIManager first.
            if (m_mode == GameMode::UI && uiManagerInstance)
            {
                const bool consumed = uiManagerInstance->HandleEvent(e);

                if (consumed)
                {
                    // Exit UI mode only when no screens remain.
                    if (!uiManagerInstance->HasActiveScreen())
                    {
                        ExitUIMode();
                    }
                    continue;
                }

                // If not consumed, we currently do not forward to gameplay.
                // (Hybrid UI/gameplay input can be added later if needed.)
                continue;
            }

            // Gameplay mode: I opens inventory screen.
            if (m_mode == GameMode::Gameplay &&
                e.type == SDL_KEYDOWN &&
                e.key.repeat == 0 &&
                e.key.keysym.sym == SDLK_i)
            {
                EnterUIMode();

                auto inventory = std::make_shared<InventoryScreen>();

                inventory->m_getInventoryData = []
                {
                    InventoryViewData data{};

                    g_ComponentManager.ForEach<ECS::PlayerTag>(
                        [&](ECS::Entity e, ECS::PlayerTag& tag)
                        {
                            if (!tag.isLocal)
                                return;

                            if (!g_EntityRegistry.IsAlive(e))
                                return;

                            if (!g_ComponentManager.Has<ECS::InventoryComponent>(e))
                                return;

                            const auto& inv =
                                g_ComponentManager.Get<ECS::InventoryComponent>(e);

                            data.gold = inv.gold;
                            data.lesserHealingPotions = inv.lesserHealingPotions;
                            data.healingPotions = inv.healingPotions;
                            data.greaterHealingPotions = inv.greaterHealingPotions;
                        }
                    );

                    return data;
                };

                inventory->m_onUsePotion = [this](ECS::PotionTier tier)
                {
                    g_ComponentManager.ForEach<ECS::PlayerTag>(
                        [&](ECS::Entity e, ECS::PlayerTag& tag)
                        {
                            if (!tag.isLocal)
                                return;

                            if (!g_EntityRegistry.IsAlive(e))
                                return;

                            ECS::PotionUseRequestComponent request{};
                            request.tier = tier;

                            if (g_ComponentManager.Has<ECS::PotionUseRequestComponent>(e))
                            {
                                auto& existing =
                                    g_ComponentManager.Get<ECS::PotionUseRequestComponent>(e);
                                existing.tier = tier;
                            }
                            else
                            {
                                g_ComponentManager.Add(e, request);
                            }

                            uiManagerInstance->PopScreen();
                            ExitUIMode();
                        }
                    );
                };

                inventory->m_onClose = [this]
                {
                    uiManagerInstance->PopScreen();
                    ExitUIMode();
                };

                uiManagerInstance->PushScreen(inventory);
                continue;
            }

            // Gameplay mode: ESC enters UI mode and pushes PauseMenuScreen.
            if (m_mode == GameMode::Gameplay &&
                e.type == SDL_KEYDOWN &&
                e.key.repeat == 0 &&
                e.key.keysym.sym == SDLK_ESCAPE)
            {
                EnterUIMode();

                auto pauseMenu = std::make_shared<PauseMenuScreen>();

                // Resume: pop pause menu and return to gameplay.
                pauseMenu->m_onResume = [this]
                {
                    uiManagerInstance->PopScreen();
                    ExitUIMode();
                };

                // Settings: push settings screen on top of pause menu.
                pauseMenu->m_onSettings = [this]
                {
                    auto settings = std::make_shared<SettingsMenuScreen>();
                    settings->m_onBack = [this]
                    {
                        uiManagerInstance->PopScreen();
                    };
                    settings->m_onInvertXChanged = [](bool v)
                    {
                        ECS::InputSystem::SetInvertX(v);
                    };
                    settings->m_invertX = ECS::InputSystem::IsInvertX();
                    uiManagerInstance->PushScreen(settings);
                };

                // Quit to Main Menu: push confirmation dialog.
                pauseMenu->m_onQuitToMain = [this]
                {
                    auto confirm = std::make_shared<ConfirmationDialogScreen>("Quit to Main Menu?");

                    // YES: clear world, rebuild main menu, stay in UI mode.
                    confirm->m_onYes = [this]
                    {
                        uiManagerInstance->ClearScreens();
                        ExitUIMode();
                        ClearWorld();

                        // Re-push main menu after world reset.
                        auto mainMenu = std::make_shared<MainMenuScreen>("Main Menu");

                        mainMenu->m_onStartGame = [this]
                        {
                            auto newGameScreen = std::make_shared<ScreenNewGameWorld>();
                            newGameScreen->m_onBack = [this]
                            {
                                uiManagerInstance->PopScreen();
                            };
                            newGameScreen->m_onConfirm = [this](const NewGameOptions& /*opts*/)
                            {
                                uiManagerInstance->PopScreen(); // pop ScreenNewGameWorld
                                uiManagerInstance->PopScreen(); // pop main menu
                                if (m_worldFactory)
                                    LoadWorld(m_worldFactory());
                                ExitUIMode();
                            };
                            uiManagerInstance->PushScreen(newGameScreen);
                        };

                        mainMenu->m_onSettings = [this]
                        {
                            auto settings = std::make_shared<SettingsMenuScreen>();
                            settings->m_onBack = [this]
                            {
                                uiManagerInstance->PopScreen();
                            };
                            settings->m_onInvertXChanged = [](bool v)
                            {
                                ECS::InputSystem::SetInvertX(v);
                            };
                            settings->m_invertX = ECS::InputSystem::IsInvertX();
                            uiManagerInstance->PushScreen(settings);
                        };

                        mainMenu->m_onCredits = [this]
                        {
                            Log::Info("GameLoop", "[GameLoop] Credits selected — no credits screen yet");
                        };

                        mainMenu->m_onExit = [this]
                        {
                            Quit();
                        };

                        uiManagerInstance->PushScreen(mainMenu);
                        EnterUIMode();
                    };

                    // NO: close dialog only, stay on pause menu.
                    confirm->m_onNo = [this]
                    {
                        uiManagerInstance->PopScreen();
                    };

                    uiManagerInstance->PushScreen(confirm);
                };

                uiManagerInstance->PushScreen(pauseMenu);
                continue;
            }

            // All other gameplay input is handled by InputSystem in ECS
            // during systemManager.UpdateLogicSystems().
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

    // ============================================================================
    // EnterUIMode / ExitUIMode
    // ----------------------------------------------------------------------------
    // EnterUIMode:
    //   - Switches to UI mode.
    //   - Clears physics accumulator to avoid time drift.
    //   - Does NOT push any screens by itself; callers are responsible for
    //     pushing the appropriate UIScreen (MainMenu, PauseMenu, etc.).
    //
    // ExitUIMode:
    //   - Returns to Gameplay mode.
    //   - Clears physics accumulator.
    //   - Gameplay logic and physics resume.
    // ============================================================================
    void GameControlLoop::EnterUIMode()
    {
        m_mode = GameMode::UI;
        accumulator = 0.0f;
    }

    void GameControlLoop::SetWorldFactory(std::function<Game::LoadedGame()> factory)
    {
        m_worldFactory = std::move(factory);
    }

    void GameControlLoop::ExitUIMode()
    {
        m_mode = GameMode::Gameplay;
        accumulator = 0.0f;
        m_gameplayStarted = true;

        if (m_audioManager)
            m_audioManager->PlayMusic(100);
    }

    // ============================================================================
    // LoadWorld
    // ----------------------------------------------------------------------------
    // Installs a freshly constructed world into the runtime without rebuilding
    // ECS systems. Called when the player starts a new game after the world was
    // previously cleared by ClearWorld().
    //
    // ClearWorld() reconnects all system pointers to the stable member addresses
    // (&tilemap, &worldGrid) before this is called, so only entityLoader and
    // the pending spawns need to be (re)initialised here.
    // ============================================================================
    void GameControlLoop::LoadWorld(Game::LoadedGame game)
    {
        Log::Info("GameLoop", "[GameLoop] LoadWorld() -- installing new world...");

        tilemap   = std::move(game.tilemap);
        worldGrid = std::move(game.worldGrid);

        worldGrid.globalBackdropId = game.globalBackdropId;

        // ---------------------------------------------------------------------
        // Runtime lightmap sizing
        //
        // Lightmap is stored in tile coordinates. It is resized from the loaded
        // world dimensions so LightingSystem can populate it and TileRenderer can
        // sample it by world tile coordinate.
        // ---------------------------------------------------------------------
        const int tileW = tilemap.GetTileWidth();
        const int tileH = tilemap.GetTileHeight();

        if (tileW > 0 && tileH > 0)
        {
            const int lightmapW =
                (worldGrid.GetWorldWidthPx() + tileW - 1) / tileW;

            const int lightmapH =
                (worldGrid.GetWorldHeightPx() + tileH - 1) / tileH;

            runtimeLightmap.Resize(lightmapW, lightmapH);
            runtimeLightmap.Clear(0.2f);
        }
        else
        {
            runtimeLightmap.Resize(0, 0);
        }

        if (auto* lightingSystem = systemManager.GetSystem<ECS::LightingSystem>())
        {
            lightingSystem->SetLightmap(&runtimeLightmap);

            if (tileW > 0 && tileH > 0)
                lightingSystem->SetTileSize(tileW, tileH);
        }

        if (auto* rendererSystem = systemManager.GetSystem<Game::RendererSystem>())
        {
            rendererSystem->SetLightmap(&runtimeLightmap);
        }

        collisionOracle = std::make_unique<Game::TilemapCollision>(&worldGrid);

        if (auto* cs = systemManager.GetSystem<ECS::CollisionSystem>())
            cs->SetCollisionOracle(collisionOracle.get());

        if (auto* aiMove = systemManager.GetSystem<ECS::AIMovementSystem>())
            aiMove->SetCollisionOracle(collisionOracle.get());

        entityLoader = std::make_unique<Game::EntityLoader>(
            g_EntityRegistry,
            g_ComponentManager,
            renderer->GetTextureManager()
        );

        Log::Info("GameLoop", "[GameLoop] LoadWorld() -- processing static spawns...");
        for (const auto& req : game.pendingSpawns)
        {
            SpawnConductor::Execute(req,
                                    g_EntityRegistry,
                                    g_ComponentManager,
                                    *entityLoader,
                                    *g_SystemLoader,
                                    tilemap);
        }

        Log::Info("GameLoop", "[GameLoop] LoadWorld() -- world ready.");
    }

    // ============================================================================
    // ClearWorld
    // ----------------------------------------------------------------------------
    // Resets the current world and all runtime state that depends on it:
    //   - Clears UI screens and exits UI mode safely.
    //   - Clears ECS entities and components.
    //   - Resets world containers (tilemap, worldGrid).
    //   - Rebuilds collision oracle and reconnects systems.
    //   - Resets camera and keeps viewport consistent with renderer.
    //
    // This is the foundation for "New Game", "Load Game", and similar flows.
    //
    // Note:
    //   This function does NOT push any UI screens. Callers are responsible
    //   for pushing MainMenuScreen or other UIScreens after world reset.
    // ============================================================================
    void GameControlLoop::ClearWorld()
    {
        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- destroying ECS entities...");

        // Make sure UI screens are removed first.
        // This prevents old pause/menu screens from staying alive by mistake.
        if (uiManagerInstance)
        {
            uiManagerInstance->ClearScreens();
        }

        // Reset mode safely through the proper transition path
        if (m_mode == GameMode::UI)
        {
             ExitUIMode(); // Handles both mode + accumulator safely
        }
        else
        {
            accumulator = 0.0f; // Still reset physics if already in gameplay
        }

        // Remove all ECS data in a deterministic way.
        // First we clear components, then we reset the registry IDs.
        g_ComponentManager.ClearAll();
        g_EntityRegistry.Reset();

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- resetting tilemap and worldGrid...");

        // Reset world containers back to an empty state.
        // The objects still exist, but they no longer hold a loaded world.
        tilemap = Game::Tilemap();
        worldGrid = Game::WorldGrid();
        runtimeLightmap.Resize(0, 0);

        // Drop the loader because there is no active world to load into now.
        // This helps avoid accidental use of old runtime world state.
        entityLoader.reset();

        // Rebuild the collision oracle so systems point at the new empty world.
        // This avoids stale pointers to old world data.
        collisionOracle = std::make_unique<Game::TilemapCollision>(&worldGrid);

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- clearing spawner queues...");

        // Throw away any queued spawn requests from the old world.
        // This stops old enemies or items from appearing later by mistake.
        g_Spawner.Clear();

        // Reconnect systems that store world pointers.
        // This helps make sure no system keeps pointing at old runtime objects.
        if (auto* collisionSystem = systemManager.GetSystem<ECS::CollisionSystem>())
        {
            collisionSystem->SetCollisionOracle(collisionOracle.get());
        }

        if (auto* cameraSystem = systemManager.GetSystem<Game::CameraSystem>())
        {
            // The tilemap object itself still exists as a member,
            // so CameraSystem can keep using its pointer safely.
            cameraSystem->SetCamera(&camera);
            cameraSystem->SetViewportSource(renderer);
        }

        if (auto* lightingSystem = systemManager.GetSystem<ECS::LightingSystem>())
        {
            lightingSystem->SetLightmap(&runtimeLightmap);
        }

        if (auto* rendererSystem = systemManager.GetSystem<Game::RendererSystem>())
        {
            rendererSystem->SetCamera(&camera);
            rendererSystem->SetRenderer(renderer);
            rendererSystem->SetWorld(&worldGrid);
            rendererSystem->SetTileRenderer(renderer ? renderer->GetTileRenderer() : nullptr);
            rendererSystem->SetLightmap(&runtimeLightmap);
            rendererSystem->SetBackdropRenderer(renderer ? renderer->GetBackdropRenderer() : nullptr);
        }

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- resetting camera...");

        // Put the camera back in a neutral spot.
        // Your camera class does not have zoom/shake yet, so we reset what exists.
        camera.SetCenter(0.0f, 0.0f);

        // Keep the viewport unchanged, just like the task asks.
        // We only re-apply the current logical size from the renderer.
        if (renderer)
        {
            camera.SetViewportSize(renderer->GetLogicalWidth(),
                                   renderer->GetLogicalHeight());
        }

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- world reset complete.");
    }

    void GameControlLoop::Shutdown()
    {
        if (debugConsole)
            debugConsole->Close();
        // Closes the console cleanly during shutdown, which prevents SDL text
        // input from staying active after the game stops.

        ECS::InputSystem::SetGameplayInputBlocked(false);
        // Restores normal gameplay input state on shutdown, which avoids stale
        // blocked-input state the next time the loop runs.
        running = false;
    }

    void GameControlLoop::RequestHitstop(float seconds)
    {
        if (seconds > hitstopTimer)
            hitstopTimer = seconds;
    }
}
