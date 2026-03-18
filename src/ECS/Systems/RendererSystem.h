// Placeholder
#pragma once
#include "ECS/System.h"

namespace ECS
{
    class RendererSystem : public System
    {
    public:
        RendererSystem() = default;
        virtual ~RendererSystem() = default;

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override
        {
            // SCRUM‑163: Rendering will be migrated here in a future sprint
        }

        void FixedUpdate(EntityRegistry& registry,
                         ComponentManager& components,
                         float fixedDt) override
        {
            // SCRUM‑163: Renderer does not use fixed-step updates
        }
    };
}
