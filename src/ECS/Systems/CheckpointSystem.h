#pragma once

#include "ECS/System.h"

namespace ECS
{
    class CheckpointSystem : public System
    {
    public:
        CheckpointSystem()
            : System(SystemPhase::Logic)
        {}

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;
    };
}
