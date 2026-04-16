/**
 * @file EntityRegistry.cpp
 * @brief Implements the EntityRegistry responsible for entity lifecycle management.
 *
 * This file contains the concrete implementation of the EntityRegistry, which
 * generates unique Entity IDs, tracks active entities, and provides fast lookup
 * for entity validity. The registry maintains two internal structures:
 *
 *  - m_active : a compact list of currently active Entity IDs
 *  - m_alive  : a boolean table indicating whether an ID is alive
 *
 * Design Goals:
 *  - O(1) entity creation
 *  - O(1) entity destruction (swap‑and‑pop removal)
 *  - O(1) IsAlive() checks
 *  - No gameplay or component logic stored here
 *  - Stable, predictable behavior for all ECS systems
 *
 * This implementation forms the foundation of the ECS architecture. Systems such
 * as AnimationSystem, AISystem, PhysicsSystem, and RenderSystem will iterate over
 * the active entity list to perform their work.
 *
 * @see EntityRegistry.h
 * @see Entity
 */

#include "ECS/EntityRegistry.h"

namespace ECS
{
    Entity EntityRegistry::Create()
    {
        Entity::ID id = m_nextID++;

        // Expand alive table if needed
        if (id >= m_alive.size())
            m_alive.resize(id + 1, false);

        m_alive[id] = true;
        m_active.push_back(id);

        return Entity(id);
    }

    void EntityRegistry::Destroy(Entity entity)
    {
        if (!entity.IsValid())
            return;

        Entity::ID id = entity.id;
        if (id >= m_alive.size() || !m_alive[id])
            return;

        m_alive[id] = false;

        // Remove from active list using swap‑and‑pop for O(1) removal
        for (size_t i = 0; i < m_active.size(); ++i)
        {
            if (m_active[i] == id)
            {
                m_active[i] = m_active.back();
                m_active.pop_back();
                break;
            }
        }
    }

    bool EntityRegistry::IsAlive(Entity entity) const
    {
        Entity::ID id = entity.id;
        return id < m_alive.size() && m_alive[id];
    }
        void EntityRegistry::Reset()
    {
        // This wipes out every entity ID.
        // It helps us return to a completely empty world.
        m_nextID = 1;

        // This removes the list of active entities.
        // After this, no entity is considered alive.
        m_active.clear();

        // This clears the alive lookup table too.
        // That makes the registry behave like a fresh boot.
        m_alive.clear();
    }
}
