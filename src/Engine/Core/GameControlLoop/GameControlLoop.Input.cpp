/**
 * @file GameControlLoop.Input.cpp
 * @brief SDL event routing and UI/gameplay hotkey flows.
 *
 * Responsibilities in this unit:
 * - Poll SDL events and route to debug console/UI/gameplay handlers.
 * - Manage pause/inventory/menu navigation entry points.
 * - Trigger save/load/new-game menu flows from input paths.
 *
 * Non-responsibilities:
 * - Frame scheduling and render dispatch.
 * - Save file persistence internals.
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/Systems/InputSystem.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/InventoryComponent.h"
#include "ECS/Components/PotionUseRequestComponent.h"

#include "Game/UI/UIManager.h"
#include "Game/UI/InventoryScreen.h"
#include "Game/UI/PauseMenuScreen.h"
#include "Game/UI/SaveLoadScreen.h"
#include "Game/UI/SettingsMenuScreen.h"
#include "Game/UI/ConfirmationDialogScreen.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/CreditsMenu.h"

#include "Game/Debug/DebugContext.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;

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
                continue;
            }

            if (m_mode == GameMode::UI && uiManagerInstance)
            {
                const bool consumed = uiManagerInstance->HandleEvent(e);

                if (consumed)
                {
                    if (!uiManagerInstance->HasActiveScreen())
                    {
                        ExitUIMode();
                    }
                    continue;
                }

                continue;
            }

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
                        [&](ECS::Entity ent, ECS::PlayerTag& tag)
                        {
                            if (!tag.isLocal)
                                return;

                            if (!g_EntityRegistry.IsAlive(ent))
                                return;

                            if (!g_ComponentManager.Has<ECS::InventoryComponent>(ent))
                                return;

                            const auto& inv =
                                g_ComponentManager.Get<ECS::InventoryComponent>(ent);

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
                        [&](ECS::Entity ent, ECS::PlayerTag& tag)
                        {
                            if (!tag.isLocal)
                                return;

                            if (!g_EntityRegistry.IsAlive(ent))
                                return;

                            ECS::PotionUseRequestComponent request{};
                            request.tier = tier;

                            if (g_ComponentManager.Has<ECS::PotionUseRequestComponent>(ent))
                            {
                                auto& existing =
                                    g_ComponentManager.Get<ECS::PotionUseRequestComponent>(ent);
                                existing.tier = tier;
                            }
                            else
                            {
                                g_ComponentManager.Add(ent, request);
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

            if (m_mode == GameMode::Gameplay &&
                e.type == SDL_KEYDOWN &&
                e.key.repeat == 0 &&
                e.key.keysym.sym == SDLK_ESCAPE)
            {
                EnterUIMode();

                auto pauseMenu = std::make_shared<PauseMenuScreen>();

                pauseMenu->m_onResume = [this]
                {
                    uiManagerInstance->PopScreen();
                    ExitUIMode();
                };

                pauseMenu->m_onOpenSaveLoad = [this]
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

                pauseMenu->m_onQuitToMain = [this]
                {
                    auto confirm = std::make_shared<ConfirmationDialogScreen>("Quit to Main Menu?");

                    confirm->m_onYes = [this]
                    {
                        uiManagerInstance->ClearScreens();
                        ExitUIMode();
                        ClearWorld();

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
                            newGameScreen->m_onBack = [this]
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
                        EnterUIMode();
                    };

                    confirm->m_onNo = [this]
                    {
                        uiManagerInstance->PopScreen();
                    };

                    uiManagerInstance->PushScreen(confirm);
                };

                uiManagerInstance->PushScreen(pauseMenu);
                continue;
            }
        }
    }
}
