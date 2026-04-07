#include "ECS/Systems/DashInputSystem.h"
#include <cmath>

namespace ECS
{
    void DashInputSystem::Update(EntityRegistry& registry,
                                 ComponentManager& components,
                                 float dt)
    {
        // Update timers
        if (lastLeftTapTime  >= 0.0f) lastLeftTapTime  += dt;
        if (lastRightTapTime >= 0.0f) lastRightTapTime += dt;

        // Find local player
        Entity localPlayer;

        for (Entity::ID id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (!components.Has<PlayerTag>(e))
                continue;

            auto& tag = components.Get<PlayerTag>(e);
            if (tag.isLocal)
            {
                localPlayer = e;
                break;
            }
        }

        if (!localPlayer.IsValid())
            return;

        if (!components.Has<InputComponent>(localPlayer))
            return;

        auto& input = components.Get<InputComponent>(localPlayer);

        // Reset dashPressed each frame
        input.dashPressed = false;

        // Detect left/right movement taps
        bool leftTap  = (input.moveX < -0.5f);
        bool rightTap = (input.moveX >  0.5f);

        // LEFT double‑tap
        if (leftTap)
        {
            if (lastLeftTapTime >= 0.0f &&
                lastLeftTapTime <= DOUBLE_TAP_WINDOW)
            {
                input.dashPressed = true;
            }

            lastLeftTapTime = 0.0f;
        }

        // RIGHT double‑tap
        if (rightTap)
        {
            if (lastRightTapTime >= 0.0f &&
                lastRightTapTime <= DOUBLE_TAP_WINDOW)
            {
                input.dashPressed = true;
            }

            lastRightTapTime = 0.0f;
        }
    }
}