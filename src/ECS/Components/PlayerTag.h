#pragma once

/**
 * @file PlayerTag.h
 * @brief Marker component used to identify the Player entity.
 *
 * PlayerTag contains no data. Its presence on an entity indicates that
 * the entity represents the Player character.
 *
 * This is used by:
 *   - CameraSystem (follow the player)
 *   - UI systems (health bar, minimap marker)
 *   - Targeting logic (enemies target the player)
 *   - Debug overlays (highlight the player)
 *   - Save/Load systems (identify persistent player entity)
 *
 * Marker components are a common ECS pattern:
 *   - Zero memory cost
 *   - Zero runtime cost
 *   - Zero initialization complexity
 *   - Maximum clarity and flexibility
 */

namespace ECS
{
    struct PlayerTag
    {
        /**
         * @brief Index of the player in the session.
         *
         * 0, 1, 2, 3, ...
         * Used to map:
         *   - input devices
         *   - network player IDs
         */
        int playerIndex = 0;

        /**
         * @brief True if this player is controlled on this machine.
         *
         * Local machine:
         *   - Exactly one PlayerTag has isLocal = true
         *   - InputSystem writes InputComponent for that entity
         *
         * Remote players:
         *   - isLocal = false
         *   - InputComponent is updated via NetworkSystem
         */
        bool isLocal = true;
    };
}
