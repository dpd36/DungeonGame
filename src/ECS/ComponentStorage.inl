/**
 * @file ComponentStorage.inl
 * @brief Inline template implementation for ComponentStorage<T>.
 */
#include "ECS/ComponentStorage.h"
namespace ECS
{
    template<typename T>
    void ComponentStorage<T>::Add(Entity entity, const T& component)
    {
        Entity::ID id = entity.id;

        if (id >= m_sparse.size())
            m_sparse.resize(id + 1, -1);

        if (m_sparse[id] != -1)
        {
            // Component already exists; overwrite
            m_components[m_sparse[id]] = component;
            return;
        }

        // Insert new component
        m_sparse[id] = static_cast<int>(m_components.size());
        m_components.push_back(component);
        m_owners.push_back(id);
    }

    template<typename T>
    void ComponentStorage<T>::Remove(Entity entity)
    {
        Entity::ID id = entity.id;
        if (id >= m_sparse.size())
            return;

        int index = m_sparse[id];
        if (index == -1)
            return;

        // Swap-and-pop removal
        int lastIndex = static_cast<int>(m_components.size()) - 1;

        m_components[index] = m_components[lastIndex];
        m_owners[index] = m_owners[lastIndex];

        // Update sparse index for moved element
        m_sparse[m_owners[index]] = index;

        m_components.pop_back();
        m_owners.pop_back();

        m_sparse[id] = -1;
    }

    template<typename T>
    bool ComponentStorage<T>::Has(Entity entity) const
    {
        Entity::ID id = entity.id;
        return id < m_sparse.size() && m_sparse[id] != -1;
    }

    template<typename T>
    T& ComponentStorage<T>::Get(Entity entity)
    {
        Entity::ID id = entity.id;

        if (id >= m_sparse.size())
        {
            throw std::runtime_error("ComponentStorage::Get - entity id out of range");
        }

        int index = m_sparse[id];
        if (index == -1)
        {
            throw std::runtime_error("ComponentStorage::Get - entity has no component");
        }

        return m_components[index];
    }

    template<typename T>
    const T& ComponentStorage<T>::Get(Entity entity) const
    {
        Entity::ID id = entity.id;

        if (id >= m_sparse.size())
        {
            throw std::runtime_error("ComponentStorage::Get const - entity id out of range");
        }

        int index = m_sparse[id];
        if (index == -1)
        {
            throw std::runtime_error("ComponentStorage::Get const - entity has no component");
        }

        return m_components[index];
    }
}
