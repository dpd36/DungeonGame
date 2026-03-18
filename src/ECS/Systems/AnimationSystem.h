
// Placedholder
#pragma once
#include "ECS/System.h"

namespace ECS
{
    class AnimationSystem : public System
    {
    public:
        AnimationSystem() = default;
        virtual ~AnimationSystem() = default;

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override
        {
            // SCRUM‑163: No animation logic yet
        }

        void FixedUpdate(EntityRegistry& registry,
                         ComponentManager& components,
                         float fixedDt) override
        {
            // SCRUM‑163: Animation does not use fixed-step updates
        }
    };
}
