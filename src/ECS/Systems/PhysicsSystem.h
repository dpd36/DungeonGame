// Placeholder
#pragma once
#include "ECS/System.h"

namespace ECS
{
    class PhysicsSystem : public System
    {
    public:
        PhysicsSystem() = default;
        virtual ~PhysicsSystem() = default;

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override
        {
            // SCRUM‑163: No physics logic yet
        }

        void FixedUpdate(EntityRegistry& registry,
                         ComponentManager& components,
                         float fixedDt) override
        {
            // SCRUM‑163: Physics logic will go here in future sprints
        }
    };
}
