
// Placeholder
#pragma once
#include "ECS/System.h"

class AISystem : public ECS::System
{
public:
    AISystem() = default;
    virtual ~AISystem() = default;

    void Update(ECS::EntityRegistry& registry,
                ECS::ComponentManager& components,
                float dt) override
    {
        // Empty for SCRUM‑163
    }

    void FixedUpdate(ECS::EntityRegistry& registry,
                     ECS::ComponentManager& components,
                     float fixedDt) override
    {
        // Empty for SCRUM‑163
    }
};
