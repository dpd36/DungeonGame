#pragma once
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    /**
     * @brief Base interface for all ECS systems.
     *
     * Systems operate on entities that contain specific component sets.
     * They do not own data; they only read/write components through
     * ComponentManager and query entity state through EntityRegistry.
     */
    class System
    {
    public:
        virtual ~System() = default;

        /**
         * @brief Called once per frame to update system logic.
         *
         * @param registry Reference to the EntityRegistry for entity queries.
         * @param components Reference to the ComponentManager for component access.
         * @param dt Delta time for frame-based updates.
         */
        virtual void Update(EntityRegistry& registry,
                            ComponentManager& components,
                            float dt) = 0;

        virtual void FixedUpdate(EntityRegistry& registry,
                            ComponentManager& components,
                            float fixedDt)
        {
            // default no-op
        }
    };
}
