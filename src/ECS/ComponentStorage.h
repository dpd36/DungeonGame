#pragma once
#include <vector>
#include <cstdint>
#include "ECS/Entity.h"

/**
 * @file ComponentStorage.h
 * @brief Template storage class for managing components of a single type.
 *
 * ComponentStorage<T> maintains a dense array of component data and a parallel
 * boolean table indicating which Entity IDs currently own a component of type T.
 *
 * Design Goals:
 *  - O(1) Add, Remove, and Get operations
 *  - Cache-friendly contiguous storage
 *  - No virtual functions or inheritance
 *  - No gameplay logic stored here
 *
 * This storage is used by ECS Systems to iterate over all entities that have
 * a specific component type. Each component type has its own instance of
 * ComponentStorage<T>.
 *
 * @tparam T The component type to store.
 *
 * @see Entity
 * @see EntityRegistry
 */
namespace ECS
{
    template<typename T>
    class ComponentStorage
    {
    public:
        // Adds a component for the given entity.
        void Add(Entity entity, const T& component);

        // Removes the component from the entity, if present.
        void Remove(Entity entity);

        // Returns true if the entity has this component.
        bool Has(Entity entity) const;

        // Returns a reference to the component for the entity.
        T& Get(Entity entity);

        // Returns a const reference to the component for the entity.
        const T& Get(Entity entity) const;

        // Returns the internal list of components for iteration.
        const std::vector<T>& GetDense() const { return m_components; }
        std::vector<T>& GetDense() { return m_components; }

        // Returns the parallel list of entity IDs for iteration.
        const std::vector<Entity::ID>& GetOwners() const { return m_owners; }

    private:
        std::vector<T> m_components;          // Dense component data
        std::vector<Entity::ID> m_owners;     // Entity IDs matching m_components
        std::vector<int> m_sparse;            // Maps EntityID -> dense index (or -1)
    };
}

#include "ECS/ComponentStorage.inl"
