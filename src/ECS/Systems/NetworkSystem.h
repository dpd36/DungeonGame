#pragma once

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file NetworkSystem.h
 * @brief Handles multiplayer input synchronization between machines.
 *
 * Responsibilities:
 *   - Sends the local player's InputComponent to the remote peer/server.
 *   - Receives remote player input packets and applies them to the
 *     appropriate InputComponent based on PlayerTag.playerIndex.
 *
 * This system does NOT:
 *   - Simulate physics
 *   - Move entities
 *   - Apply gameplay logic
 *
 * It only synchronizes input state across the network.
 *
 * Recommended execution order:
 *   1. InputSystem        (local input)
 *   2. NetworkSystem      (send local, receive remote)
 *   3. PhysicsSystem      (movement based on input)
 *   4. CollisionSystem
 *   5. AnimationSystem
 *   6. RenderSystem
 *
 * This ensures both local and remote players have correct input before
 * physics and gameplay systems run.
 */

 namespace ECS
 { 
    class NetworkSystem : public ECS::System
    {
    public:
        NetworkSystem(): ECS::System(ECS::SystemPhase::Fixed) {}

        /**
         * @brief Called once per frame by GameControlLoop.
         *
         * @param registry   Entity registry for active entity queries.
         * @param components Component storage for accessing PlayerTag + InputComponent.
         * @param deltaTime  Unused; networking is per-frame, not time‑integrated here.
         */
        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float deltaTime) override;

    private:
        /**
         * @brief Sends the local player's input to the remote peer/server.
         *
         * Steps:
         *   - Find PlayerTag where isLocal == true.
         *   - Read its InputComponent.
         *   - Serialize into a small packet.
         *   - Send via your networking backend (UDP/TCP/etc.).
         */
        void SendLocalInput(ECS::EntityRegistry& registry,
                            ECS::ComponentManager& components);

        /**
         * @brief Receives remote input packets and applies them to the
         *        correct InputComponent.
         *
         * Steps:
         *   - Poll socket for incoming packets.
         *   - For each packet:
         *       - Extract playerIndex.
         *       - Find entity with matching PlayerTag.playerIndex.
         *       - Write packet data into its InputComponent.
         */
        void ReceiveRemoteInput(ECS::EntityRegistry& registry,
                                ECS::ComponentManager& components);

    private:
        // Placeholder for your networking backend (socket, ENet, RakNet, etc.)
        // Example:
        // NetworkSocket m_socket;
    };
}
ECS_REQUIRE_NAMESPACE(NetworkSystem);