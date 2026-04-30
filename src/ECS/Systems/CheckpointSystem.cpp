#include "ECS/Systems/CheckpointSystem.h"

#include <cmath>

#include "ECS/ComponentManager.h"
#include "ECS/EntityRegistry.h"

#include "ECS/Components/CheckpointComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/RespawnAnchorComponent.h"
#include "ECS/Components/TransformComponent.h"

namespace ECS
{
    void CheckpointSystem::Update(EntityRegistry& registry,
                                  ComponentManager& components,
                                  float /*dt*/)
    {
        TransformComponent* playerPos = nullptr;
        for (auto id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (components.Has<PlayerTag>(e) &&
                components.Has<TransformComponent>(e))
            {
                playerPos = &components.Get<TransformComponent>(e);
                break;
            }
        }

        if (!playerPos)
            return;

        RespawnAnchorComponent* anchor = nullptr;
        for (auto id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (components.Has<RespawnAnchorComponent>(e))
            {
                anchor = &components.Get<RespawnAnchorComponent>(e);
                break;
            }
        }

        if (!anchor)
            return;

        for (auto id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (!components.Has<CheckpointComponent>(e) ||
                !components.Has<TransformComponent>(e))
            {
                continue;
            }

            const auto& cpPos = components.Get<TransformComponent>(e);
            const float dx = std::abs(cpPos.x - playerPos->x);
            const float dy = std::abs(cpPos.y - playerPos->y);

            if (dx <= 32.0f && dy <= 32.0f)
            {
                components.Get<CheckpointComponent>(e).isActivated = true;

                for (auto otherId : registry.GetActiveIDs())
                {
                    if (otherId == id)
                        continue;

                    Entity other{otherId};
                    if (!registry.IsAlive(other))
                        continue;

                    if (components.Has<CheckpointComponent>(other))
                        components.Get<CheckpointComponent>(other).isActivated = false;
                }

                anchor->x = cpPos.x;
                anchor->y = cpPos.y;
                break;
            }
        }
    }
}
