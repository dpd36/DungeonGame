#pragma once

/**
 * @file ComponentManager.h
 * @brief Central manager for all ComponentStorage<T> instances.
 *
 * NOTE TO FUTURE DEVELOPERS:
 * --------------------------
 * This file is the backbone of the ECS component architecture.
 * It owns every ComponentStorage<T> instance and provides:
 *
 *   • Type-safe access to component storage via GetStorage<T>()
 *   • Entity → component lookup via Has<T>() and Get<T>()
 *   • Iteration over all components of type T via ForEach<T>()
 *   • Cleanup of components belonging to destroyed entities
 *
 * The design is intentionally:
 *   • Header-only (templates)
 *   • Type-erased internally (std::type_index)
 *   • Zero gameplay logic (pure infrastructure)
 *
 * IMPORTANT:
 *   - StorageHolder<T> is the *actual* dynamic type stored in m_storages.
 *   - Never cast IStorageHolder* directly to ComponentStorage<T>*.
 *   - Always cast to StorageHolder<T>* and access .storage.
 *
 * This file is heavily documented to ensure clarity and maintainability.
 */

#include <unordered_map>
#include <memory>
#include <typeindex>
#include <stdexcept>   // required for std::runtime_error

#include "ECS/ComponentStorage.h"
#include "ECS/EntityRegistry.h"

namespace ECS
{
    /**
     * @class ComponentManager
     * @brief Manages all ComponentStorage<T> instances and coordinates cleanup.
     *
     * ComponentManager uses a type-erased internal map keyed by std::type_index
     * to store one ComponentStorage<T> per component type. Callers use the
     * templated GetStorage<T>() method to obtain a reference to the storage
     * for a specific component type.
     *
     * CleanupDestroyedEntities() is called by higher-level engine code (e.g.,
     * GameControlLoop) to remove components that belong to entities which are
     * no longer alive in the EntityRegistry.
     */
    class ComponentManager
    {
    public:
        ComponentManager() = default;

        // --------------------------------------------------------------------
        // GetStorage<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Returns the ComponentStorage<T> instance for the given component type.
         *
         * If no storage exists yet for T, a new ComponentStorage<T> is created
         * and stored internally. Subsequent calls for the same T will return
         * the same storage instance.
         *
         * @tparam T The component type.
         * @return Reference to the ComponentStorage<T> for this type.
         */
        template<typename T>
        ComponentStorage<T>& GetStorage()
        {
            std::type_index type = std::type_index(typeid(T));

            // First-time request → create storage
            auto it = m_storages.find(type);
            if (it == m_storages.end())
            {
                auto holder = std::make_unique<StorageHolder<T>>();
                ComponentStorage<T>& storageRef = holder->storage;
                m_storages.emplace(type, std::move(holder));
                return storageRef;
            }

            // Storage exists → cast to StorageHolder<T>
            auto* holder = static_cast<StorageHolder<T>*>(it->second.get());
            return holder->storage;
        }

        // --------------------------------------------------------------------
        // CleanupDestroyedEntities()
        // --------------------------------------------------------------------
        /**
         * @brief Removes components for entities that are no longer alive.
         *
         * This method implements the "Option B" cleanup strategy:
         *  - EntityRegistry is the single source of truth for entity liveness.
         *  - ComponentManager periodically scans all ComponentStorage<T> instances.
         *  - For each storage, it removes components whose owning Entity is dead.
         *
         * This function should typically be called once per frame, after all
         * entity destruction has been processed.
         *
         * @param registry The EntityRegistry used to query entity liveness.
         */
        void CleanupDestroyedEntities(const EntityRegistry& registry)
        {
            for (auto& pair : m_storages)
            {
                IStorageHolder* holder = pair.second.get();
                holder->Cleanup(registry);
            }
        }

                // Clears every component storage for every entity.
        // This helps ClearWorld() remove old game data all at once.
        void ClearAll()
        {
            // This drops all typed component storages.
            // After this, no entity keeps any components.
            m_storages.clear();
        }

        // --------------------------------------------------------------------
        // ForEach<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Iterates over all entities that have component T.
         *
         * Calls the provided function:
         *     fn(Entity entity, T& component)
         *
         * @tparam T Component type
         * @tparam Func Callable type
         */
        template<typename T, typename Func>
        void ForEach(Func fn)
        {
            auto& storage = GetStorage<T>();

            const auto& owners = storage.GetOwners();
            auto& components = storage.GetDense();

            for (size_t i = 0; i < owners.size(); ++i)
            {
                Entity entity{ owners[i] };
                fn(entity, components[i]);
            }
        }

