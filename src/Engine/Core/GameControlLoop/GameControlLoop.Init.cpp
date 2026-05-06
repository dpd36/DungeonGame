/**
 * @file GameControlLoop.Init.cpp
 * @brief Runtime bootstrap for GameControlLoop.
 *
 * Responsibilities in this unit:
 * - Register ECS systems and inject runtime dependencies.
 * - Initialize UI manager + debug console services.
 * - Build initial main menu screen flow and callbacks.
 *
 * Non-responsibilities:
 * - Main frame loop execution.
 * - Event polling / gameplay input routing.
 * - Save-file parsing.
 */

#include "Engine/Core/GameControlLoop.h"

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
#include "ECS/Systems/Render3DSystem.h"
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
#include "ECS/Systems/HUDSystem.h"
#include "ECS/Systems/DropSystem.h"
#include "ECS/Systems/ChestSystem.h"
#include "ECS/Systems/PickupSystem.h"
#include "ECS/Systems/PotionUseSystem.h"
#include "ECS/Systems/AudioSystem.h"
#include "ECS/Systems/RoomTransitionSystem.h"
#include "ECS/Systems/CheckpointSystem.h"
#include "ECS/Systems/RespawnSystem.h"

#include "Game/UI/UIManager.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/SaveLoadScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/CreditsMenu.h"
#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/DebugConsoleUI.h"
#include "Game/Debug/DebugCommandExecutor.h"
#include "Game/Debug/DebugSpawnService.h"

