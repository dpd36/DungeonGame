/**
 * @file GameControlLoop.WorldRuntime.cpp
 * @brief Runtime world state transitions and mode helpers.
 *
 * Responsibilities in this unit:
 * - Install a LoadedGame into runtime systems.
 * - Maintain mode transitions (UI/gameplay) and world-dependent system pointers.
 * - Provide local-player death checks and hitstop control.
 *
 * Non-responsibilities:
 * - Save/load disk I/O.
 * - SDL event polling.
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
#include "ECS/ComponentManager.h"

#include "ECS/Systems/LightingSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/CollisionSystem.h"
#include "ECS/Systems/AI/AIMovementSystem.h"
#include "ECS/Systems/RoomTransitionSystem.h"
#include "ECS/Systems/CameraSystem.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/RespawnAnchorComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PlayerStateComponent.h"

#include "Game/World/EntityLoader.h"
#include "Game/World/SpawnConductor.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>

namespace
{
    constexpr int kMinWorldNodeCap = 50;
    constexpr int kMaxWorldNodeCap = 200;
}

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;
    extern ECS::SystemManager    systemManager;
    extern SystemLoader*         g_SystemLoader;

    void GameControlLoop::DrawSpawnDebugOverlay(SDL_Renderer* /*sdlRenderer*/) const
    {
    }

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

    void GameControlLoop::LoadWorld(Game::LoadedGame game)
    {
        Log::Info("GameLoop", "[GameLoop] LoadWorld() -- installing new world...");

        tilemap   = std::move(game.tilemap);
        worldGrid = std::move(game.worldGrid);
        roomGraph = std::move(game.roomGraph);

        worldGrid.globalBackdropId = game.globalBackdropId;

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
            rendererSystem->SetWorld(&worldGrid);
            rendererSystem->SetRoomGraph(&roomGraph);
            rendererSystem->SetLightmap(&runtimeLightmap);
        }

        collisionOracle = std::make_unique<Game::TilemapCollision>(&worldGrid);

        if (auto* cs = systemManager.GetSystem<ECS::CollisionSystem>())
            cs->SetCollisionOracle(collisionOracle.get());

        if (auto* aiMove = systemManager.GetSystem<ECS::AIMovementSystem>())
            aiMove->SetCollisionOracle(collisionOracle.get());

        if (auto* roomTransitionSystem =
                systemManager.GetSystem<Game::RoomTransitionSystem>())
        {
            roomTransitionSystem->SetCollisionOracle(collisionOracle.get());
            const int worldNodeCap = (m_lastNewGameOptions.worldSize == "Large")  ? 150 :
                                     (m_lastNewGameOptions.worldSize == "Small")  ?  60 : 100;
            roomTransitionSystem->SetWorldNodeCap(
                std::clamp(worldNodeCap,
                           kMinWorldNodeCap,
                           kMaxWorldNodeCap));
        }

        if (auto* cameraSystem = systemManager.GetSystem<Game::CameraSystem>())
        {
            cameraSystem->SetWorldSizePx(
                worldGrid.GetWorldWidthPx(),
                worldGrid.GetWorldHeightPx()
            );
            cameraSystem->SetRoomGraph(&roomGraph);
            cameraSystem->SetWorldGrid(&worldGrid);
        }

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

        ECS::Entity localPlayer{};
        for (const auto id : g_EntityRegistry.GetActiveIDs())
        {
            ECS::Entity e{id};
            if (!g_EntityRegistry.IsAlive(e))
                continue;

            if (!g_ComponentManager.Has<ECS::PlayerTag>(e) ||
                !g_ComponentManager.Has<ECS::TransformComponent>(e))
            {
                continue;
            }

            const auto& playerTag = g_ComponentManager.Get<ECS::PlayerTag>(e);
            if (!playerTag.isLocal)
                continue;

            localPlayer = e;
            break;
        }

        if (localPlayer.IsValid())
        {
            if (tileW > 0 && tileH > 0)
            {
                const auto& playerTr = g_ComponentManager.Get<ECS::TransformComponent>(localPlayer);
                const int playerTileX = static_cast<int>(playerTr.x) / tileW;
                const int playerTileY = static_cast<int>(playerTr.y) / tileH;

                if (const Game::WorldNode* node = roomGraph.FindNodeContainingTile(playerTileX, playerTileY))
                {
                    roomGraph.SetActiveNode(node->nodeId);
                }
            }

            ECS::Entity anchorEntity{};
            for (const auto id : g_EntityRegistry.GetActiveIDs())
            {
                ECS::Entity e{id};
                if (!g_EntityRegistry.IsAlive(e))
                    continue;

                if (g_ComponentManager.Has<ECS::RespawnAnchorComponent>(e))
                {
                    anchorEntity = e;
                    break;
                }
            }

            if (!anchorEntity.IsValid())
                anchorEntity = g_EntityRegistry.Create();

            const auto& playerTr = g_ComponentManager.Get<ECS::TransformComponent>(localPlayer);

            ECS::RespawnAnchorComponent anchor{};
            anchor.x = playerTr.x;
            anchor.y = playerTr.y;

            if (g_ComponentManager.Has<ECS::RespawnAnchorComponent>(anchorEntity))
            {
                g_ComponentManager.Get<ECS::RespawnAnchorComponent>(anchorEntity) = anchor;
            }
            else
            {
                g_ComponentManager.Add(anchorEntity, anchor);
            }
        }

        m_deathPopupShown = false;

        Log::Info("GameLoop", "[GameLoop] LoadWorld() -- world ready.");
    }

    bool GameControlLoop::IsLocalPlayerDead() const
    {
        bool dead = false;

        g_ComponentManager.ForEach<ECS::PlayerTag>(
            [&](ECS::Entity e, ECS::PlayerTag& tag)
            {
                if (!tag.isLocal)
                    return;

                if (!g_EntityRegistry.IsAlive(e))
                    return;

                if (g_ComponentManager.Has<ECS::HealthComponent>(e))
                {
                    const auto& health = g_ComponentManager.Get<ECS::HealthComponent>(e);
                    if (!health.alive || health.current <= 0)
                    {
                        dead = true;
                        return;
                    }
                }

                if (g_ComponentManager.Has<ECS::PlayerStateComponent>(e))
                {
                    const auto& state = g_ComponentManager.Get<ECS::PlayerStateComponent>(e);
                    if (state.state == ECS::PlayerState::Dead ||
                        state.state == ECS::PlayerState::DeadFinished)
                    {
                        dead = true;
                    }
                }
            }
        );

        return dead;
    }

    void GameControlLoop::RequestHitstop(float seconds)
    {
        if (seconds > hitstopTimer)
            hitstopTimer = seconds;
    }
}