        // --------------------------------------------------------------------
        // Has<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Returns true if entity e has component T.
         */
        template<typename T>
        bool Has(Entity e) const
        {
            auto it = m_storages.find(std::type_index(typeid(T)));
            if (it == m_storages.end())
                return false;

            const auto* holder = static_cast<const StorageHolder<T>*>(it->second.get());
            return holder->storage.Has(e);
        }

        // --------------------------------------------------------------------
        // Get<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Returns a reference to component T for entity e.
         * @throws std::runtime_error if storage for T does not exist.
         */
        template<typename T>
        T& Get(Entity e)
        {
            auto it = m_storages.find(std::type_index(typeid(T)));
            if (it == m_storages.end())
                throw std::runtime_error("ComponentManager::Get<T> - storage not found");

            auto* holder = static_cast<StorageHolder<T>*>(it->second.get());
            return holder->storage.Get(e);
        }

        /**
         * @brief Const overload of Get<T>().
         */
        template<typename T>
        const T& Get(Entity e) const
        {
            auto it = m_storages.find(std::type_index(typeid(T)));
            if (it == m_storages.end())
                throw std::runtime_error("ComponentManager::Get<T> const - storage not found");

            const auto* holder = static_cast<const StorageHolder<T>*>(it->second.get());
            return holder->storage.Get(e);
        }

        // --------------------------------------------------------------------
        // Add<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Adds component T to entity e. If the entity already has T,
         *        the existing component is overwritten.
         *
         * This is a type-safe wrapper around ComponentStorage<T>::Add().
         * If the storage for T does not exist yet, it is created automatically.
         *
         * @tparam T Component type
         * @param e  Entity to receive the component
         * @param component Instance of T to copy into storage
         */
        template<typename T>
        void Add(Entity e, const T& component)
        {
            auto& storage = GetStorage<T>();
            storage.Add(e, component);
        }


        // --------------------------------------------------------------------
        // Remove<T>()
        // --------------------------------------------------------------------
        /**
         * @brief Removes component T from entity e, if it exists.
         *
         * This is a type-safe wrapper around ComponentStorage<T>::Remove().
         * If the storage for T does not exist, the call is silently ignored.
         *
         * @tparam T Component type
         * @param e  Entity whose component should be removed
         */
        template<typename T>
        void Remove(Entity e)
        {
            auto it = m_storages.find(std::type_index(typeid(T)));
            if (it == m_storages.end())
                return; // No storage → nothing to remove

            auto* holder = static_cast<StorageHolder<T>*>(it->second.get());
            holder->storage.Remove(e);
        }


    private:

        // --------------------------------------------------------------------
        // IStorageHolder (type-erased base)
        // --------------------------------------------------------------------
        /**
         * @brief Type-erased base class for all storage holders.
         *
         * This allows ComponentManager to store different ComponentStorage<T>
         * instances in a single container, while still being able to call a
         * common Cleanup() method on each.
         */
        struct IStorageHolder
        {
            virtual ~IStorageHolder() = default;
            virtual void Cleanup(const EntityRegistry& registry) = 0;
        };

        // --------------------------------------------------------------------
        // StorageHolder<T> (templated derived class)
        // --------------------------------------------------------------------
        /**
         * @brief Templated holder for a specific ComponentStorage<T>.
         *
         * Each StorageHolder<T> owns a single ComponentStorage<T> instance and
         * knows how to clean it up by querying the EntityRegistry.
         *
         * @tparam T The component type stored in this holder.
         */
        template<typename T>
        struct StorageHolder : IStorageHolder
        {
            ComponentStorage<T> storage;

            void Cleanup(const EntityRegistry& registry) override
            {
                const auto& owners = storage.GetOwners();

                // Reverse iteration to avoid index invalidation
                for (int i = static_cast<int>(owners.size()) - 1; i >= 0; --i)
                {
                    Entity entity{ owners[i] };

                    if (!registry.IsAlive(entity))
                    {
                        storage.Remove(entity);
                    }
                }
            }
        };

        // --------------------------------------------------------------------
        // Storage map
        // --------------------------------------------------------------------
        /**
         * @brief Map from component type to its type-erased storage holder.
         *
         * Key:
         *  - std::type_index representing the component type T.
         *
         * Value:
         *  - std::unique_ptr<IStorageHolder> pointing to a StorageHolder<T>.
         *
         * This allows ComponentManager to manage an arbitrary number of
         * component types without explicit registration or macros.
         */
        std::unordered_map<std::type_index, std::unique_ptr<IStorageHolder>> m_storages;
    };
}

