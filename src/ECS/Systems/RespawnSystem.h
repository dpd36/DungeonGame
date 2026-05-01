#pragma once

#include "ECS/System.h"

namespace ECS
{
    class RespawnSystem : public System
    {
    public:
        RespawnSystem()
            : System(SystemPhase::Logic)
        {}

        void RequestRespawn();

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        bool m_pendingRespawn = false;
    };
}
