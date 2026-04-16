#pragma once
#include <vector>
#include <cstdint>
#include "ECS/Entity.h"

/**
 * @file EntityRegistry.h
 * @brief Manages creation, destruction, and lifetime tracking of all Entities.
 *
 * The EntityRegistry is responsible for generating unique Entity IDs and
 * maintaining a list of active entities. It provides safe lifecycle management
 * and iteration support for ECS systems. No component logic is stored here.
 *
 * Design Goals:
 *  - Centralized entity creation/destruction
 *  - Stable integer IDs
 *  - Fast lookup for IsAlive()
 *  - Minimal overhead and no gameplay dependencies
 *
 * This registry is the foundation of the ECS architecture. All systems rely on
 * it to obtain the list of active entities.
 *
 * @see Entity
 */
namespace ECS
{

    using EntityID = uint32_t;

    // Sentinel value for invalid entities
    static constexpr Entity::ID INVALID_ENTITY = 0;

    // ------------------------------------------------------------
    // Helper: global validity check for any Entity
    // ------------------------------------------------------------
    inline bool IsValid(EntityID e)
    {
        return e != INVALID_ENTITY;
    }

    class EntityRegistry
    {
    public:
        Entity Create();
        void Destroy(Entity entity);

        bool IsAlive(Entity entity) const;

        const std::vector<Entity::ID>& GetActiveIDs() const { return m_active; }
        // Clears all entity IDs and starts fresh.
        // This helps ClearWorld() leave the game with no living entities.
        void Reset();

    private:
        Entity::ID m_nextID = 1; // ID 0 is reserved as invalid
        std::vector<Entity::ID> m_active;
        std::vector<bool> m_alive;
    };

    // ------------------------------------------------------------
    // Helper: check if an Entity is valid AND alive in the registry
    // ------------------------------------------------------------
    inline bool IsAlive(Entity e, const EntityRegistry& reg)
    {
        return ECS::IsValid(e.id) && reg.IsAlive(e);
    }
}
