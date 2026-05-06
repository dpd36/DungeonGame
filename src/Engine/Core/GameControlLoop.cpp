/**
 * @file GameControlLoop.cpp
 * @brief Core ownership unit for GameControlLoop globals and constructor.
 *
 * Responsibilities in this unit:
 * - Define shared runtime globals used across split GameControlLoop modules.
 * - Construct the GameControlLoop runtime object and initialize timing fields.
 *
 * Non-responsibilities:
 * - Input, loop, world management, save/load, or lifecycle logic.
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/SystemManager.h"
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
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/HUDSystem.h"
#include "ECS/Systems/DropSystem.h"
#include "ECS/Systems/ChestSystem.h"
#include "ECS/Systems/PickupSystem.h"
#include "ECS/Systems/PotionUseSystem.h"
#include "ECS/Systems/AudioSystem.h"
#include "ECS/Systems/RoomTransitionSystem.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"

#include "Game/UI/UIManager.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "Game/UI/CreditsMenu.h"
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
#include "Game/World/GameLoader.h"   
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

    SystemLoader* g_SystemLoader = nullptr;
    Spawner       g_Spawner;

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

} // namespace Game