#include "Game/World/Spawner.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;
    extern ECS::SystemManager    systemManager;
    extern SystemLoader*         g_SystemLoader;
    extern Spawner               g_Spawner;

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
            systemManager.AddSystem<ECS::InputSystem>(SystemOrder::Input);
        systemManager.AddSystem<ECS::NetworkSystem>(SystemOrder::Network);

        systemManager.AddSystem<ECS::AISenseSystem>(SystemOrder::AISense);
        systemManager.AddSystem<ECS::AIStateSystem>(SystemOrder::AIState);

        auto& aiCombatSystem =
            systemManager.AddSystem<ECS::AICombatSystem>(SystemOrder::AICombat);
        aiCombatSystem.SetSpawner(&g_Spawner);

        auto& aiMovementSystem =
            systemManager.AddSystem<ECS::AIMovementSystem>(SystemOrder::AIMovement);
        aiMovementSystem.SetCollisionOracle(collisionOracle.get());

        systemManager.AddSystem<ECS::AISeparationSystem>(SystemOrder::AISeparation);

        systemManager.AddSystem<ECS::SoftSeparationSystem>(
            SystemOrder::PlayerEnemySeparation
        );

        systemManager.AddSystem<ECS::PhysicsMovementSystem>(SystemOrder::PhysicsMovement);

        auto& collisionSystem =
            systemManager.AddSystem<ECS::CollisionSystem>(SystemOrder::Collision);
        collisionSystem.SetCollisionOracle(collisionOracle.get());

        systemManager.AddSystem<ECS::PhysicsPostSystem>(SystemOrder::PhysicsPost);

        auto& combatSystem =
            systemManager.AddSystem<ECS::CombatSystem>(SystemOrder::Combat);

        auto& damageSystem =
            systemManager.AddSystem<ECS::DamageSystem>(SystemOrder::Damage);

        auto hitstopCallback =
            [this](float seconds)
            {
                RequestHitstop(seconds);
            };

        combatSystem.SetHitstopCallback(hitstopCallback);
        damageSystem.SetHitstopCallback(hitstopCallback);

        auto& dropSystem =
            systemManager.AddSystem<ECS::DropSystem>(SystemOrder::Drop);
        dropSystem.SetSpawner(&g_Spawner);

        auto& chestSystem =
            systemManager.AddSystem<ECS::ChestSystem>(SystemOrder::Chest);
        chestSystem.SetSpawner(&g_Spawner);

        systemManager.AddSystem<ECS::PickupSystem>(SystemOrder::Pickup);
        systemManager.AddSystem<ECS::PotionUseSystem>(SystemOrder::PotionUse);
        systemManager.AddSystem<ECS::FacingSystem>(SystemOrder::Facing);
        systemManager.AddSystem<ECS::AudioSystem>(SystemOrder::Audio, m_audioManager);
        systemManager.AddSystem<ECS::MovementSystem>(SystemOrder::Movement);
        systemManager.AddSystem<ECS::EntityStateSystem>(SystemOrder::EntityState);
        systemManager.AddSystem<ECS::AnimationSelectionSystem>(SystemOrder::AnimationSelect);
        systemManager.AddSystem<ECS::AnimationSystem>(SystemOrder::Animation);
        systemManager.AddSystem<ECS::CorpseSystem>(
            SystemOrder::Corpse,
            renderer->GetTextureManager(),
            g_SystemLoader->GetEntityDataIndex()
        );
        systemManager.AddSystem<ECS::CheckpointSystem>(SystemOrder::Checkpoint);
        systemManager.AddSystem<ECS::RespawnSystem>(SystemOrder::Respawn);

        auto& roomTransitionSystem =
            systemManager.AddSystem<Game::RoomTransitionSystem>(
                SystemOrder::RoomTransition,
                &roomGraph,
                &tilemap,
                &worldGrid
            );

        roomTransitionSystem.SetCollisionOracle(collisionOracle.get());

        auto& cameraSystem =
            systemManager.AddSystem<Game::CameraSystem>(
                SystemOrder::Camera,
                &tilemap,
                static_cast<float>(screenW),
                static_cast<float>(screenH));
        cameraSystem.SetCamera(&camera);
        cameraSystem.SetViewportSource(renderer);
        cameraSystem.SetWorldSizePx(
            worldGrid.GetWorldWidthPx(),
            worldGrid.GetWorldHeightPx()
        );
        cameraSystem.SetRoomGraph(&roomGraph);
        cameraSystem.SetWorldGrid(&worldGrid);

        camera3D.SetPosition(Engine::Vec3(0.0f, 2.0f, 8.0f));
        camera3D.SetPerspective(60.0f * 3.1415926535f / 180.0f,
                                static_cast<float>(screenW) / static_cast<float>(screenH),
                                0.1f,
                                100.0f);

        auto& lightingSystem =
            systemManager.AddSystem<ECS::LightingSystem>(SystemOrder::Lighting);
        lightingSystem.SetLightmap(&runtimeLightmap);
        lightingSystem.SetAmbientLight(0.2f);

        if (tilemap.GetTileWidth() > 0 && tilemap.GetTileHeight() > 0)
        {
            lightingSystem.SetTileSize(tilemap.GetTileWidth(),
                                       tilemap.GetTileHeight());
        }

        auto& rendererSystem =
            systemManager.AddSystem<Game::RendererSystem>(SystemOrder::Renderer);

        auto& render3DSystem =
            systemManager.AddSystem<ECS::Render3DSystem>(SystemOrder::Render3D);
        render3DSystem.SetBackend(renderer->GetRender3DBackend());
        render3DSystem.SetCamera3D(&camera3D);
        render3DSystem.SetSystemLoader(g_SystemLoader);

        rendererSystem.SetCamera(&camera);
        rendererSystem.SetRenderer(renderer);
        rendererSystem.SetWorld(&worldGrid);
        rendererSystem.SetRoomGraph(&roomGraph);
        rendererSystem.SetTileRenderer(renderer->GetTileRenderer());
        rendererSystem.SetLightmap(&runtimeLightmap);
        rendererSystem.SetBackdropRenderer(renderer->GetBackdropRenderer());

        auto& hudSystem =
            systemManager.AddSystem<ECS::HUDSystem>(SystemOrder::HUD);
        hudSystem.SetRenderer(renderer);
        hudSystem.SetCamera(&camera);

        Log::Debug("GameControlLoop::Init - ECS systems registered with pre-loaded world");

        uiManagerInstance = std::make_unique<UIManager>();
        uiManagerInstance->SetInputSystem(&uiInputSystem);
        uiManagerInstance->SetMouseInput(&uiMouseInput);
        uiManagerInstance->SetRendererSystem(&rendererSystem);

        Log::Info("GameLoop", "[GameLoop] UIManager constructed and systems injected");

        debugCommandExecutor = std::make_unique<DebugCommandExecutor>();

        debugSpawnService = std::make_unique<DebugSpawnService>(
            tilemap,
            g_ComponentManager,
            g_Spawner,
            *g_SystemLoader
        );

        debugCommandExecutor->SetSpawnHandler(
            [this](const std::string& type, int count, int level)
            {
                return debugSpawnService->Spawn(type, count, level);
            }
        );

        debugConsole = std::make_unique<DebugConsoleUI>(*debugCommandExecutor, [](bool isOpen)
        {
            ECS::InputSystem::SetGameplayInputBlocked(isOpen);
        });

        ECS::InputSystem::SetGameplayInputBlocked(false);

        auto mainMenu = std::make_shared<MainMenuScreen>("Main Menu");

        mainMenu->m_onOpenSaveLoad = [this]
        {
            auto screen = std::make_shared<SaveLoadScreen>("Save / Load");

            screen->m_onListFiles = [this]()
            {
                return ListSaveFiles();
            };

            screen->m_onBack = [this]()
            {
                uiManagerInstance->PopScreen();
            };

            screen->m_onLoad = [this](const std::string& filename)
            {
                NewGameOptions opts{};
                LoadedGame loaded = BuildWorldFromOptions(m_lastNewGameOptions);
                if (!LoadSaveFile(filename, loaded, opts))
                    return;

                m_lastNewGameOptions = opts;

                ClearWorld();
                LoadWorld(std::move(loaded));

                m_gameplayStarted = true;
                uiManagerInstance->ClearScreens();
                ExitUIMode();
            };

            screen->m_onSave = [this](const std::string& filename)
            {
                SaveOptionsSnapshot(filename, m_lastNewGameOptions);
            };

            screen->m_onDelete = [this](const std::string& filename)
            {
                DeleteSaveFile(filename);
            };

            uiManagerInstance->PushScreen(screen);
        };

        mainMenu->m_onCreateNewGame = [this]
        {
            auto newGameScreen = std::make_shared<ScreenNewGameWorld>();
            newGameScreen->m_onBack = [this]()
            {
                uiManagerInstance->PopScreen();
            };
            newGameScreen->m_onConfirm = [this](const NewGameOptions& opts)
            {
                m_lastNewGameOptions = opts;

                SetWorldFactory([this]()
                {
                    return BuildWorldFromOptions(m_lastNewGameOptions);
                });

                ClearWorld();

                LoadedGame newGame = m_worldFactory();
                LoadWorld(std::move(newGame));

                if (!SaveOptionsSnapshot("autosave.json", m_lastNewGameOptions))
                {
                    Log::Error("GameLoop",
                               "[GameLoop] New world autosave failed; staying in UI mode.");
                    return;
                }

                m_gameplayStarted = true;
                uiManagerInstance->ClearScreens();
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
            auto credits = std::make_shared<CreditsMenu>();
            credits->m_onBack = [this]{ uiManagerInstance->PopScreen(); };
            uiManagerInstance->PushScreen(credits);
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
}
