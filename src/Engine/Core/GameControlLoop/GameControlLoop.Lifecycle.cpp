/**
 * @file GameControlLoop.Lifecycle.cpp
 * @brief Runtime teardown and shutdown behavior.
 *
 * Responsibilities in this unit:
 * - Clear active world runtime state safely.
 * - Reset ECS/world/system wiring for a clean next world load.
 * - Handle final shutdown state transitions.
 *
 * Non-responsibilities:
 * - Save/load JSON I/O.
 * - Frame loop execution.
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
#include "ECS/ComponentManager.h"

#include "ECS/Systems/CollisionSystem.h"
#include "ECS/Systems/RoomTransitionSystem.h"
#include "ECS/Systems/CameraSystem.h"
#include "ECS/Systems/LightingSystem.h"
#include "ECS/Systems/RendererSystem.h"
#include "ECS/Systems/InputSystem.h"

#include "Game/World/Spawner.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;
    extern ECS::SystemManager    systemManager;
    extern Spawner               g_Spawner;

    void GameControlLoop::ClearWorld()
    {
        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- destroying ECS entities...");
        m_deathPopupShown = false;

        if (uiManagerInstance)
        {
            uiManagerInstance->ClearScreens();
        }

        if (m_mode == GameMode::UI)
        {
            ExitUIMode();
        }
        else
        {
            accumulator = 0.0f;
        }

        g_ComponentManager.ClearAll();
        g_EntityRegistry.Reset();

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- resetting tilemap and worldGrid...");

        tilemap = Tilemap();
        worldGrid = WorldGrid();
        roomGraph = RoomGraph();
        runtimeLightmap.Resize(0, 0);

        entityLoader.reset();

        collisionOracle = std::make_unique<TilemapCollision>(&worldGrid);

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- clearing spawner queues...");

        g_Spawner.Clear();

        if (auto* collisionSystem = systemManager.GetSystem<ECS::CollisionSystem>())
        {
            collisionSystem->SetCollisionOracle(collisionOracle.get());
        }

        if (auto* roomTransitionSystem =
                systemManager.GetSystem<RoomTransitionSystem>())
        {
            roomTransitionSystem->SetCollisionOracle(collisionOracle.get());
        }

        if (auto* cameraSystem = systemManager.GetSystem<CameraSystem>())
        {
            cameraSystem->SetCamera(&camera);
            cameraSystem->SetViewportSource(renderer);
            cameraSystem->SetWorldSizePx(worldGrid.GetWorldWidthPx(), worldGrid.GetWorldHeightPx());
            cameraSystem->SetRoomGraph(&roomGraph);
            cameraSystem->SetWorldGrid(&worldGrid);
        }

        if (auto* lightingSystem = systemManager.GetSystem<ECS::LightingSystem>())
        {
            lightingSystem->SetLightmap(&runtimeLightmap);
        }

        if (auto* rendererSystem = systemManager.GetSystem<RendererSystem>())
        {
            rendererSystem->SetCamera(&camera);
            rendererSystem->SetRenderer(renderer);
            rendererSystem->SetWorld(&worldGrid);
            rendererSystem->SetRoomGraph(&roomGraph);
            rendererSystem->SetTileRenderer(renderer ? renderer->GetTileRenderer() : nullptr);
            rendererSystem->SetLightmap(&runtimeLightmap);
            rendererSystem->SetBackdropRenderer(renderer ? renderer->GetBackdropRenderer() : nullptr);
        }

        Log::Info("GameLoop", "[GameLoop] ClearWorld() -- resetting camera...");

        camera.SetCenter(0.0f, 0.0f);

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

        ECS::InputSystem::SetGameplayInputBlocked(false);
        running = false;
    }
}
