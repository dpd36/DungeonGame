#pragma once

/**
 * @file SystemManager.h
 * @brief Orchestrates execution of all ECS systems.
 *
 * Responsibilities:
 *  - Owns and manages all System instances.
 *  - Provides type-safe registration of systems.
 *  - Supports enabling/disabling systems at runtime.
 *  - Supports basic ordering via integer order keys.
 *  - Executes all enabled systems in order each frame.
 *
 * This class does not:
 *  - Own entities (see EntityRegistry).
 *  - Own component storage (see ComponentManager).
 *  - Contain gameplay logic.
 */

#include <memory>
#include <vector>
#include <algorithm>
#include <type_traits>
#include <typeindex>

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    /**
     * @brief Manages the lifetime and execution order of all ECS systems.
     *
     * Systems are stored as polymorphic System instances and executed in a
     * deterministic order each frame. Each system can be individually enabled
     * or disabled at runtime.
     *
     * Ordering model:
     *  - Each system has an integer "order" key.
     *  - Lower order values run earlier.
     *  - Systems with the same order preserve insertion order (stable sort).
     *
     * This provides a basic, scalable way to express dependencies:
     *  - Example: Input (0), Movement (10), Collision (20), Combat (30), Animation (40).
     */
    class SystemManager
    {
    public:
        SystemManager() = default;
        SystemManager(const SystemManager&) = delete;
        SystemManager& operator=(const SystemManager&) = delete;

        /**
         * @brief Registers a new system of type T.
         *
         * @tparam T System type, must derive from System.
         * @tparam Args Constructor argument types.
         * @param order Execution order key (lower runs earlier).
         * @param args Constructor arguments forwarded to T.
         * @return Reference to the created system instance.
         *
         * Usage:
         *  - AddSystem<InputSystem>(0);
         *  - AddSystem<MovementSystem>(10);
         *  - AddSystem<CollisionSystem>(20);
         */
        template<typename T, typename... Args>
        T& AddSystem(int order, Args&&... args)
        {
            static_assert(std::is_base_of_v<System, T>,
                          "T must derive from ECS::System");

            auto instance = std::make_unique<T>(std::forward<Args>(args)...);
            T& ref = *instance;

            SystemEntry entry;
            entry.instance = std::move(instance);
            entry.order = order;
            entry.enabled = true;
            entry.type = std::type_index(typeid(T));

            m_systems.emplace_back(std::move(entry));
            m_dirtyOrder = true;

            return ref;
        }

        /**
         * @brief Enables a system of type T, if registered.
         *
         * @tparam T System type.
         */
        template<typename T>
        void Enable()
        {
            if (auto* entry = FindEntry<T>())
            {
                entry->enabled = true;
            }
        }

        /**
         * @brief Disables a system of type T, if registered.
         *
         * @tparam T System type.
         */
        template<typename T>
        void Disable()
        {
            if (auto* entry = FindEntry<T>())
            {
                entry->enabled = false;
            }
        }

        /**
         * @brief Checks whether a system of type T is enabled.
         *
         * @tparam T System type.
         * @return true if the system exists and is enabled, false otherwise.
         */
        template<typename T>
        bool IsEnabled() const
        {
            if (const auto* entry = FindEntry<T>())
            {
                return entry->enabled;
            }
            return false;
        }

        /**
         * @brief Sets the execution order key for a system of type T.
         *
         * @tparam T System type.
         * @param order New order key (lower runs earlier).
         *
         * Note:
         *  - Call this after AddSystem<T>().
         *  - Marks the internal order as dirty; the new order will be applied
         *    before the next UpdateAll() call.
         */
        template<typename T>
        void SetOrder(int order)
        {
            if (auto* entry = FindEntry<T>())
            {
                entry->order = order;
                m_dirtyOrder = true;
            }
        }

        /**
         * @brief Executes all enabled systems in order.
         *
         * @param registry EntityRegistry for entity queries.
         * @param components ComponentManager for component access.
         * @param dt Delta time for frame-based updates.
         *
         * Behavior:
         *  - If the internal order is marked dirty, systems are re-sorted
         *    by their order key before execution.
         *  - Only systems with enabled == true are updated.
         */
        void UpdateAll(EntityRegistry& registry,
                       ComponentManager& components,
                       float dt)
        {
            if (m_dirtyOrder)
            {
                SortSystems();
                m_dirtyOrder = false;
            }

            for (auto& entry : m_systems)
            {
                if (!entry.enabled)
                    continue;

                entry.instance->Update(registry, components, dt);
            }
        }

    private:
        /**
         * @brief Internal representation of a registered system.
         */
        struct SystemEntry
        {
            std::unique_ptr<System> instance;
            std::type_index type{ typeid(void) };
            int order = 0;
            bool enabled = true;
        };

        std::vector<SystemEntry> m_systems;
        bool m_dirtyOrder = false;

        /**
         * @brief Sorts systems by their order key while preserving insertion order
         *        for systems with equal order.
         */
        void SortSystems()
        {
            std::stable_sort(
                m_systems.begin(),
                m_systems.end(),
                [](const SystemEntry& a, const SystemEntry& b)
                {
                    return a.order < b.order;
                });
        }

        /**
         * @brief Finds a mutable SystemEntry for system type T.
         *
         * @tparam T System type.
         * @return Pointer to SystemEntry or nullptr if not found.
         */
        template<typename T>
        SystemEntry* FindEntry()
        {
            const std::type_index target(typeid(T));
            for (auto& entry : m_systems)
            {
                if (entry.type == target)
                    return &entry;
            }
            return nullptr;
        }

        /**
         * @brief Finds a const SystemEntry for system type T.
         *
         * @tparam T System type.
         * @return Pointer to const SystemEntry or nullptr if not found.
         */
        template<typename T>
        const SystemEntry* FindEntry() const
        {
            const std::type_index target(typeid(T));
            for (const auto& entry : m_systems)
            {
                if (entry.type == target)
                    return &entry;
            }
            return nullptr;
        }
    };
} // namespace ECS
