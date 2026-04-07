/**
 * @file NetworkSystem.cpp
 * @brief Handles sending local player input and receiving remote player input.
 *
 * This system is responsible for synchronizing player input across the network.
 *
 * Responsibilities:
 *   - Serialize the local player's InputComponent into a small packet.
 *   - Send that packet to the server or peers.
 *   - Receive input packets for remote players.
 *   - Update the corresponding InputComponent for each remote player.
 *
 * Notes:
 *   - This system does NOT simulate gameplay or physics.
 *   - It only writes to InputComponent for remote players.
 *   - Local input is written by InputSystem.
 *   - Remote input is written by NetworkSystem.
 *
 * Execution order:
 *   - Should run before PhysicsSystem (so physics uses the latest input).
 *   - Should run after InputSystem (so local input is fresh).
 */

#include "ECS/Systems/NetworkSystem.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PlayerTag.h"

#include <cstring>   // memcpy (if needed later)
#include <iostream>  // optional debug logging

namespace ECS
{
    /**
     * @brief Packet structure for transmitting player input.
     *
     * This is intentionally minimal:
     *   - playerIndex: identifies which player this input belongs to
     *   - moveX, moveY: directional movement
     *   - attack, interact: action buttons
     *
     * Can be expanded later with:
     *   - timestamps
     *   - sequence numbers
     *   - prediction metadata
     */
    struct InputPacket
    {
        int   playerIndex;
        float moveX;
        float moveY;
        bool  attack;
        bool  interact;
    };

    void NetworkSystem::Update(ECS::EntityRegistry& registry,
                            ECS::ComponentManager& components,
                            float /*deltaTime*/)
    {
        // Local → remote, then remote → local
        SendLocalInput(registry, components);
        ReceiveRemoteInput(registry, components);
    }

    void NetworkSystem::SendLocalInput(ECS::EntityRegistry& registry,
                                    ECS::ComponentManager& components)
    {
        for (ECS::Entity::ID id : registry.GetActiveIDs())
        {
            ECS::Entity e{id};

            if (!registry.IsAlive(e))
                continue;

            if (!components.Has<ECS::PlayerTag>(e) ||
                !components.Has<ECS::InputComponent>(e))
                continue;

            const auto& tag = components.Get<ECS::PlayerTag>(e);
            if (!tag.isLocal)
                continue;

            const auto& input = components.Get<ECS::InputComponent>(e);

            InputPacket packet;
            packet.playerIndex = tag.playerIndex;
            packet.moveX       = input.moveX;
            packet.moveY       = input.moveY;
            packet.attack      = input.attack;
            packet.interact    = input.interact;

            // TODO: Replace with your networking backend
            // m_socket.Send(&packet, sizeof(packet));

            // Optional debug:
            // std::cout << "[Network] Sent input for player " << tag.playerIndex << "\n";

            break; // Only one local player exists
        }
    }

    void NetworkSystem::ReceiveRemoteInput(ECS::EntityRegistry& registry,
                                        ECS::ComponentManager& components)
    {
        // TODO: Replace with your networking backend
        // while (m_socket.HasPacket())
        // {
        //     InputPacket packet;
        //     m_socket.Receive(&packet, sizeof(packet));
        //
        //     for (ECS::Entity::ID id : registry.GetActiveIDs())
        //     {
        //         ECS::Entity e{id};
        //
        //         if (!registry.IsAlive(e))
        //             continue;
        //
        //         if (!components.Has<ECS::PlayerTag>(e) ||
        //             !components.Has<ECS::InputComponent>(e))
        //             continue;
        //
        //         auto& tag = components.Get<ECS::PlayerTag>(e);
        //         if (tag.playerIndex != packet.playerIndex)
        //             continue;
        //
        //         auto& input = components.Get<ECS::InputComponent>(e);
        //         input.moveX    = packet.moveX;
        //         input.moveY    = packet.moveY;
        //         input.attack   = packet.attack;
        //         input.interact = packet.interact;
        //
        //         break;
        //     }
        // }

        // Debug placeholder:
        // std::cout << "[Network] Received remote input\n";
    }
}