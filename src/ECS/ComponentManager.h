#pragma once

#include <unordered_map>
#include <memory>
#include <typeindex>

#include "ECS/ComponentStorage.h"
#include "ECS/EntityRegistry.h"

/**
 * @file ComponentManager.h
 * @brief Central manager for all ComponentStorage<T> instances.
 *
 * ComponentManager owns and provides access to ComponentStorage<T> for every
 * component type used by the ECS. It is responsible for:
 *
 *  - Lazily creating ComponentStorage<T> on first use
 *  - Providing type-safe access to storage via GetStorage<T>()
 *  - Performing cleanup of components that belong to destroyed entities
 *
 * Design Goals:
 *  - Centralize ownership of all component storages
 *  - Avoid virtual functions in gameplay code; only use them for type-erased storage
 *  - Keep ECS infrastructure separate from gameplay logic
 *  - Support arbitrary component types without registration macros
 *
 * This manager does not implement any gameplay behavior. It only coordinates
 * storage and cleanup based on EntityRegistry state.
 *
 * @see ComponentStorage
 * @see EntityRegistry
 */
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

            // If this is the first time we request storage for T, create it.
            auto it = m_storages.find(type);
            if (it == m_storages.end())
            {
                auto holder = std::make_unique<StorageHolder<T>>();
                ComponentStorage<T>& storageRef = holder->storage;
                m_storages.emplace(type, std::move(holder));
                return storageRef;
            }

            // Storage already exists; cast back to the concrete holder type.
            return static_cast<StorageHolder<T>*>(it->second.get())->storage;
        }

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
            // Iterate over all type-erased storages and let each one
            // perform its own cleanup based on the registry.
            for (auto& pair : m_storages)
            {
                IStorageHolder* holder = pair.second.get();
                holder->Cleanup(registry);
            }
        }

    private:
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

            /**
             * @brief Removes components whose entities are no longer alive.
             *
             * Implemented by the templated StorageHolder<T> to call into the
             * concrete ComponentStorage<T> instance.
             *
             * @param registry The EntityRegistry used to query entity liveness.
             */
            virtual void Cleanup(const EntityRegistry& registry) = 0;
        };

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

            /**
             * @brief Removes components whose owning entities are no longer alive.
             *
             * This implementation:
             *  - Iterates over the owners list in reverse (to safely remove).
             *  - For each owner Entity ID, checks registry.IsAlive().
             *  - Calls storage.Remove(entity) for any dead entity.
             *
             * Reverse iteration is used to avoid invalidating indices when
             * swap-and-pop removal is performed inside ComponentStorage<T>.
             *
             * @param registry The EntityRegistry used to query entity liveness.
             */
            void Cleanup(const EntityRegistry& registry) override
            {
                const std::vector<Entity::ID>& owners = storage.GetOwners();

                // Iterate backwards so that removing elements does not affect
                // the indices of elements we have not yet visited.
                for (int i = static_cast<int>(owners.size()) - 1; i >= 0; --i)
                {
                    Entity::ID id = owners[i];
                    Entity entity{id};

                    // If the entity is no longer alive, remove its component.
                    if (!registry.IsAlive(entity))
                    {
                        storage.Remove(entity);
                    }
                }
            }
        };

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
