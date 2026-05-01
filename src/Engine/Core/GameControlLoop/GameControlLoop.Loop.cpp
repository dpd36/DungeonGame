/**
 * @file GameControlLoop.Loop.cpp
 * @brief Frame loop, update scheduling, and render orchestration.
 *
 * Responsibilities in this unit:
 * - Execute frame timing and fixed-step simulation scheduling.
 * - Drive gameplay or UI update branches based on mode.
 * - Render world, UI overlays, and debug overlays in order.
 *
 * Non-responsibilities:
 * - SDL event ingestion.
 * - Save serialization/parsing.
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
#include "ECS/ComponentManager.h"
#include "ECS/Systems/RespawnSystem.h"
#include "ECS/Systems/InputSystem.h"

#include "Game/UI/UIManager.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/SaveLoadScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/CreditsMenu.h"
#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/DeathPopupScreen.h"
#include "Game/World/SpawnConductor.h"
#include "Game/World/Spawner.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/Logging/Log.h"

namespace
{
    constexpr float PHYSICS_STEP = 1.0f / 60.0f;
}

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;
    extern ECS::SystemManager    systemManager;
    extern SystemLoader*         g_SystemLoader;
    extern Spawner               g_Spawner;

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

    void GameControlLoop::Update(float dt)
    {
        if (m_mode == GameMode::Gameplay)
        {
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

            systemManager.UpdateLogicSystems(g_EntityRegistry, g_ComponentManager, dt);

            if (!m_deathPopupShown && IsLocalPlayerDead() && uiManagerInstance)
            {
                EnterUIMode();

                auto deathScreen = std::make_shared<DeathPopupScreen>();
                deathScreen->m_onRespawn = [this]()
                {
                    if (auto* respawnSystem = systemManager.GetSystem<ECS::RespawnSystem>())
                        respawnSystem->RequestRespawn();

                    uiManagerInstance->ClearScreens();
                    m_deathPopupShown = false;
                    ExitUIMode();
                };

                deathScreen->m_onQuitToMain = [this]()
                {
                    uiManagerInstance->ClearScreens();
                    m_deathPopupShown = false;
                    ExitUIMode();
                    ClearWorld();

                    auto mainMenu = std::make_shared<MainMenuScreen>("Main Menu");

                    mainMenu->m_onOpenSaveLoad = [this]()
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

                    mainMenu->m_onCreateNewGame = [this]()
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

                    mainMenu->m_onSettings = [this]()
                    {
                        auto settings = std::make_shared<SettingsMenuScreen>();
                        settings->m_onBack = [this]()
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

                    mainMenu->m_onCredits = [this]()
                    {
                        auto credits = std::make_shared<CreditsMenu>();
                        credits->m_onBack = [this]{ uiManagerInstance->PopScreen(); };
                        uiManagerInstance->PushScreen(credits);
                    };

                    mainMenu->m_onExit = [this]()
                    {
                        Quit();
                    };

                    uiManagerInstance->PushScreen(mainMenu);
                    EnterUIMode();
                };

                uiManagerInstance->PushScreen(deathScreen);
                m_deathPopupShown = true;
            }
        }
        else if (m_mode == GameMode::UI && uiManagerInstance)
        {
            uiInputSystem.Update();
            uiMouseInput.Update();
            uiManagerInstance->Update(dt);
        }

        g_ComponentManager.CleanupDestroyedEntities(g_EntityRegistry);
    }

    void GameControlLoop::FixedUpdate(float fixedDt)
    {
        systemManager.UpdateAll(g_EntityRegistry, g_ComponentManager, fixedDt);
    }

    void GameControlLoop::Render() const
    {
        renderer->Clear();

        if (m_mode == GameMode::Gameplay || m_gameplayStarted)
        {
            systemManager.UpdateRenderSystems(g_EntityRegistry, g_ComponentManager, 0.0f);
        }

        if (m_mode == GameMode::UI && uiManagerInstance)
        {
            uiManagerInstance->RenderOverlay(renderer,
                                             renderer->GetLogicalWidth(),
                                             renderer->GetLogicalHeight());
            uiManagerInstance->Render();
        }

        if (debugConsole)
            debugConsole->Render(renderer);

        DebugOverlay::Get().Draw(renderer->GetSDLRenderer());
        renderer->Present();
    }
}
