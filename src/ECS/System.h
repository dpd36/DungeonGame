#pragma once
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/SystemPhase.h"

namespace ECS
{
     class System
    {
    public:
        explicit System(SystemPhase phase) : m_phase(phase) {}
        virtual ~System() = default;

        SystemPhase GetPhase() const { return m_phase; }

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
    private:
        SystemPhase m_phase;
    };
}
